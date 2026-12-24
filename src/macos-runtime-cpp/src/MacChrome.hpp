#pragma once

#include <QAbstractButton>
#include <QApplication>
#include <QColor>
#include <QEasingCurve>
#include <QEnterEvent>
#include <QFont>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPushButton>
#include <QTimer>
#include <QVariantAnimation>
#include <QWidget>
#include <cmath>

class TrafficLightButton : public QPushButton {
    Q_OBJECT
public:
    TrafficLightButton(const QString& baseCol, const QString& borderCol,
                       const QString& glyph, const QString& glyphCol,
                       QWidget* parent = nullptr)
        : QPushButton(parent),
          baseColor_(baseCol),
          borderColor_(borderCol),
          inactiveColor_("#DCDCDD"),
          inactiveBorder_("#C6C6C8"),
          glyph_(glyph),
          glyphColor_(glyphCol) {
        setFixedSize(16, 16);
        setFocusPolicy(Qt::NoFocus);
        setCursor(Qt::PointingHandCursor);
        hoverAnim_ = new QVariantAnimation(this);
        hoverAnim_->setDuration(110);
        hoverAnim_->setEasingCurve(QEasingCurve::OutCubic);
        connect(hoverAnim_, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            hoverT_ = v.toDouble();
            update();
        });
    }

    void setInactiveColors(const QColor& fill, const QColor& bdr) {
        inactiveColor_ = fill;
        inactiveBorder_ = bdr;
        update();
    }
    void setGlyphOpacity(double op) { glyphOpacity_ = op; update(); }
    double glyphOpacity() const { return glyphOpacity_; }
    void setActiveMix(double m) { activeMix_ = m; update(); }
    double activeMix() const { return activeMix_; }

protected:
    void enterEvent(QEnterEvent* e) override {
        selfHovered_ = true;
        hoverAnim_->stop();
        hoverAnim_->setStartValue(hoverT_);
        hoverAnim_->setEndValue(1.0);
        hoverAnim_->start();
        QPushButton::enterEvent(e);
    }

    void leaveEvent(QEvent* e) override {
        selfHovered_ = false;
        hoverAnim_->stop();
        hoverAnim_->setStartValue(hoverT_);
        hoverAnim_->setEndValue(0.0);
        hoverAnim_->start();
        QPushButton::leaveEvent(e);
    }

    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        auto lerpC = [](const QColor& a, const QColor& b, double t) {
            return QColor(
                int(a.red() + (b.red() - a.red()) * t),
                int(a.green() + (b.green() - a.green()) * t),
                int(a.blue() + (b.blue() - a.blue()) * t),
                int(a.alpha() + (b.alpha() - a.alpha()) * t)
            );
        };
        QColor fill = lerpC(inactiveColor_, baseColor_, activeMix_);
        QColor bdr = lerpC(inactiveBorder_, borderColor_, activeMix_);
        if (isDown()) fill = fill.darker(115);
        else if (selfHovered_) fill = fill.lighter(108);

        double cx = width() / 2.0, cy = height() / 2.0;
        double rad = 5.5 + hoverT_ * 1.15;
        p.setPen(QPen(bdr, 0.85));
        p.setBrush(fill);
        p.drawEllipse(QPointF(cx, cy), rad, rad);

        if (hoverT_ > 0.05) {
            QColor rim(255, 255, 255, int(115 * hoverT_));
            p.setPen(QPen(rim, 0.8));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(cx, cy), rad - 0.7, rad - 0.7);
        }

        if (glyphOpacity_ > 0.02) {
            QColor gc = glyphColor_;
            gc.setAlphaF(glyphOpacity_ * (0.78 + 0.22 * hoverT_));
            p.setPen(QPen(gc, 1.35 + 0.15 * hoverT_, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            double d = 2.6 + hoverT_ * 0.45;
            if (glyph_ == "x") {
                p.drawLine(QPointF(cx - d, cy - d), QPointF(cx + d, cy + d));
                p.drawLine(QPointF(cx + d, cy - d), QPointF(cx - d, cy + d));
            } else if (glyph_ == "-") {
                p.drawLine(QPointF(cx - d - 0.4, cy), QPointF(cx + d + 0.4, cy));
            } else {
                QPolygonF t1{QPointF(cx - d, cy - d + 0.3), QPointF(cx + 0.2, cy - d + 0.3), QPointF(cx - d, cy + 0.5)};
                QPolygonF t2{QPointF(cx + d, cy + d - 0.3), QPointF(cx - 0.2, cy + d - 0.3), QPointF(cx + d, cy - 0.5)};
                p.setBrush(gc);
                p.setPen(Qt::NoPen);
                p.drawPolygon(t1);
                p.drawPolygon(t2);
            }
        }
    }

private:
    QColor baseColor_, borderColor_, inactiveColor_, inactiveBorder_, glyphColor_;
    QString glyph_;
    double glyphOpacity_ = 0.0, activeMix_ = 1.0, hoverT_ = 0.0;
    bool selfHovered_ = false;
    QVariantAnimation* hoverAnim_ = nullptr;
};

class TrafficLightGroup : public QWidget {
    Q_OBJECT
public:
    explicit TrafficLightGroup(QWidget* targetWindow, QWidget* parent = nullptr)
        : QWidget(parent), targetWindow_(targetWindow) {
        setMouseTracking(true);
        auto* lay = new QHBoxLayout(this);
        lay->setContentsMargins(0, 0, 0, 0);
        lay->setSpacing(4);
        btnClose_ = new TrafficLightButton("#FF5F57", "#E0443E", "x", "#4D0000", this);
        btnMin_ = new TrafficLightButton("#FEBC2E", "#D89E24", "-", "#90591D", this);
        btnMax_ = new TrafficLightButton("#28C840", "#1AAB29", "expand", "#006500", this);
        lay->addWidget(btnClose_);
        lay->addWidget(btnMin_);
        lay->addWidget(btnMax_);

        connect(btnClose_, &QPushButton::clicked, targetWindow, &QWidget::close);
        connect(btnMin_, &QPushButton::clicked, targetWindow, &QWidget::showMinimized);
        connect(btnMax_, &QPushButton::clicked, targetWindow, [targetWindow]() {
            if (targetWindow->isMaximized()) targetWindow->showNormal();
            else targetWindow->showMaximized();
        });

        glyphAnim_ = new QVariantAnimation(this);
        glyphAnim_->setDuration(160);
        glyphAnim_->setEasingCurve(QEasingCurve::OutCubic);
        connect(glyphAnim_, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            double op = v.toDouble();
            btnClose_->setGlyphOpacity(op);
            btnMin_->setGlyphOpacity(op);
            btnMax_->setGlyphOpacity(op);
        });
    }

    void setDarkMode(bool dark) {
        QColor fill(dark ? "#4A4C52" : "#DCDCDD");
        QColor bdr(dark ? "#3A3C42" : "#C6C6C8");
        btnClose_->setInactiveColors(fill, bdr);
        btnMin_->setInactiveColors(fill, bdr);
        btnMax_->setInactiveColors(fill, bdr);
    }

    void setWindowActive(bool active) {
        double mix = active ? 1.0 : 0.0;
        btnClose_->setActiveMix(mix);
        btnMin_->setActiveMix(mix);
        btnMax_->setActiveMix(mix);
    }

protected:
    void enterEvent(QEnterEvent* e) override {
        glyphAnim_->stop();
        glyphAnim_->setStartValue(btnClose_->glyphOpacity());
        glyphAnim_->setEndValue(1.0);
        glyphAnim_->start();
        QWidget::enterEvent(e);
    }
    void leaveEvent(QEvent* e) override {
        glyphAnim_->stop();
        glyphAnim_->setStartValue(btnClose_->glyphOpacity());
        glyphAnim_->setEndValue(0.0);
        glyphAnim_->start();
        QWidget::leaveEvent(e);
    }

private:
    QWidget* targetWindow_;
    TrafficLightButton *btnClose_, *btnMin_, *btnMax_;
    QVariantAnimation* glyphAnim_;
};

class MacSwitch : public QAbstractButton {
    Q_OBJECT
public:
    explicit MacSwitch(const QString& text = "", bool checked = false, bool dark = false, QWidget* parent = nullptr)
        : QAbstractButton(parent), dark_(dark), knobT_(checked ? 1.0 : 0.0) {
        setText(text);
        setCheckable(true);
        setChecked(checked);
        setFocusPolicy(Qt::StrongFocus);
        setCursor(Qt::PointingHandCursor);
        setFixedHeight(24);
        anim_ = new QVariantAnimation(this);
        anim_->setDuration(140);
        anim_->setEasingCurve(QEasingCurve::OutCubic);
        connect(anim_, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            knobT_ = v.toDouble();
            update();
        });
        connect(this, &QAbstractButton::toggled, this, [this](bool st) {
            anim_->stop();
            anim_->setStartValue(knobT_);
            anim_->setEndValue(st ? 1.0 : 0.0);
            anim_->start();
        });
    }
    void setDarkMode(bool dark) { dark_ = dark; update(); }

protected:
    QSize sizeHint() const override { return QSize(text().isEmpty() ? 40 : 180, 24); }
    void enterEvent(QEnterEvent* e) override { hovered_ = true; update(); QAbstractButton::enterEvent(e); }
    void leaveEvent(QEvent* e) override { hovered_ = false; update(); QAbstractButton::leaveEvent(e); }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        double tw = 36.0, th = 20.0, ty = (height() - th) / 2.0;
        QColor offFill = dark_ ? QColor(255, 255, 255, 48) : QColor(0, 0, 0, 42);
        QColor onFill(dark_ ? "#0a84ff" : "#007aff");
        QColor fill(
            int(offFill.red() + (onFill.red() - offFill.red()) * knobT_),
            int(offFill.green() + (onFill.green() - offFill.green()) * knobT_),
            int(offFill.blue() + (onFill.blue() - offFill.blue()) * knobT_),
            int(offFill.alpha() + (onFill.alpha() - offFill.alpha()) * knobT_)
        );
        if (hovered_) {
            if (knobT_ < 0.5) fill = dark_ ? QColor(255, 255, 255, 68) : QColor(0, 0, 0, 58);
            else fill = fill.lighter(110);
        }
        p.setPen(hasFocus() ? QPen(onFill, 1.5) : Qt::NoPen);
        p.setBrush(fill);
        p.drawRoundedRect(QRectF(0.5, ty, tw, th), th / 2.0, th / 2.0);
        double kd = 16.0, kx = 2.5 + knobT_ * (tw - kd - 4.0), ky = ty + (th - kd) / 2.0;
        p.setBrush(QColor("#ffffff"));
        p.setPen(QPen(QColor(0, 0, 0, 28), 0.6));
        p.drawEllipse(QRectF(kx, ky, kd, kd));
        if (!text().isEmpty()) {
            p.setPen(dark_ ? QColor("#e5e9f0") : QColor("#1d1d1f"));
            p.drawText(QRectF(tw + 10.0, 0.0, std::max(0.0, width() - tw - 10.0), double(height())),
                       Qt::AlignVCenter | Qt::AlignLeft, text());
        }
    }

private:
    bool dark_ = false, hovered_ = false;
    double knobT_ = 0.0;
    QVariantAnimation* anim_;
};

class MacSpinner : public QWidget {
    Q_OBJECT
public:
    explicit MacSpinner(int size = 24, bool dark = false, QWidget* parent = nullptr)
        : QWidget(parent), dark_(dark) {
        setFixedSize(size, size);
        timer_ = new QTimer(this);
        connect(timer_, &QTimer::timeout, this, [this]() { step_ = (step_ + 1) % 12; update(); });
    }
    void setDarkMode(bool dark) { dark_ = dark; update(); }
    void setAppNap(bool nap) {
        appNap_ = nap;
        if (appNap_) timer_->stop();
        else if (isVisible() && !timer_->isActive()) timer_->start(80);
    }
    bool isTimerActive() const { return timer_->isActive(); }

protected:
    void showEvent(QShowEvent* e) override {
        if (!appNap_ && !timer_->isActive()) timer_->start(80);
        QWidget::showEvent(e);
    }
    void hideEvent(QHideEvent* e) override { timer_->stop(); QWidget::hideEvent(e); }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        double cx = width() / 2.0, cy = height() / 2.0;
        double rIn = width() * 0.22, rOut = width() * 0.44;
        QColor base = dark_ ? QColor(245, 245, 247) : QColor(29, 29, 31);
        for (int i = 0; i < 12; ++i) {
            int phase = (i - step_ + 12) % 12;
            base.setAlpha(int(45 + ((11 - phase) / 11.0) * 195));
            double ang = (i * 30.0) * M_PI / 180.0;
            p.setPen(QPen(base, std::max(1.6, width() * 0.085), Qt::SolidLine, Qt::RoundCap));
            p.drawLine(QPointF(cx + std::cos(ang) * rIn, cy + std::sin(ang) * rIn),
                       QPointF(cx + std::cos(ang) * rOut, cy + std::sin(ang) * rOut));
        }
    }

private:
    bool dark_ = false, appNap_ = false;
    int step_ = 0;
    QTimer* timer_;
};
