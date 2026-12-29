#include "installer.h"

#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QStandardPaths>
#include <QThread>
#include <QVBoxLayout>

namespace {
class InstallerWindow : public QDialog {
    Q_OBJECT
public:
    explicit InstallerWindow(const Options &settings) : settings(settings) {
        setWindowTitle("Install droid4linux");
        setWindowIcon(QIcon::fromTheme("system-software-install"));
        auto *layout = new QVBoxLayout(this);
        auto *header = new QHBoxLayout;
        auto *icon = new QLabel;
        icon->setPixmap(windowIcon().pixmap(48));
        auto *heading = new QLabel("Install droid4linux");
        auto font = heading->font();
        font.setBold(true);
        font.setPointSizeF(font.pointSizeF() * 1.4);
        heading->setFont(font);
        header->addWidget(icon);
        header->addWidget(heading, 1);
        layout->addLayout(header);
        auto *detail = new QLabel("Run Android 13 in a temporary Live session. Restarting the VM discards your changes.");
        detail->setWordWrap(true);
        layout->addWidget(detail);
        auto *form = new QFormLayout(fields);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        form->setRowWrapPolicy(QFormLayout::WrapLongRows);
        form->addRow("System image:", download);
        versions->addItem("FOSS — without Google Play Services (2.3 GB)", "foss");
        versions->addItem("GApps — with Google Play Services (2.4 GB)", "gapps");
        versions->setAccessibleName("Bliss OS edition");
        form->addRow("", versions);
        auto *note = new QLabel("These archived images no longer receive updates. Downloads come from SourceForge and are verified with SHA-256.");
        note->setWordWrap(true);
        form->addRow("", note);
        form->addRow("", local);
        auto *fileRow = new QHBoxLayout;
        fileRow->addWidget(path);
        fileRow->addWidget(browse);
        path->setPlaceholderText("Choose a trusted Bliss OS ISO");
        path->setAccessibleName("Local ISO path");
        form->addRow("", fileRow);
        form->addRow("Emulator:", automatic);
        auto *target = new QLabel(QDir::toNativeSeparators(baseDir()));
        target->setWordWrap(true);
        target->setTextInteractionFlags(Qt::TextSelectableByMouse);
        target->setTextFormat(Qt::PlainText);
        form->addRow("Install folder:", target);
        layout->addWidget(fields);
        layout->addStretch();
        message->setWordWrap(true);
        message->setTextFormat(Qt::PlainText);
        message->setTextInteractionFlags(Qt::TextSelectableByMouse);
        layout->addWidget(message);
        bar->hide();
        layout->addWidget(bar);
        auto *buttons = new QDialogButtonBox;
        back = buttons->addButton("&Back", QDialogButtonBox::ResetRole);
        connect(back, &QPushButton::clicked, this, [this] { if (!worker) done(2); });
        buttons->addButton(updateButton, QDialogButtonBox::ActionRole);
        buttons->addButton(start, QDialogButtonBox::ActionRole);
        buttons->addButton(install, QDialogButtonBox::AcceptRole);
        buttons->addButton(cancel, QDialogButtonBox::RejectRole);
        layout->addWidget(buttons);
        install->setDefault(true);
        connect(browse, &QPushButton::clicked, this, [this] {
            const auto iso = QFileDialog::getOpenFileName(this, "Select a Bliss OS Image",
                QStandardPaths::writableLocation(QStandardPaths::DownloadLocation), "ISO images (*.iso *.ISO)");
            if (!iso.isEmpty())
                path->setText(iso);
        });
        connect(local, &QRadioButton::toggled, this, &InstallerWindow::refresh);
        connect(path, &QLineEdit::textChanged, this, &InstallerWindow::refresh);
        connect(install, &QPushButton::clicked, this, [this] {
            Options opt = this->settings;
            opt.source = versions->currentData().toString();
            if (local->isChecked())
                opt.iso = path->text();
            opt.automatic = automatic->isChecked();
            begin(opt);
        });
        connect(updateButton, &QPushButton::clicked, this, [this] {
            Options opt;
            opt.command = "update";
            begin(opt);
        });
        connect(start, &QPushButton::clicked, this, [this] {
            if (QProcess::startDetached(baseDir() + "/droid4linux-installer", {"launch"}))
                accept();
            else
                message->setText("Could not start the installed launcher.");
        });
        connect(cancel, &QPushButton::clicked, this, &InstallerWindow::reject);
        download->setChecked(true);
        const auto state = installed();
        automatic->setChecked(state["automatic"].toBool(true));
        if (state["source"] == "gapps")
            versions->setCurrentIndex(1);
        if (state["source"] == "local") {
            local->setChecked(true);
            path->setText(state["iso"].toString());
        }
        if (!state.isEmpty())
            message->setText("Installed version: " + state["version"].toString());
        else
            message->setText("Requires Qt 6.8+, QEMU 9.2+, KVM, bsdtar and ADB.");
        refresh();
        resize(qMax(sizeHint().width(), 580), sizeHint().height());
    }

    void reject() override {
        if (!worker) {
            QDialog::reject();
            return;
        }
        worker->requestInterruption();
        cancel->setEnabled(false);
        message->setText("Cancelling…");
    }

protected:
    void closeEvent(QCloseEvent *event) override {
        if (worker) {
            reject();
            event->ignore();
        } else {
            QDialog::closeEvent(event);
        }
    }

private:
    void refresh() {
        bool manual = local->isChecked();
        versions->setEnabled(!manual);
        path->setEnabled(manual);
        browse->setEnabled(manual);
        bool ready = QFileInfo::exists(baseDir() + "/installation.json");
        start->setVisible(ready);
        updateButton->setVisible(ready);
        install->setEnabled(!worker && (!manual || !path->text().trimmed().isEmpty()));
        install->setText(ready ? "Re&install" : "&Install");
    }

    void begin(const Options &options) {
        fields->setEnabled(false);
        back->setEnabled(false);
        install->setEnabled(false);
        updateButton->setEnabled(false);
        start->setEnabled(false);
        bar->setRange(0, 0);
        bar->show();
        cancel->setText("&Cancel");
        message->setText("Preparing…");
        worker = QThread::create([this, options] {
            QString result;
            try {
                result = run(options, [this](const QString &text, int percent) {
                    QMetaObject::invokeMethod(this, [this, text, percent] {
                        message->setText(text);
                        bar->setRange(0, percent < 0 ? 0 : 100);
                        bar->setValue(qMax(0, percent));
                    });
                });
            } catch (const std::exception &error) {
                result = QString::fromUtf8(error.what());
            }
            QMetaObject::invokeMethod(this, [this, result] { message->setText(result); });
        });
        connect(worker, &QThread::finished, this, [this] {
            worker->deleteLater();
            worker = nullptr;
            bar->hide();
            fields->setEnabled(true);
            back->setEnabled(true);
            start->setEnabled(true);
            updateButton->setEnabled(true);
            cancel->setEnabled(true);
            cancel->setText("&Close");
            refresh();
            if (start->isVisible())
                start->setFocus();
        });
        worker->start();
    }

    Options settings;
    QWidget *fields = new QWidget;
    QRadioButton *download = new QRadioButton("&Download Bliss OS 16.9.7");
    QRadioButton *local = new QRadioButton("Use a &local ISO");
    QComboBox *versions = new QComboBox;
    QLineEdit *path = new QLineEdit;
    QPushButton *browse = new QPushButton(QIcon::fromTheme("document-open"), "&Browse…");
    QCheckBox *automatic = new QCheckBox("Check GitHub daily and install &updates on launch");
    QLabel *message = new QLabel;
    QProgressBar *bar = new QProgressBar;
    QPushButton *back;
    QPushButton *install = new QPushButton(QIcon::fromTheme("system-software-install"), "&Install");
    QPushButton *cancel = new QPushButton("&Close");
    QPushButton *updateButton = new QPushButton(QIcon::fromTheme("view-refresh"), "Update &Now");
    QPushButton *start = new QPushButton(QIcon::fromTheme("media-playback-start"), "&Launch");
    QThread *worker = nullptr;
};
}

int showWindow() {
    QApplication::setQuitOnLastWindowClosed(false);
    try {
        Options options;
        while (setup(options)) {
            InstallerWindow window(options);
            if (window.exec() != 2)
                break;
        }
        return 0;
    } catch (const std::exception &error) {
        QMessageBox::critical(nullptr, "Install droid4linux", QString::fromUtf8(error.what()));
        return 1;
    }
}

#include "window.moc"
