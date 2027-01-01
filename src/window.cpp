#include <QCoreApplication>
#include "installer.h"
#include "diagnostics.h"
#include "components.h"
#include "widgets.h"

#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QProcess>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QRadioButton>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QStyle>
#include <QThread>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QVersionNumber>
#include <QtConcurrentRun>
#include <memory>

namespace {
QIcon themeIcon(QWidget *widget, const QString &name, QStyle::StandardPixmap fallback)
{
    QIcon icon = QIcon::fromTheme(name);
    return icon.isNull() ? widget->style()->standardIcon(fallback, nullptr, widget) : icon;
}

QLabel *boldLabel(const QString &text, int pixelSize, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    QFont font = label->font();
    font.setPixelSize(pixelSize);
    font.setBold(true);
    label->setFont(font);
    return label;
}

QLabel *subtleLabel(const QString &text, QWidget *parent)
{
    auto *label = new QLabel(text, parent);
    label->setWordWrap(true);
    label->setForegroundRole(QPalette::PlaceholderText);
    return label;
}

class CheckDialog : public QDialog {
public:
    CheckDialog(QWidget *parent, const Report &source) : QDialog(parent)
    {
        setWindowTitle(QCoreApplication::translate("Installer", "System Details"));
        resize(680, 500);
        const auto report = std::make_shared<Report>(source);
        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(18, 18, 18, 18);
        layout->setSpacing(12);
        auto *intro = subtleLabel(QCoreApplication::translate("Installer", "These checks only inspect your system. Nothing is changed automatically."), this);
        layout->addWidget(intro);
        auto *list = new QTreeWidget(this);
        list->setRootIsDecorated(false);
        list->setAlternatingRowColors(true);
        list->setHeaderLabels({QCoreApplication::translate("Installer", "Component"), QCoreApplication::translate("Installer", "Status"), QCoreApplication::translate("Installer", "Details")});
        list->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
        list->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        list->header()->setStretchLastSection(true);
        int selected = 0;
        for (int i = 0; i < report->checks.size(); ++i) {
            const auto &item = report->checks.at(i);
            const QString status = item.level == Check::Pass ? QCoreApplication::translate("Installer", "Ready")
                : item.level == Check::Warning ? QCoreApplication::translate("Installer", "Review") : QCoreApplication::translate("Installer", "Failed");
            auto *row = new QTreeWidgetItem(list, {item.name, status, item.result});
            const auto icon = [&] {
                if (item.level == Check::Pass)
                    return themeIcon(this, "dialog-ok-apply", QStyle::SP_DialogApplyButton);
                if (item.level == Check::Warning)
                    return themeIcon(this, "dialog-warning", QStyle::SP_MessageBoxWarning);
                return themeIcon(this, "dialog-error", QStyle::SP_MessageBoxCritical);
            }();
            row->setIcon(1, icon);
            row->setToolTip(2, item.result);
            if (item.level > report->checks.at(selected).level)
                selected = i;
        }
        list->setCurrentItem(list->topLevelItem(selected));
        layout->addWidget(list, 1);
        auto *advice = new QLabel(this);
        advice->setWordWrap(true);
        advice->setTextInteractionFlags(Qt::TextSelectableByMouse);
        advice->setMinimumHeight(advice->fontMetrics().lineSpacing() * 3);
        layout->addWidget(advice);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
        layout->addWidget(buttons);
        connect(list, &QTreeWidget::currentItemChanged, this,
                [list, report, advice](QTreeWidgetItem *item) {
            if (!item)
                return;
            const int index = list->indexOfTopLevelItem(item);
            if (index >= 0 && index < report->checks.size())
                advice->setText(report->checks.at(index).advice);
        });
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        if (list->currentItem())
            advice->setText(report->checks.at(selected).advice);
    }
};

class InstallerWindow : public QDialog {
public:
    InstallerWindow()
    {
        setWindowTitle(QCoreApplication::translate("Installer", "droid4linux Setup") + " " INSTALLER_VERSION);
        setWindowIcon(QIcon(":/logo.png"));
        setModal(true);
        resize(700, 620);
        setMinimumSize(640, 560);

        auto *root = new QVBoxLayout(this);
        root->setContentsMargins(0, 0, 0, 0);
        root->setSpacing(0);
        hero = new HeroHeader(this);
        root->addWidget(hero);
        auto *body = new QWidget(this);
        auto *bodyLayout = new QVBoxLayout(body);
        bodyLayout->setContentsMargins(26, 18, 26, 20);
        bodyLayout->setSpacing(0);
        pages = new QStackedWidget(body);
        pages->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        bodyLayout->addWidget(pages, 1);
        root->addWidget(body, 1);

        buildInstallPage();
        buildHomePage();
        buildProgressPage();
        buildResultPage();

        connect(&scanWatcher, &QFutureWatcherBase::finished, this, [this] {
            report = scanWatcher.result();
            reportReady = true;
            finishScan();
        });

        loadInstalledState();
        if (state.isEmpty() || !hasNativeEmulator(state)) {
            hero->setBadge(QCoreApplication::translate("Installer", "Setup"));
            showPage(installPage, false);
            startScan();
        } else {
            showPage(homePage, false);
            startUpdateCheck();
        }
    }

    ~InstallerWindow() override
    {
        if (worker) {
            worker->requestInterruption();
            worker->wait();
            delete worker;
            worker = nullptr;
        }
        if (scanWatcher.isRunning())
            scanWatcher.waitForFinished();
    }

protected:
    void reject() override
    {
        if (!installPage->isEnabled()) return;
        if (worker && (operation == Operation::Install || operation == Operation::Update)) {
            worker->requestInterruption();
            cancelButton->setEnabled(false);
            progressStatus->setText(QCoreApplication::translate("Installer", "Cancelling…"));
            return;
        }
        stopWorker();
        QDialog::reject();
    }

    void closeEvent(QCloseEvent *event) override
    {
        if (!installPage->isEnabled()) { event->ignore(); return; }
        if (worker && (operation == Operation::Install || operation == Operation::Update)) {
            reject();
            event->ignore();
            return;
        }
        stopWorker();
        QDialog::closeEvent(event);
    }

private:
    enum class Operation { None, Install, Update, Check };

    void showPage(QWidget *page, bool animate = true)
    {
        if (!page || pages->currentWidget() == page)
            return;
        pages->setCurrentWidget(page);
        if (!animate)
            return;
        auto *effect = new QGraphicsOpacityEffect(page);
        page->setGraphicsEffect(effect);
        effect->setOpacity(0.0);
        auto *fade = new QPropertyAnimation(effect, "opacity", this);
        fade->setDuration(230);
        fade->setStartValue(0.0);
        fade->setEndValue(1.0);
        fade->setEasingCurve(QEasingCurve::OutCubic);
        connect(fade, &QPropertyAnimation::finished, this, [page, effect] {
            if (page->graphicsEffect() == effect)
                page->setGraphicsEffect(nullptr);
        });
        fade->start(QAbstractAnimation::DeleteWhenStopped);
    }

    void buildInstallPage()
    {
        installPage = new QWidget(pages);
        pages->addWidget(installPage);
        auto *layout = new QVBoxLayout(installPage);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(14);

        auto *sourceCard = new Card(installPage);
        auto *sourceLayout = new QVBoxLayout(sourceCard);
        sourceLayout->setContentsMargins(18, 16, 18, 16);
        sourceLayout->setSpacing(8);
        sourceLayout->addWidget(boldLabel(QCoreApplication::translate("Installer", "Android image"), 15, sourceCard));

        download = new QRadioButton(QCoreApplication::translate("Installer", "Download Bliss OS 16.9.7"), sourceCard);
        download->setChecked(true);
        sourceLayout->addWidget(download);

        auto *versionsRow = new QWidget(sourceCard);
        auto *versionsLayout = new QHBoxLayout(versionsRow);
        versionsLayout->setContentsMargins(24, 0, 0, 0);
        versionsLayout->setSpacing(8);
        versions = new QComboBox(versionsRow);
        versions->addItem(QCoreApplication::translate("Installer", "FOSS — no Google Play Services (2.3 GB)"), "foss");
        versions->addItem(QCoreApplication::translate("Installer", "GApps — with Google Play Services (2.4 GB)"), "gapps");
        versions->setAccessibleName(QCoreApplication::translate("Installer", "Bliss OS edition"));
        versions->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        versionsLayout->addWidget(versions);
        sourceLayout->addWidget(versionsRow);

        auto *downloadNote = subtleLabel(QCoreApplication::translate("Installer", "Archived images from SourceForge, verified with SHA-256."), sourceCard);
        downloadNote->setContentsMargins(24, 0, 0, 0);
        sourceLayout->addWidget(downloadNote);

        local = new QRadioButton(QCoreApplication::translate("Installer", "Use a local ISO file"), sourceCard);
        sourceLayout->addWidget(local);

        auto *localRow = new QWidget(sourceCard);
        auto *localLayout = new QHBoxLayout(localRow);
        localLayout->setContentsMargins(24, 0, 0, 0);
        localLayout->setSpacing(8);
        path = new QLineEdit(localRow);
        path->setPlaceholderText(QCoreApplication::translate("Installer", "Choose a trusted Bliss OS ISO"));
        path->setAccessibleName(QCoreApplication::translate("Installer", "Local ISO path"));
        localLayout->addWidget(path, 1);
        browse = new QPushButton(QCoreApplication::translate("Installer", "Browse…"), localRow);
        browse->setIcon(themeIcon(this, "document-open", QStyle::SP_DirOpenIcon));
        localLayout->addWidget(browse);
        sourceLayout->addWidget(localRow);

        automatic = new QCheckBox(QCoreApplication::translate("Installer", "Check GitHub for droid4linux updates automatically"), sourceCard);
        automatic->setChecked(true);
        sourceLayout->addWidget(automatic);
        layout->addWidget(sourceCard);

        auto *systemCard = new Card(installPage);
        auto *systemLayout = new QHBoxLayout(systemCard);
        systemLayout->setContentsMargins(16, 12, 12, 12);
        systemLayout->setSpacing(10);
        scanSpinner = new Spinner(systemCard);
        systemLayout->addWidget(scanSpinner);
        scanIcon = new QLabel(systemCard);
        scanIcon->setFixedSize(20, 20);
        scanIcon->setAlignment(Qt::AlignCenter);
        systemLayout->addWidget(scanIcon);
        auto *statusColumn = new QVBoxLayout;
        statusColumn->setSpacing(2);
        scanStatus = boldLabel(QCoreApplication::translate("Installer", "Checking system requirements…"), 13, systemCard);
        statusColumn->addWidget(scanStatus);
        scanNote = subtleLabel(QCoreApplication::translate("Installer", "Inspecting virtualization, memory, GPU and required tools."), systemCard);
        statusColumn->addWidget(scanNote);
        systemLayout->addLayout(statusColumn, 1);
        detailsButton = new QPushButton(QCoreApplication::translate("Installer", "Details"), systemCard);
        detailsButton->setFlat(true);
        detailsButton->setEnabled(false);
        systemLayout->addWidget(detailsButton);
        recheckButton = new QPushButton(QCoreApplication::translate("Installer", "Recheck"), systemCard);
        recheckButton->setFlat(true);
        recheckButton->setEnabled(false);
        systemLayout->addWidget(recheckButton);
        layout->addWidget(systemCard);
        auto *packages = new QPushButton(QCoreApplication::translate("Installer","Install Linux components…"),installPage);
        layout->addWidget(packages,0,Qt::AlignRight);
        connect(packages,&QPushButton::clicked,this,[this] {
            auto args=components(true);
            if (args.isEmpty()) {
                QMessageBox::information(this,"droid4linux",QCoreApplication::translate("Installer","Unsupported distribution. See the installation guide."));
                return;
            }
            auto message=QCoreApplication::translate("Installer","Install these packages with your distribution's package manager? This may also install or update dependencies.");
            if (QMessageBox::question(this,"droid4linux",message+"\n\n"+args.join(" "),
                QMessageBox::Yes|QMessageBox::Cancel,QMessageBox::Cancel)!=QMessageBox::Yes) return;
            installPage->setEnabled(false);
            scanNote->setText(QCoreApplication::translate("Installer","Installing components…"));
            auto *process=new QProcess(this);
            auto done=[this,process](bool ok) {
                process->deleteLater();
                installPage->setEnabled(true);
                if (!ok) QMessageBox::warning(this,"droid4linux",
                    QCoreApplication::translate("Installer","Installation failed or cancelled. Try the components command in a terminal.")+
                    "\n"+QString::fromUtf8(process->readAllStandardError()).right(480));
                startScan();
            };
            connect(process,&QProcess::finished,this,[done](int code,QProcess::ExitStatus status){done(!code && status==QProcess::NormalExit);});
            connect(process,&QProcess::errorOccurred,this,[done](QProcess::ProcessError e){if(e==QProcess::FailedToStart)done(false);});
            const auto command=args.takeFirst();
            process->start(command,args);
        });

        layout->addStretch(1);
        auto *footer = new QHBoxLayout;
        footer->setSpacing(8);
        auto *folderNote = subtleLabel(QCoreApplication::translate("Installer", "Installs to ") + QDir::toNativeSeparators(baseDir()), installPage);
        folderNote->setWordWrap(false);
        footer->addWidget(folderNote);
        footer->addStretch(1);
        installBackButton = new QPushButton(QCoreApplication::translate("Installer", "Back"), installPage);
        installBackButton->hide();
        footer->addWidget(installBackButton);
        closeInstallButton = new QPushButton(QCoreApplication::translate("Installer", "Close"), installPage);
        footer->addWidget(closeInstallButton);
        installButton = new QPushButton(QCoreApplication::translate("Installer", "Install"), installPage);
        installButton->setIcon(themeIcon(this, "system-software-install", QStyle::SP_DialogSaveButton));
        installButton->setDefault(true);
        footer->addWidget(installButton);
        layout->addLayout(footer);

        connect(download, &QRadioButton::toggled, this, [this](bool) { refreshSourceFields(); });
        connect(local, &QRadioButton::toggled, this, [this](bool) { refreshSourceFields(); });
        connect(path, &QLineEdit::textChanged, this, [this](const QString &) { updateInstallButton(); });
        connect(browse, &QPushButton::clicked, this, [this] {
            const auto iso = QFileDialog::getOpenFileName(this, QCoreApplication::translate("Installer", "Select a Bliss OS Image"),
                QStandardPaths::writableLocation(QStandardPaths::DownloadLocation),
                QCoreApplication::translate("Installer", "ISO images (*.iso *.ISO)"));
            if (!iso.isEmpty())
                path->setText(iso);
        });
        connect(installButton, &QPushButton::clicked, this, [this] { beginInstall(); });
        connect(closeInstallButton, &QPushButton::clicked, this, [this] { reject(); });
        connect(installBackButton, &QPushButton::clicked, this, [this] {
            stopWorker();
            showPage(homePage);
            startUpdateCheck();
        });
        connect(recheckButton, &QPushButton::clicked, this, [this] { startScan(); });
        connect(detailsButton, &QPushButton::clicked, this, [this] {
            if (reportReady) {
                CheckDialog dialog(this, report);
                dialog.exec();
            }
        });
        refreshSourceFields();
    }

    void buildHomePage()
    {
        homePage = new QWidget(pages);
        pages->addWidget(homePage);
        auto *layout = new QVBoxLayout(homePage);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(14);

        auto *installedCard = new Card(homePage);
        auto *installedLayout = new QVBoxLayout(installedCard);
        installedLayout->setContentsMargins(18, 16, 18, 12);
        installedLayout->setSpacing(4);
        installedTitle = boldLabel(QCoreApplication::translate("Installer", "droid4linux is installed"), 17, installedCard);
        installedLayout->addWidget(installedTitle);
        installedDetail = subtleLabel("", installedCard);
        installedLayout->addWidget(installedDetail);
        auto *reinstallRow = new QHBoxLayout;
        auto *removeButton = new QPushButton(QCoreApplication::translate("Installer", "Uninstall…"), installedCard);
        removeButton->setFlat(true);
        reinstallRow->addWidget(removeButton);
        connect(removeButton, &QPushButton::clicked, this, &InstallerWindow::confirmUninstall);
        reinstallRow->addStretch(1);
        reinstallButton = new QPushButton(QCoreApplication::translate("Installer", "Change image or reinstall…"), installedCard);
        reinstallButton->setFlat(true);
        reinstallRow->addWidget(reinstallButton);
        installedLayout->addLayout(reinstallRow);
        layout->addWidget(installedCard);

        auto *updateCard = new Card(homePage);
        auto *updateLayout = new QHBoxLayout(updateCard);
        updateLayout->setContentsMargins(16, 12, 16, 12);
        updateLayout->setSpacing(12);
        updateSpinner = new Spinner(updateCard);
        updateLayout->addWidget(updateSpinner, 0, Qt::AlignVCenter);
        updateIcon = new QLabel(updateCard);
        updateIcon->setFixedSize(20, 20);
        updateIcon->setAlignment(Qt::AlignCenter);
        updateIcon->hide();
        updateLayout->addWidget(updateIcon, 0, Qt::AlignVCenter);
        auto *updateColumn = new QVBoxLayout;
        updateColumn->setSpacing(2);
        updateTitle = boldLabel(QCoreApplication::translate("Installer", "Checking GitHub for updates…"), 14, updateCard);
        updateColumn->addWidget(updateTitle);
        updateDetail = subtleLabel("", updateCard);
        updateColumn->addWidget(updateDetail);
        updateLayout->addLayout(updateColumn, 1);
        updateButton = new QPushButton(QCoreApplication::translate("Installer", "Check Now"), updateCard);
        updateButton->hide();
        updateLayout->addWidget(updateButton, 0, Qt::AlignVCenter);
        layout->addWidget(updateCard);

        layout->addStretch(1);
        auto *footer = new QHBoxLayout;
        footer->setSpacing(8);
        closeHomeButton = new QPushButton(QCoreApplication::translate("Installer", "Close"), homePage);
        footer->addWidget(closeHomeButton);
        footer->addStretch(1);
        managerButton = new QPushButton(QCoreApplication::translate("Installer", "Open manager"), homePage);
        managerButton->setIcon(themeIcon(this, "system-run", QStyle::SP_ComputerIcon));
        managerButton->setDefault(true);
        footer->addWidget(managerButton);
        layout->addLayout(footer);

        connect(reinstallButton, &QPushButton::clicked, this, [this] { showInstallPage(); });
        connect(closeHomeButton, &QPushButton::clicked, this, [this] { reject(); });
        connect(managerButton, &QPushButton::clicked, this, [this] { openManager(); });
        connect(updateButton, &QPushButton::clicked, this, [this] {
            if (worker)
                return;
            if (hasUpdate) {
                Options opt;
                opt.command = "update";
                beginOperation(opt);
            } else {
                startUpdateCheck();
            }
        });
    }

    void buildProgressPage()
    {
        progressPage = new QWidget(pages);
        pages->addWidget(progressPage);
        auto *layout = new QVBoxLayout(progressPage);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(12);
        layout->addStretch(1);
        progressTitle = boldLabel(QCoreApplication::translate("Installer", "Installing droid4linux…"), 20, progressPage);
        progressTitle->setAlignment(Qt::AlignHCenter);
        layout->addWidget(progressTitle);
        progressStatus = subtleLabel(QCoreApplication::translate("Installer", "Preparing…"), progressPage);
        progressStatus->setAlignment(Qt::AlignHCenter);
        layout->addWidget(progressStatus);
        progressBar = new AnimatedProgressBar(progressPage);
        layout->addWidget(progressBar);
        progressPercent = boldLabel("", 15, progressPage);
        progressPercent->setAlignment(Qt::AlignHCenter);
        layout->addWidget(progressPercent);
        layout->addStretch(1);
        auto *footer = new QHBoxLayout;
        footer->addStretch(1);
        cancelButton = new QPushButton(QCoreApplication::translate("Installer", "Cancel"), progressPage);
        footer->addWidget(cancelButton);
        layout->addLayout(footer);
        connect(cancelButton, &QPushButton::clicked, this, [this] {
            if (!worker)
                return;
            worker->requestInterruption();
            cancelButton->setEnabled(false);
            progressStatus->setText(QCoreApplication::translate("Installer", "Cancelling…"));
        });
    }

    void buildResultPage()
    {
        resultPage = new QWidget(pages);
        pages->addWidget(resultPage);
        auto *layout = new QVBoxLayout(resultPage);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(8);
        layout->addStretch(1);
        resultBadge = new AnimatedBadge(resultPage);
        layout->addWidget(resultBadge, 0, Qt::AlignHCenter);
        resultTitle = boldLabel("", 21, resultPage);
        resultTitle->setAlignment(Qt::AlignHCenter);
        layout->addWidget(resultTitle);
        resultMessage = subtleLabel("", resultPage);
        resultMessage->setAlignment(Qt::AlignHCenter);
        resultMessage->setTextInteractionFlags(Qt::TextSelectableByMouse);
        layout->addWidget(resultMessage);
        layout->addStretch(1);
        auto *footer = new QHBoxLayout;
        footer->setSpacing(8);
        resultBackButton = new QPushButton(QCoreApplication::translate("Installer", "Back"), resultPage);
        resultBackButton->hide();
        footer->addWidget(resultBackButton);
        footer->addStretch(1);
        resultCloseButton = new QPushButton(QCoreApplication::translate("Installer", "Close"), resultPage);
        footer->addWidget(resultCloseButton);
        resultManagerButton = new QPushButton(QCoreApplication::translate("Installer", "Open manager"), resultPage);
        resultManagerButton->setIcon(themeIcon(this, "system-run", QStyle::SP_ComputerIcon));
        resultManagerButton->setDefault(true);
        footer->addWidget(resultManagerButton);
        layout->addLayout(footer);

        connect(resultBackButton, &QPushButton::clicked, this, [this] {
            if (state.isEmpty() || !hasNativeEmulator(state))
                showInstallPage();
            else {
                showPage(homePage);
                startUpdateCheck();
            }
        });
        connect(resultCloseButton, &QPushButton::clicked, this, [this] { accept(); });
        connect(resultManagerButton, &QPushButton::clicked, this, [this] { openManager(); });
    }

    void refreshSourceFields()
    {
        const bool manual = local->isChecked();
        versions->setEnabled(!manual);
        path->setEnabled(manual);
        browse->setEnabled(manual);
        updateInstallButton();
    }

    void updateInstallButton()
    {
        if (!installButton)
            return;
        const bool sourceReady = download->isChecked() || !path->text().trimmed().isEmpty();
        installButton->setEnabled(!worker && reportReady && !report.blocked() && sourceReady);
    }

    void startScan()
    {
        if (scanWatcher.isRunning())
            return;
        reportReady = false;
        scanSpinner->show();
        scanIcon->hide();
        scanStatus->setText(QCoreApplication::translate("Installer", "Checking system requirements…"));
        scanNote->setText(QCoreApplication::translate("Installer", "Inspecting virtualization, memory, GPU and required tools."));
        detailsButton->setEnabled(false);
        recheckButton->setEnabled(false);
        updateInstallButton();
        scanWatcher.setFuture(QtConcurrent::run(diagnose));
    }

    void finishScan()
    {
        scanSpinner->hide();
        scanIcon->show();
        const bool ready = !report.blocked();
        scanIcon->setPixmap(themeIcon(this, ready ? "dialog-ok-apply" : "dialog-error",
                                      ready ? QStyle::SP_DialogApplyButton : QStyle::SP_MessageBoxCritical)
                                .pixmap(20, 20));
        scanStatus->setText(ready ? QCoreApplication::translate("Installer", "System ready") : QCoreApplication::translate("Installer", "System requirements not met"));
        scanNote->setText(ready
            ? QCoreApplication::translate("Installer", "RAM, CPU and graphics are configured later in the instance manager.")
            : QCoreApplication::translate("Installer", "Resolve the failed checks and click Recheck. Open Details for instructions."));
        detailsButton->setEnabled(true);
        recheckButton->setEnabled(true);
        updateInstallButton();
    }

    void showInstallPage()
    {
        stopWorker();
        showPage(installPage);
        startScan();
    }

    void beginInstall()
    {
        if (worker || !reportReady || report.blocked())
            return;
        Options opt;
        opt.command = "install";
        opt.source = versions->currentData().toString();
        if (local->isChecked())
            opt.iso = path->text().trimmed();
        opt.automatic = automatic->isChecked();
        opt.memory = report.memory;
        opt.cores = report.cores;
        opt.venus = false;
        beginOperation(opt);
    }

    void beginOperation(const Options &options)
    {
        if (worker)
            return;
        operation = options.command == "update" ? Operation::Update : Operation::Install;
        lastOperation = operation;
        progressTitle->setText(operation == Operation::Update ? QCoreApplication::translate("Installer", "Updating droid4linux…")
                                                              : QCoreApplication::translate("Installer", "Installing droid4linux…"));
        progressStatus->setText(QCoreApplication::translate("Installer", "Preparing…"));
        progressPercent->setText("");
        progressBar->setValue(-1);
        cancelButton->setEnabled(true);
        showPage(progressPage);
        worker = QThread::create([this, options] {
            QString result;
            bool ok = true;
            try {
                result = run(options, [this](const QString &text, int percent) {
                    QMetaObject::invokeMethod(this, [this, text, percent] {
                        if (!worker)
                            return;
                        if (percent < 0) {
                            progressBar->setValue(-1);
                            progressPercent->setText("");
                        } else {
                            progressBar->setValue(percent);
                            progressPercent->setText(QString("%1%").arg(percent));
                        }
                        progressStatus->setText(text);
                    }, Qt::QueuedConnection);
                });
            } catch (const std::exception &error) {
                ok = false;
                result = QString::fromUtf8(error.what());
            }
            QMetaObject::invokeMethod(this, [this, result, ok] {
                if (!worker)
                    return;
                worker->wait();
                worker->deleteLater();
                worker = nullptr;
                operation = Operation::None;
                finishOperation(result, ok);
            }, Qt::QueuedConnection);
        });
        worker->start();
    }

    void finishOperation(const QString &result, bool ok)
    {
        if (!ok) {
            const bool cancelled = result == QCoreApplication::translate("Installer", "Cancelled.");
            showPage(resultPage);
            resultBadge->play(cancelled ? AnimatedBadge::Warning : AnimatedBadge::Error);
            resultTitle->setText(cancelled ? QCoreApplication::translate("Installer", "Cancelled") : QCoreApplication::translate("Installer", "Something went wrong"));
            resultMessage->setText(cancelled ? QCoreApplication::translate("Installer", "The operation was cancelled.") : result);
            resultManagerButton->hide();
            resultBackButton->show();
            resultCloseButton->show();
            return;
        }
        loadInstalledState();
        const bool updated = lastOperation == Operation::Update;
        showPage(resultPage);
        resultBadge->play(AnimatedBadge::Success);
        resultTitle->setText(updated ? QCoreApplication::translate("Installer", "Update complete") : QCoreApplication::translate("Installer", "Installation complete"));
        resultMessage->setText(updated ? result : result + QCoreApplication::translate("Installer", "\n\nOpen the manager and choose Install Android to keep your apps and files. Live sessions discard changes when closed."));
        resultManagerButton->show();
        resultBackButton->hide();
        resultCloseButton->show();

        hasUpdate = false;
        availableVersion.clear();
        updateSpinner->hide();
        updateIcon->show();
        updateIcon->setPixmap(themeIcon(this, "dialog-ok-apply", QStyle::SP_DialogApplyButton).pixmap(20, 20));
        updateTitle->setText("droid4linux " + state["version"].toString() + QCoreApplication::translate("Installer", " is ready"));
        updateDetail->setText(QCoreApplication::translate("Installer", "Adjust hardware in the manager and map keys in the player."));
        updateButton->setText(QCoreApplication::translate("Installer", "Check Again"));
        updateButton->setVisible(true);
        updateButton->setEnabled(true);
    }

    void startUpdateCheck()
    {
        if (worker || state.isEmpty())
            return;
        operation = Operation::Check;
        hasUpdate = false;
        availableVersion.clear();
        updateSpinner->show();
        updateIcon->hide();
        updateTitle->setText(QCoreApplication::translate("Installer", "Checking GitHub for updates…"));
        updateDetail->setText(QCoreApplication::translate("Installer", "Looking for the latest droid4linux release."));
        updateButton->hide();
        updateButton->setEnabled(false);
        worker = QThread::create([this] {
            QString version;
            QString error;
            try {
                const auto release = latestRelease([this](const QString &text, int percent) {
                    QMetaObject::invokeMethod(this, [this, text, percent] {
                        if (operation != Operation::Check || !worker)
                            return;
                        updateDetail->setText(percent >= 0 ? QString("%1 (%2%)").arg(text).arg(percent) : text);
                    }, Qt::QueuedConnection);
                });
                version = release.version;
            } catch (const std::exception &exception) {
                error = QString::fromUtf8(exception.what());
            }
            QMetaObject::invokeMethod(this, [this, version, error] {
                if (operation != Operation::Check || !worker)
                    return;
                worker->wait();
                worker->deleteLater();
                worker = nullptr;
                operation = Operation::None;
                finishUpdateCheck(version, error);
            }, Qt::QueuedConnection);
        });
        worker->start();
    }

    void finishUpdateCheck(const QString &version, const QString &error)
    {
        updateSpinner->hide();
        updateIcon->show();
        if (!error.isEmpty()) {
            hasUpdate = false;
            updateIcon->setPixmap(themeIcon(this, "dialog-warning", QStyle::SP_MessageBoxWarning).pixmap(20, 20));
            updateTitle->setText(QCoreApplication::translate("Installer", "Update check failed"));
            updateDetail->setText(error.simplified());
            updateButton->setText(QCoreApplication::translate("Installer", "Try Again"));
            updateButton->setVisible(true);
            updateButton->setEnabled(true);
            return;
        }
        const QString current = state["version"].toString();
        if (QVersionNumber::fromString(version) > QVersionNumber::fromString(current)) {
            hasUpdate = true;
            availableVersion = version;
            updateIcon->setPixmap(themeIcon(this, "software-update-available",
                                            QStyle::SP_MessageBoxInformation).pixmap(20, 20));
            updateTitle->setText(QCoreApplication::translate("Installer", "Update available · v") + version);
            updateDetail->setText(QCoreApplication::translate("Installer", "Installed v") + current + QCoreApplication::translate("Installer", ". Download the latest release from GitHub."));
            updateButton->setText(QCoreApplication::translate("Installer", "Update to v") + version);
        } else {
            hasUpdate = false;
            availableVersion.clear();
            updateIcon->setPixmap(themeIcon(this, "dialog-ok-apply", QStyle::SP_DialogApplyButton).pixmap(20, 20));
            updateTitle->setText(QCoreApplication::translate("Installer", "droid4linux is up to date"));
            updateDetail->setText(QCoreApplication::translate("Installer", "Installed v") + current + QCoreApplication::translate("Installer", " · Checked GitHub for the latest release."));
            updateButton->setText(QCoreApplication::translate("Installer", "Check Again"));
        }
        updateButton->setVisible(true);
        updateButton->setEnabled(true);
    }

    void loadInstalledState()
    {
        state = installed();
        if (state.isEmpty()) {
            hero->setBadge(QCoreApplication::translate("Installer", "Setup"));
            installButton->setText(QCoreApplication::translate("Installer", "Install"));
            installBackButton->hide();
            return;
        }
        const QString version = state["version"].toString();
        hero->setBadge("v" + version);
        installedTitle->setText("droid4linux " + version + QCoreApplication::translate("Installer", " is installed"));
        QString detail = QFileInfo(state["iso"].toString()).fileName();
        if (detail.isEmpty())
            detail = QCoreApplication::translate("Installer", "Managed image");
        detail += " · " + QDir::toNativeSeparators(baseDir());
        if (state.contains("automatic"))
            detail += state["automatic"].toBool() ? QCoreApplication::translate("Installer", " · Automatic updates on") : QCoreApplication::translate("Installer", " · Automatic updates off");
        installedDetail->setText(detail);
        automatic->setChecked(state["automatic"].toBool(true));
        const auto source = state["source"].toString();
        if (source == "gapps")
            versions->setCurrentIndex(1);
        else if (source == "foss")
            versions->setCurrentIndex(0);
        if (source == "local") {
            local->setChecked(true);
            path->setText(state["iso"].toString());
        } else {
            download->setChecked(true);
        }
        installButton->setText(QCoreApplication::translate("Installer", "Reinstall"));
        installBackButton->setVisible(hasNativeEmulator(state));
        refreshSourceFields();
    }

    void confirmUninstall()
    {
        stopWorker();
        QMessageBox prompt(QMessageBox::Question, "droid4linux",
            QCoreApplication::translate("Installer", "Uninstall droid4linux and remove its menu entries?"),
            QMessageBox::Cancel, this);
        auto *keep = new QCheckBox(QCoreApplication::translate("Installer", "Keep Android images, instances, disks and snapshots"));
        keep->setChecked(true);
        prompt.setCheckBox(keep);
        auto *remove = prompt.addButton(QCoreApplication::translate("Installer", "Uninstall"), QMessageBox::DestructiveRole);
        prompt.setDefaultButton(QMessageBox::Cancel);
        const auto explain = [&prompt, remove](bool checked) {
            prompt.setInformativeText(checked
                ? QCoreApplication::translate("Installer", "Your Android data will be available when you reinstall.")
                : QCoreApplication::translate("Installer", "All managed Android apps, files, disks and snapshots will be permanently deleted."));
            remove->setText(checked ? QCoreApplication::translate("Installer", "Uninstall")
                                    : QCoreApplication::translate("Installer", "Uninstall and delete data"));
        };
        connect(keep, &QCheckBox::toggled, &prompt, explain);
        explain(true);
        prompt.exec();
        if (prompt.clickedButton() == remove) {
            try {
                const auto result = uninstall(keep->isChecked());
                QMessageBox::information(this, "droid4linux", result);
                accept();
                return;
            } catch (const std::exception &error) {
                QMessageBox::warning(this, "droid4linux", QString::fromUtf8(error.what()));
            }
        }
        startUpdateCheck();
    }

    void openManager()
    {
        stopWorker();
        const auto launcher = baseDir() + "/droid4linux-installer";
        if (QProcess::startDetached(launcher, {"launch", "--manager"})) {
            accept();
            return;
        }
        QMessageBox::warning(this, "droid4linux", QCoreApplication::translate("Installer", "Could not start droid4linux."));
    }

    void stopWorker()
    {
        if (!worker)
            return;
        worker->requestInterruption();
        worker->wait();
        delete worker;
        worker = nullptr;
        operation = Operation::None;
    }

    QJsonObject state;
    Report report;
    bool reportReady = false;
    QFutureWatcher<Report> scanWatcher;
    QThread *worker = nullptr;
    Operation operation = Operation::None;
    Operation lastOperation = Operation::None;
    bool hasUpdate = false;
    QString availableVersion;

    HeroHeader *hero = nullptr;
    QStackedWidget *pages = nullptr;

    QWidget *installPage = nullptr;
    QRadioButton *download = nullptr;
    QRadioButton *local = nullptr;
    QComboBox *versions = nullptr;
    QLineEdit *path = nullptr;
    QPushButton *browse = nullptr;
    QCheckBox *automatic = nullptr;
    Spinner *scanSpinner = nullptr;
    QLabel *scanIcon = nullptr;
    QLabel *scanStatus = nullptr;
    QLabel *scanNote = nullptr;
    QPushButton *detailsButton = nullptr;
    QPushButton *recheckButton = nullptr;
    QPushButton *installBackButton = nullptr;
    QPushButton *closeInstallButton = nullptr;
    QPushButton *installButton = nullptr;

    QWidget *homePage = nullptr;
    QLabel *installedTitle = nullptr;
    QLabel *installedDetail = nullptr;
    QPushButton *reinstallButton = nullptr;
    Spinner *updateSpinner = nullptr;
    QLabel *updateIcon = nullptr;
    QLabel *updateTitle = nullptr;
    QLabel *updateDetail = nullptr;
    QPushButton *updateButton = nullptr;
    QPushButton *closeHomeButton = nullptr;
    QPushButton *managerButton = nullptr;

    QWidget *progressPage = nullptr;
    QLabel *progressTitle = nullptr;
    QLabel *progressStatus = nullptr;
    QLabel *progressPercent = nullptr;
    AnimatedProgressBar *progressBar = nullptr;
    QPushButton *cancelButton = nullptr;

    QWidget *resultPage = nullptr;
    AnimatedBadge *resultBadge = nullptr;
    QLabel *resultTitle = nullptr;
    QLabel *resultMessage = nullptr;
    QPushButton *resultBackButton = nullptr;
    QPushButton *resultCloseButton = nullptr;
    QPushButton *resultManagerButton = nullptr;
};
}

int showWindow()
{
    QApplication::setQuitOnLastWindowClosed(false);
    try {
        InstallerWindow window;
        return window.exec();
    } catch (const std::exception &error) {
        QMessageBox::critical(nullptr, "droid4linux", QString::fromUtf8(error.what()));
        return 1;
    }
}
