#include "widgets.h"

#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>
#include <QShowEvent>
#include <QHideEvent>
#include <cmath>

namespace {
qreal clamp01(qreal value)
{
    return qBound<qreal>(0.0, value, 1.0);
}

qreal luminance(const QColor &color)
{
    const auto channel = [](qreal value) {
        return value <= 0.03928 ? value / 12.92 : std::pow((value + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * channel(color.redF()) + 0.7152 * channel(color.greenF())
        + 0.0722 * channel(color.blueF());
}

QColor readableOn(const QColor &background)
{
    return luminance(background) > 0.48 ? QColor(20, 24, 28) : QColor(255, 255, 255);
}

qreal easeOutBack(qreal t)
{
    constexpr qreal c1 = 1.70158;
    constexpr qreal c3 = c1 + 1;
    const qreal x = t - 1;
    return 1 + c3 * x * x * x + c1 * x * x;
}
}

QColor mixColors(const QColor &a, const QColor &b, qreal ratio)
{
    const qreal t = clamp01(ratio);
    if (t <= 0)
        return a;
    if (t >= 1)
        return b;
    return QColor::fromRgbF(a.redF() * (1 - t) + b.redF() * t,
                            a.greenF() * (1 - t) + b.greenF() * t,
                            a.blueF() * (1 - t) + b.blueF() * t,
                            a.alphaF() * (1 - t) + b.alphaF() * t);
}

HeroHeader::HeroHeader(QWidget *parent) : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setMinimumHeight(132);
    setMaximumHeight(132);
    QPixmap source(":/logo.png");
    if (!source.isNull())
        logo = source.scaled(256, 256, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    timer.setInterval(33);
    connect(&timer, &QTimer::timeout, this, [this] {
        phase += 0.055;
        update();
    });
}

void HeroHeader::setBadge(const QString &text)
{
    badge = text;
    update();
}

void HeroHeader::setSubtitle(const QString &text)
{
    subtitle = text;
    update();
}

void HeroHeader::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    timer.start();
}

void HeroHeader::hideEvent(QHideEvent *event)
{
    timer.stop();
    QWidget::hideEvent(event);
}

void HeroHeader::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    const QPalette pal = palette();
    const QColor window = pal.color(QPalette::Window);
    const QColor accent = pal.color(QPalette::Highlight);
    const QColor text = pal.color(QPalette::WindowText);
    const bool dark = window.lightnessF() < 0.5;
    const QRectF rect = this->rect();

    QLinearGradient background(rect.topLeft(), rect.bottomRight());
    background.setColorAt(0.0, mixColors(window, accent, dark ? 0.34 : 0.22));
    background.setColorAt(0.55, mixColors(window, accent, dark ? 0.13 : 0.08));
    background.setColorAt(1.0, mixColors(window, accent, dark ? 0.04 : 0.02));
    painter.fillRect(rect, background);

    painter.setClipRect(rect);
    const qreal wave = std::sin(phase);
    const qreal breathe = 0.5 + 0.5 * std::sin(phase * 1.35);
    const QPointF logoCenter(34 + 46, height() * 0.5 + wave * 2.4);
    QRadialGradient halo(logoCenter, 78 + breathe * 8);
    halo.setColorAt(0.0, QColor(accent.red(), accent.green(), accent.blue(), int(70 + breathe * 45)));
    halo.setColorAt(0.65, QColor(accent.red(), accent.green(), accent.blue(), 22));
    halo.setColorAt(1.0, QColor(accent.red(), accent.green(), accent.blue(), 0));
    painter.setPen(Qt::NoPen);
    painter.setBrush(halo);
    painter.drawEllipse(logoCenter, 82, 82);

    const QPointF blob(width() * 0.79 + std::sin(phase * 0.45) * 20,
                       height() * 0.18 + std::cos(phase * 0.38) * 12);
    QRadialGradient decoration(blob, 170);
    decoration.setColorAt(0.0, QColor(accent.red(), accent.green(), accent.blue(), dark ? 34 : 26));
    decoration.setColorAt(1.0, QColor(accent.red(), accent.green(), accent.blue(), 0));
    painter.setBrush(decoration);
    painter.drawEllipse(blob, 170, 170);

    if (!logo.isNull()) {
        const QRectF logoRect(34, height() * 0.5 - 43 + wave * 2.4, 86, 86);
        painter.drawPixmap(logoRect, logo, QRectF(logo.rect()));
    }

    QFont titleFont = font();
    titleFont.setPixelSize(26);
    titleFont.setBold(true);
    painter.setFont(titleFont);
    painter.setPen(text);
    const qreal textX = 140;
    const QFontMetrics titleMetrics(titleFont);
    painter.drawText(QRectF(textX, height() * 0.5 - 29, width() - textX - 140, 34),
                     Qt::AlignLeft | Qt::AlignVCenter, "droid4linux");

    QFont subtitleFont = font();
    subtitleFont.setPixelSize(13);
    painter.setFont(subtitleFont);
    painter.setPen(QColor(text.red(), text.green(), text.blue(), 195));
    const QFontMetrics subtitleMetrics(subtitleFont);
    const QString shownSubtitle = subtitleMetrics.elidedText(subtitle, Qt::ElideRight,
                                                             qMax(80, int(width() - textX - 140)));
    painter.drawText(QRectF(textX, height() * 0.5 + 3, width() - textX - 130, 22),
                     Qt::AlignLeft | Qt::AlignVCenter, shownSubtitle);

    if (!badge.isEmpty()) {
        QFont badgeFont = font();
        badgeFont.setPixelSize(12);
        badgeFont.setBold(true);
        painter.setFont(badgeFont);
        const QFontMetrics metrics(badgeFont);
        const int pillWidth = metrics.horizontalAdvance(badge) + 22;
        const QRectF pill(width() - pillWidth - 26, height() * 0.5 - 15, pillWidth, 30);
        const QColor pillColor = dark ? QColor(255, 255, 255, 30) : QColor(0, 0, 0, 22);
        painter.setPen(QPen(QColor(255, 255, 255, dark ? 42 : 0), 1));
        painter.setBrush(pillColor);
        painter.drawRoundedRect(pill, 15, 15);
        painter.setPen(dark ? QColor(255, 255, 255, 235) : QColor(20, 24, 28, 225));
        painter.drawText(pill, Qt::AlignCenter, badge);
    }

    painter.setClipping(false);
    painter.setPen(QPen(mixColors(window, text, 0.16), 1));
    painter.drawLine(QPointF(0, height() - 0.5), QPointF(width(), height() - 0.5));
}

Spinner::Spinner(QWidget *parent) : QWidget(parent)
{
    setFixedSize(18, 18);
    timer.setInterval(16);
    connect(&timer, &QTimer::timeout, this, [this] {
        angle += 7.5;
        if (angle >= 360)
            angle -= 360;
        update();
    });
}

void Spinner::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    timer.start();
}

void Spinner::hideEvent(QHideEvent *event)
{
    timer.stop();
    QWidget::hideEvent(event);
}

void Spinner::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QColor accent = palette().color(QPalette::Highlight);
    const QRectF arc(2.5, 2.5, width() - 5, height() - 5);
    painter.setPen(QPen(QColor(accent.red(), accent.green(), accent.blue(), 55), 2.2,
                        Qt::SolidLine, Qt::RoundCap));
    painter.drawEllipse(arc);
    painter.setPen(QPen(accent, 2.2, Qt::SolidLine, Qt::RoundCap));
    painter.drawArc(arc, int(-angle * 16), int(105 * 16));
}

AnimatedProgressBar::AnimatedProgressBar(QWidget *parent) : QWidget(parent)
{
    setFixedHeight(14);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    timer.setInterval(33);
    connect(&timer, &QTimer::timeout, this, [this] {
        phase += 0.025;
        if (phase > 1.0)
            phase -= 1.0;
        update();
    });
    animation.setDuration(190);
    animation.setEasingCurve(QEasingCurve::OutCubic);
    connect(&animation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        shown = value.toDouble();
        update();
    });
}

void AnimatedProgressBar::setValue(int value)
{
    if (value < 0) {
        animation.stop();
        current = -1;
        shown = 0;
        update();
        return;
    }
    current = qBound(0, value, 100);
    animation.stop();
    animation.setStartValue(shown);
    animation.setEndValue(qreal(current));
    animation.start();
    update();
}

void AnimatedProgressBar::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    timer.start();
}

void AnimatedProgressBar::hideEvent(QHideEvent *event)
{
    timer.stop();
    QWidget::hideEvent(event);
}

void AnimatedProgressBar::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QPalette pal = palette();
    const QColor window = pal.color(QPalette::Window);
    const QColor text = pal.color(QPalette::WindowText);
    const QColor accent = pal.color(QPalette::Highlight);
    const bool dark = window.lightnessF() < 0.5;
    const qreal barHeight = 10;
    const QRectF track(0, (height() - barHeight) / 2.0, width(), barHeight);
    painter.setPen(Qt::NoPen);
    painter.setBrush(mixColors(window, text, dark ? 0.14 : 0.10));
    painter.drawRoundedRect(track, barHeight / 2.0, barHeight / 2.0);

    painter.save();
    QPainterPath clip;
    clip.addRoundedRect(track, barHeight / 2.0, barHeight / 2.0);
    painter.setClipPath(clip);

    if (current < 0) {
        const qreal segment = qMax<qreal>(58, width() * 0.32);
        const qreal x = -segment + phase * (width() + segment);
        QLinearGradient sweep(x, 0, x + segment, 0);
        sweep.setColorAt(0.0, QColor(accent.red(), accent.green(), accent.blue(), 0));
        sweep.setColorAt(0.5, QColor(accent.red(), accent.green(), accent.blue(), 225));
        sweep.setColorAt(1.0, QColor(accent.red(), accent.green(), accent.blue(), 0));
        painter.setBrush(sweep);
        painter.drawRoundedRect(QRectF(x, track.top(), segment, track.height()),
                                barHeight / 2.0, barHeight / 2.0);
    } else if (shown > 0.01) {
        const qreal fillWidth = width() * clamp01(shown / 100.0);
        QLinearGradient fill(0, 0, qMax<qreal>(1, fillWidth), 0);
        fill.setColorAt(0.0, accent);
        fill.setColorAt(1.0, mixColors(accent, QColor(255, 255, 255), 0.28));
        painter.setBrush(fill);
        painter.drawRoundedRect(QRectF(track.left(), track.top(), fillWidth, track.height()),
                                barHeight / 2.0, barHeight / 2.0);
        const qreal stripe = 64;
        const qreal x = -stripe + phase * (fillWidth + stripe);
        QLinearGradient shimmer(x, 0, x + stripe, 0);
        shimmer.setColorAt(0.0, QColor(255, 255, 255, 0));
        shimmer.setColorAt(0.5, QColor(255, 255, 255, dark ? 58 : 95));
        shimmer.setColorAt(1.0, QColor(255, 255, 255, 0));
        painter.setBrush(shimmer);
        painter.drawRect(QRectF(x, track.top(), stripe, track.height()));
    }
    painter.restore();
}

AnimatedBadge::AnimatedBadge(QWidget *parent) : QWidget(parent)
{
    setFixedSize(88, 88);
    animation.setDuration(650);
    animation.setEasingCurve(QEasingCurve::Linear);
    connect(&animation, &QVariantAnimation::valueChanged, this, [this](const QVariant &value) {
        progress = value.toDouble();
        update();
    });
}

void AnimatedBadge::play(Kind value)
{
    kind = value;
    progress = 0;
    animation.stop();
    animation.setStartValue(0.0);
    animation.setEndValue(1.0);
    animation.start();
    update();
}

void AnimatedBadge::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const qreal t = clamp01(progress);
    const qreal scale = 0.72 + 0.28 * easeOutBack(t);
    const QPointF center(width() / 2.0, height() / 2.0);
    const qreal radius = 31 * scale;
    QColor color = QColor(46, 160, 82);
    if (kind == Error)
        color = QColor(207, 68, 68);
    else if (kind == Warning)
        color = QColor(222, 150, 36);

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(color.red(), color.green(), color.blue(), int(34 * t)));
    painter.drawEllipse(center, radius + 6, radius + 6);
    painter.setBrush(color);
    painter.drawEllipse(center, radius, radius);

    const qreal icon = clamp01((t - 0.22) / 0.78);
    QPen pen(readableOn(color), 5.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    const QPointF offset(width() / 2.0, height() / 2.0);
    const auto point = [&](qreal x, qreal y) { return QPointF(offset.x() + x * scale, offset.y() + y * scale); };

    if (kind == Success) {
        const QPointF a = point(-13, 1), b = point(-4, 10), c = point(14, -9);
        if (icon <= 0.38) {
            const qreal f = icon / 0.38;
            painter.drawLine(a, a + (b - a) * f);
        } else {
            painter.drawLine(a, b);
            const qreal f = (icon - 0.38) / 0.62;
            painter.drawLine(b, b + (c - b) * f);
        }
    } else if (kind == Error) {
        if (icon <= 0.5) {
            const qreal f = icon / 0.5;
            painter.drawLine(point(-11, -11), point(-11 + 22 * f, -11 + 22 * f));
        } else {
            painter.drawLine(point(-11, -11), point(11, 11));
            const qreal f = (icon - 0.5) / 0.5;
            painter.drawLine(point(11, -11), point(11 - 22 * f, -11 + 22 * f));
        }
    } else {
        if (icon <= 0.55) {
            const qreal f = icon / 0.55;
            painter.drawLine(point(0, -13), point(0, -13 + 19 * f));
        } else {
            painter.drawLine(point(0, -13), point(0, 6));
            painter.setBrush(readableOn(color));
            painter.setPen(Qt::NoPen);
            const qreal dotScale = clamp01((icon - 0.55) / 0.25);
            painter.drawEllipse(point(0, 12), 3.2 * dotScale, 3.2 * dotScale);
        }
    }
}

Card::Card(QWidget *parent) : QWidget(parent)
{
    setAttribute(Qt::WA_StyledBackground, false);
}

void Card::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const QPalette pal = palette();
    const QColor window = pal.color(QPalette::Window);
    const QColor text = pal.color(QPalette::WindowText);
    const bool dark = window.lightnessF() < 0.5;
    const QRectF rect = QRectF(this->rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    painter.setPen(QPen(mixColors(window, text, dark ? 0.17 : 0.15), 1));
    painter.setBrush(mixColors(window, text, dark ? 0.055 : 0.025));
    painter.drawRoundedRect(rect, 12, 12);
}
