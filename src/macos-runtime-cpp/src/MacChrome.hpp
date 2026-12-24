#pragma once

#include <QAbstractButton>
#include <QAbstractScrollArea>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QDoubleSpinBox>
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
#include <QScrollBar>
#include <QSpinBox>
#include <QStyle>
#include <QStyleOptionSpinBox>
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

class MacSegmentedControl : public QWidget {
    Q_OBJECT
public:
    explicit MacSegmentedControl(const QStringList& labels, bool dark = false, QWidget* parent = nullptr)
        : QWidget(parent), labels_(labels.isEmpty() ? QStringList{"One", "Two"} : labels), dark_(dark) {
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
        setCursor(Qt::PointingHandCursor);
        setFixedSize(std::max(180, int(labels_.size()) * 86), 30);
        slideAnim_ = new QVariantAnimation(this);
        slideAnim_->setDuration(170);
        slideAnim_->setEasingCurve(QEasingCurve::OutCubic);
        connect(slideAnim_, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            pillPos_ = v.toDouble();
            update();
        });
    }
    void setDarkMode(bool dark) { dark_ = dark; update(); }
    int activeIndex() const { return activeIndex_; }

signals:
    void segmentChanged(int index, const QString& label);

protected:
    int indexAt(double x) const {
        double segW = (width() - 6.0) / std::max(1, int(labels_.size()));
        int idx = int((x - 3.0) / segW);
        return std::max(0, std::min(int(labels_.size()) - 1, idx));
    }
    void mouseMoveEvent(QMouseEvent* e) override {
        int idx = indexAt(e->position().x());
        if (idx != hoverIndex_) { hoverIndex_ = idx; update(); }
        QWidget::mouseMoveEvent(e);
    }
    void leaveEvent(QEvent* e) override { hoverIndex_ = -1; update(); QWidget::leaveEvent(e); }
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) { pressedIndex_ = indexAt(e->position().x()); update(); return; }
        QWidget::mousePressEvent(e);
    }
    void mouseReleaseEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            int pIdx = pressedIndex_;
            pressedIndex_ = -1;
            int idx = indexAt(e->position().x());
            if (pIdx >= 0 && idx == pIdx && idx != activeIndex_) {
                activeIndex_ = idx;
                slideAnim_->stop();
                slideAnim_->setStartValue(pillPos_);
                slideAnim_->setEndValue(double(idx));
                slideAnim_->start();
                emit segmentChanged(idx, labels_[idx]);
            } else {
                update();
            }
            return;
        }
        QWidget::mouseReleaseEvent(e);
    }
    void keyPressEvent(QKeyEvent* e) override {
        if (e->key() == Qt::Key_Left || e->key() == Qt::Key_Right) {
            int step = (e->key() == Qt::Key_Left) ? -1 : 1;
            int idx = std::max(0, std::min(int(labels_.size()) - 1, activeIndex_ + step));
            if (idx != activeIndex_) {
                activeIndex_ = idx;
                slideAnim_->stop();
                slideAnim_->setStartValue(pillPos_);
                slideAnim_->setEndValue(double(idx));
                slideAnim_->start();
                emit segmentChanged(idx, labels_[idx]);
            }
            return;
        }
        QWidget::keyPressEvent(e);
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        double w = width(), h = height();
        QRectF outer(0.5, 0.5, w - 1.0, h - 1.0);
        p.setBrush(dark_ ? QColor(255, 255, 255, 18) : QColor(0, 0, 0, 14));
        p.setPen(QPen(dark_ ? QColor(255, 255, 255, 32) : QColor(0, 0, 0, 20), 1.0));
        p.drawRoundedRect(outer, h / 2.0, h / 2.0);
        if (hasFocus()) {
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(dark_ ? QColor(10, 132, 255, 120) : QColor(0, 122, 255, 110), 2.0));
            p.drawRoundedRect(outer.adjusted(1.0, 1.0, -1.0, -1.0), (h - 2.0) / 2.0, (h - 2.0) / 2.0);
        }
        int n = std::max(1, int(labels_.size()));
        double pad = 3.0, segW = (w - pad * 2.0) / n;
        QRectF pillRect(pad + pillPos_ * segW, pad, segW, h - pad * 2.0);
        p.setBrush(dark_ ? QColor(255, 255, 255, 48) : QColor("#ffffff"));
        p.setPen(QPen(dark_ ? QColor(255, 255, 255, 36) : QColor(0, 0, 0, 24), 0.8));
        p.drawRoundedRect(pillRect, (h - pad * 2.0) / 2.0, (h - pad * 2.0) / 2.0);

        QColor txtAct(dark_ ? "#ffffff" : "#1d1d1f");
        QColor txtInact(dark_ ? "#a8b2c4" : "#6e6e73");
        for (int i = 0; i < labels_.size(); ++i) {
            QRectF r(pad + i * segW, pad, segW, h - pad * 2.0);
            bool isAct = (i == activeIndex_);
            if (i == pressedIndex_ && !isAct) {
                p.save();
                p.setBrush(dark_ ? QColor(255, 255, 255, 24) : QColor(0, 0, 0, 18));
                p.setPen(Qt::NoPen);
                p.drawRoundedRect(r, (h - pad * 2.0) / 2.0, (h - pad * 2.0) / 2.0);
                p.restore();
            }
            QFont f = p.font();
            f.setPointSize(10);
            f.setWeight(isAct ? QFont::DemiBold : QFont::Medium);
            p.setFont(f);
            p.setPen((isAct || i == hoverIndex_) ? txtAct : txtInact);
            p.drawText(r, Qt::AlignCenter, labels_[i]);
        }
    }

private:
    QStringList labels_;
    bool dark_ = false;
    int activeIndex_ = 0, hoverIndex_ = -1, pressedIndex_ = -1;
    double pillPos_ = 0.0;
    QVariantAnimation* slideAnim_;
};

class MacPopUpButton : public QComboBox {
    Q_OBJECT
public:
    explicit MacPopUpButton(bool dark = false, QWidget* parent = nullptr)
        : QComboBox(parent), dark_(dark) {
        setObjectName("macPopupButton");
        setMinimumHeight(26);
        setCursor(Qt::PointingHandCursor);
    }
    void setDarkMode(bool dark) { dark_ = dark; update(); }

protected:
    void paintEvent(QPaintEvent* e) override {
        QComboBox::paintEvent(e);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        QRectF badge(width() - 21.0, (height() - 18.0) / 2.0, 16.0, 18.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(dark_ ? "#0a84ff" : "#007aff"));
        p.drawRoundedRect(badge, 4.0, 4.0);
        double cx = badge.center().x(), cy = badge.center().y();
        p.setPen(QPen(QColor("#ffffff"), 1.35, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPolyline(QPolygonF{QPointF(cx - 3.0, cy - 1.8), QPointF(cx, cy - 4.3), QPointF(cx + 3.0, cy - 1.8)});
        p.drawPolyline(QPolygonF{QPointF(cx - 3.0, cy + 1.8), QPointF(cx, cy + 4.3), QPointF(cx + 3.0, cy + 1.8)});
    }

private:
    bool dark_ = false;
};

inline void paintStepperCapsule(QPainter& p, const QRectF& frame, const QRect& upper, const QRect& lower,
                                const QColor& fill, const QColor& div, const QColor& glyph,
                                QAbstractSpinBox::StepEnabled steps) {
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(Qt::NoPen);
    p.setBrush(fill);
    p.drawRoundedRect(frame, 5.0, 5.0);
    double seam = (upper.bottom() + lower.top()) / 2.0;
    p.setPen(QPen(div, 1.0));
    p.drawLine(QPointF(frame.left() + 2.0, seam), QPointF(frame.right() - 2.0, seam));
    QColor upCol = glyph, dnCol = glyph;
    if (!(steps & QAbstractSpinBox::StepUpEnabled)) upCol.setAlpha(85);
    if (!(steps & QAbstractSpinBox::StepDownEnabled)) dnCol.setAlpha(85);
    auto chev = [&](double cx, double cy, bool up, const QColor& c) {
        double s = up ? -2.2 : 2.2;
        p.setPen(QPen(c, 1.45, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPolyline(QPolygonF{QPointF(cx - 3.4, cy - s), QPointF(cx, cy + s), QPointF(cx + 3.4, cy - s)});
    };
    chev(QRectF(upper).center().x() - 0.5, QRectF(upper).center().y() + 0.5, true, upCol);
    chev(QRectF(lower).center().x() - 0.5, QRectF(lower).center().y() - 0.5, false, dnCol);
}

class MacStepper : public QSpinBox {
    Q_OBJECT
public:
    explicit MacStepper(bool dark = false, QWidget* parent = nullptr) : QSpinBox(parent) { setDarkMode(dark); }
    void setDarkMode(bool dark) {
        fill_ = QColor(dark ? "#3a3a3e" : "#ededf0");
        div_ = QColor(dark ? "#545458" : "#d0d0d5");
        glyph_ = QColor(dark ? "#f5f5f7" : "#28282b");
        setStyleSheet("QSpinBox { padding: 3px 6px 3px 8px; } QSpinBox::up-button, QSpinBox::down-button { width: 22px; border: none; background: transparent; } QSpinBox::up-arrow, QSpinBox::down-arrow { image: none; width: 0px; height: 0px; }");
        update();
    }
protected:
    void paintEvent(QPaintEvent* e) override {
        QSpinBox::paintEvent(e);
        QStyleOptionSpinBox opt; initStyleOption(&opt);
        QRect up = style()->subControlRect(QStyle::CC_SpinBox, &opt, QStyle::SC_SpinBoxUp, this);
        QRect dn = style()->subControlRect(QStyle::CC_SpinBox, &opt, QStyle::SC_SpinBoxDown, this);
        QRectF fr = QRectF(up.united(dn)).adjusted(1.0, 2.0, -2.0, -2.0);
        if (fr.width() <= 4 || fr.height() <= 4) return;
        QPainter p(this);
        paintStepperCapsule(p, fr, up, dn, fill_, div_, glyph_, stepEnabled());
    }
private:
    QColor fill_, div_, glyph_;
};

class MacDoubleStepper : public QDoubleSpinBox {
    Q_OBJECT
public:
    explicit MacDoubleStepper(bool dark = false, QWidget* parent = nullptr) : QDoubleSpinBox(parent) { setDarkMode(dark); }
    void setDarkMode(bool dark) {
        fill_ = QColor(dark ? "#3a3a3e" : "#ededf0");
        div_ = QColor(dark ? "#545458" : "#d0d0d5");
        glyph_ = QColor(dark ? "#f5f5f7" : "#28282b");
        setStyleSheet("QDoubleSpinBox { padding: 3px 6px 3px 8px; } QDoubleSpinBox::up-button, QDoubleSpinBox::down-button { width: 22px; border: none; background: transparent; } QDoubleSpinBox::up-arrow, QDoubleSpinBox::down-arrow { image: none; width: 0px; height: 0px; }");
        update();
    }
protected:
    void paintEvent(QPaintEvent* e) override {
        QDoubleSpinBox::paintEvent(e);
        QStyleOptionSpinBox opt; initStyleOption(&opt);
        QRect up = style()->subControlRect(QStyle::CC_SpinBox, &opt, QStyle::SC_SpinBoxUp, this);
        QRect dn = style()->subControlRect(QStyle::CC_SpinBox, &opt, QStyle::SC_SpinBoxDown, this);
        QRectF fr = QRectF(up.united(dn)).adjusted(1.0, 2.0, -2.0, -2.0);
        if (fr.width() <= 4 || fr.height() <= 4) return;
        QPainter p(this);
        paintStepperCapsule(p, fr, up, dn, fill_, div_, glyph_, stepEnabled());
    }
private:
    QColor fill_, div_, glyph_;
};

class OverlayScrollWatcher : public QObject {
    Q_OBJECT
public:
    explicit OverlayScrollWatcher(QAbstractScrollArea* area) : QObject(area), area_(area) {
        timer_ = new QTimer(this);
        timer_->setSingleShot(true);
        connect(timer_, &QTimer::timeout, this, &OverlayScrollWatcher::hideBars);
        area_->installEventFilter(this);
        area_->viewport()->installEventFilter(this);
        area_->verticalScrollBar()->installEventFilter(this);
        area_->horizontalScrollBar()->installEventFilter(this);
        connect(area_->verticalScrollBar(), &QScrollBar::valueChanged, this, &OverlayScrollWatcher::reveal);
        connect(area_->horizontalScrollBar(), &QScrollBar::valueChanged, this, &OverlayScrollWatcher::reveal);
        hideBars();
    }
    bool eventFilter(QObject* obj, QEvent* ev) override {
        auto t = ev->type();
        if (t == QEvent::Wheel || t == QEvent::MouseMove || t == QEvent::Enter) reveal();
        else if (t == QEvent::Leave && (obj == area_ || obj == area_->viewport())) timer_->start(650);
        return QObject::eventFilter(obj, ev);
    }
private slots:
    void hideBars() {
        if (area_->verticalScrollBar()->underMouse() || area_->horizontalScrollBar()->underMouse()) {
            timer_->start(800);
            return;
        }
        area_->verticalScrollBar()->setVisible(false);
        area_->horizontalScrollBar()->setVisible(false);
    }
    void reveal() {
        auto* vsb = area_->verticalScrollBar();
        auto* hsb = area_->horizontalScrollBar();
        vsb->setVisible(vsb->maximum() > vsb->minimum());
        hsb->setVisible(hsb->maximum() > hsb->minimum());
        timer_->start(1000);
    }
private:
    QAbstractScrollArea* area_;
    QTimer* timer_;
};
