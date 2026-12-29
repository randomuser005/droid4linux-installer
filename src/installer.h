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

struct ReleaseInfo {
    QString tag;
    QString version;
    QString url;
    QString sha;
};

QString baseDir();
QString uninstall(bool keepData);
QJsonObject installed();
ReleaseInfo latestRelease(const Progress &progress);
QString run(const Options &options, const Progress &progress);
bool hasNativeEmulator(const QJsonObject &state);
int launch(const Progress &progress, bool offline, bool manager);
int showWindow();
