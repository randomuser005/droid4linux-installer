#pragma once
#include <QJsonObject>
#include <functional>

struct Options {
    QString command = "install";
    QString source = "foss";
    QString iso;
    bool automatic = true;
    bool offline = false;
    int memory = 0;
    int cores = 0;
    bool venus = false;
    bool separate = false;
};

using Progress = std::function<void(const QString &, int)>;

QString baseDir();
QJsonObject installed();
QString run(const Options &options, const Progress &progress);
int launch(const Progress &progress, bool offline);
bool setup(Options &opt);
int showWindow();
