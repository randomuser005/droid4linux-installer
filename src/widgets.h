#pragma once

#include <QCoreApplication>
#include <QColor>
#include <QPixmap>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>

QColor mixColors(const QColor &a, const QColor &b, qreal ratio);

class HeroHeader : public QWidget {
public:
    explicit HeroHeader(QWidget *parent = nullptr);
    void setBadge(const QString &text);
    void setSubtitle(const QString &text);
    QSize sizeHint() const override { return {680, 132}; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    QPixmap logo;
    QString subtitle = QCoreApplication::translate("Installer", "Android on Linux");
    QString badge;
    QTimer timer;
    qreal phase = 0;
};

class Spinner : public QWidget {
public:
    explicit Spinner(QWidget *parent = nullptr);
    QSize sizeHint() const override { return {18, 18}; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    QTimer timer;
    qreal angle = 0;
};

class AnimatedProgressBar : public QWidget {
public:
    explicit AnimatedProgressBar(QWidget *parent = nullptr);
    void setValue(int value);
    int value() const { return current; }
    QSize sizeHint() const override { return {320, 14}; }

protected:
    void paintEvent(QPaintEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    int current = 0;
    qreal shown = 0;
    qreal phase = 0;
    QTimer timer;
    QVariantAnimation animation;
};

class AnimatedBadge : public QWidget {
public:
    enum Kind { Success, Error, Warning };
    explicit AnimatedBadge(QWidget *parent = nullptr);
    void play(Kind kind);
    QSize sizeHint() const override { return {88, 88}; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Kind kind = Success;
    qreal progress = 1;
    QVariantAnimation animation;
};

class Card : public QWidget {
public:
    explicit Card(QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};
