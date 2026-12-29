#include "diagnostics.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QFutureWatcher>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QtConcurrentRun>

bool setup(Options &opt) {
    const auto state = installed();
    QDialog dialog;
    dialog.setWindowTitle("Set Up droid4linux");
    dialog.setWindowIcon(QIcon::fromTheme("system-software-install"));
    auto *layout = new QVBoxLayout(&dialog);
    auto *title = new QLabel("<h2>Check Your System</h2>");
    layout->addWidget(title);
    layout->addWidget(new QLabel("Select a check for setup instructions. No system settings will be changed."));
    auto *list = new QTreeWidget;
    list->setRootIsDecorated(false);
    list->setHeaderLabels({"Component", "Status", "Details"});
    list->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    list->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    list->setAlternatingRowColors(true);
    list->setMinimumHeight(list->fontMetrics().height() * 14);
    layout->addWidget(list, 1);
    auto *advice = new QLabel;
    advice->setTextFormat(Qt::PlainText);
    advice->setWordWrap(true);
    advice->setTextInteractionFlags(Qt::TextSelectableByMouse);
    advice->setMinimumHeight(advice->fontMetrics().height() * 3);
    layout->addWidget(advice);
    auto *form = new QFormLayout;
    form->setFieldGrowthPolicy(QFormLayout::ExpandingFieldsGrow);
    auto *memory = new QSpinBox;
    memory->setRange(2, 16);
    memory->setSuffix(" GiB");
    auto *cores = new QSpinBox;
    cores->setRange(2, 16);
    auto *gpu = new QComboBox;
    gpu->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    gpu->setMinimumContentsLength(23);
    gpu->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    auto *separate = new QCheckBox("Open Android in a &separate window");
    form->addRow("Guest &memory:", memory);
    form->addRow("&Virtual CPUs:", cores);
    form->addRow("&Graphics:", gpu);
    form->addRow("", separate);
    layout->addLayout(form);
    auto *feedback = new QLabel;
    feedback->setWordWrap(true);
    layout->addWidget(feedback);
    auto *actions = new QDialogButtonBox(QDialogButtonBox::Cancel);
    auto *again = actions->addButton("Check &Again", QDialogButtonBox::ActionRole);
    auto *next = actions->addButton("&Next", QDialogButtonBox::AcceptRole);
    next->setDefault(true);
    layout->addWidget(actions);
    QFutureWatcher<Report> watcher;
    Report report;
    const auto validate = [&] {
        opt.memory = memory->value();
        opt.cores = cores->value();
        opt.separate = separate->isChecked();
        opt.venus = gpu->currentIndex() == 1;
        auto issue = report.validate(opt);
        next->setEnabled(!watcher.isRunning() && !report.checks.isEmpty() && issue.isEmpty());
        if (issue.isEmpty() && (opt.memory > report.availableGiB - 2 || opt.cores >= report.cpuCount))
            issue = "This allocation leaves little room for Linux. Consider reducing RAM or CPU use.";
        if (issue.isEmpty() && opt.venus)
            issue = "Venus is experimental. Guest Vulkan has not been confirmed.";
        if (issue.isEmpty())
            issue = QString("Recommended: %1 GiB, %2 vCPUs and VirGL.").arg(report.memory).arg(report.cores);
        feedback->setText(issue);
    };
    const auto scan = [&] {
        again->setEnabled(false);
        next->setEnabled(false);
        list->clear();
        advice->setText("Checking virtualization, memory, GPU and tools…");
        feedback->clear();
        watcher.setFuture(QtConcurrent::run(diagnose));
    };
    QObject::connect(&watcher, &QFutureWatcherBase::finished, &dialog, [&] {
        report = watcher.result();
        int selected = 0;
        for (const auto &item : report.checks) {
            const QString status = item.level == Check::Pass ? "Ready" : item.level == Check::Warning ? "Review" : "Failed";
            auto *row = new QTreeWidgetItem(list, {item.name, status, item.result});
            row->setIcon(1, QIcon::fromTheme(item.level == Check::Pass ? "emblem-ok" :
                                             item.level == Check::Warning ? "dialog-warning" : "dialog-error"));
            row->setToolTip(2, item.result);
            if (item.level > report.checks[selected].level)
                selected = list->topLevelItemCount() - 1;
        }
        list->setCurrentItem(list->topLevelItem(selected));

        const bool first = !opt.memory;
        const int ram = first ? state["memory"].toInt(report.memory) : opt.memory;
        const int count = first ? state["cores"].toInt(report.cores) : opt.cores;
        const bool experimental = first ? state["venus"].toBool() : opt.venus;
        const bool split = first ? state["separate"].toBool(report.separate) : opt.separate;
        memory->setValue(ram);
        cores->setValue(count);
        gpu->clear();
        gpu->addItem("VirGL (OpenGL ES)");
        if (report.venus) {
            gpu->addItem("Venus (experimental)");
            gpu->setCurrentIndex(experimental ? 1 : 0);
        }
        separate->setChecked(split);
        again->setEnabled(true);
        validate();
        if (next->isEnabled()) { next->setDefault(true); next->setFocus(); }
        else list->setFocus();
    });
    QObject::connect(list, &QTreeWidget::currentItemChanged, &dialog, [&](QTreeWidgetItem *item) {
        if (item)
            advice->setText(report.checks.at(list->indexOfTopLevelItem(item)).advice);
    });
    QObject::connect(memory, &QSpinBox::valueChanged, &dialog, validate);
    QObject::connect(cores, &QSpinBox::valueChanged, &dialog, validate);
    QObject::connect(gpu, &QComboBox::currentIndexChanged, &dialog, validate);
    QObject::connect(separate, &QCheckBox::toggled, &dialog, validate);
    QObject::connect(again, &QPushButton::clicked, &dialog, scan);
    QObject::connect(actions, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(actions, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    dialog.resize(680, 716);
    scan();
    return dialog.exec() == QDialog::Accepted;
}
