#pragma once
#include "installer.h"
#include <QList>

struct Check {
    enum Level { Pass, Warning, Error };
    QString name;
    Level level;
    QString result;
    QString advice;
};

struct Report {
    QList<Check> checks;
    int memory = 2;
    int cores = 2;
    int availableGiB = 0;
    int cpuCount = 0;
    bool venus = false;
    bool separate = false;
    bool blocked() const;
    QString describe() const;
    QString validate(const Options &opt) const;
};
Report diagnose();
