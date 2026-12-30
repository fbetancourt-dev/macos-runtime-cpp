#pragma once

#include <QAbstractButton>
#include <QAbstractScrollArea>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QCalendarWidget>
#include <QColor>
#include <QComboBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QEasingCurve>
#include <QEnterEvent>
#include <QFont>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QImage>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QLinearGradient>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>
#include <QPixmap>
#include <QProxyStyle>
#include <QPushButton>
#include <QScrollBar>
#include <QSlider>
#include <QSpinBox>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleOptionComplex>
#include <QStyleOptionSlider>
#include <QStyleOptionSpinBox>
#include <QTextCharFormat>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariantAnimation>
#include <QVector>
#include <QPair>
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

    void setHoveredState(bool hovered) {
        if (selfHovered_ == hovered) return;
        selfHovered_ = hovered;
        hoverAnim_->stop();
        hoverAnim_->setStartValue(hoverT_);
        hoverAnim_->setEndValue(hovered ? 1.0 : 0.0);
        hoverAnim_->start();
    }

protected:
    void enterEvent(QEnterEvent* e) override {
        setHoveredState(true);
        QPushButton::enterEvent(e);
    }

    void leaveEvent(QEvent* e) override {
        setHoveredState(false);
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
        double mix = std::max(activeMix_, glyphOpacity_);
        QColor fill = lerpC(inactiveColor_, baseColor_, mix);
        QColor bdr = lerpC(inactiveBorder_, borderColor_, mix);
        if (isDown()) fill = fill.darker(115);
        else if (hoverT_ > 0.01) fill = lerpC(fill, fill.lighter(112), hoverT_);

        // Keep radius constant on hover so leaving to the gray titlebar margin never causes circle jitter
        double cx = width() / 2.0, cy = height() / 2.0;
        double rad = isDown() ? 5.6 : 6.0;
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
        setAttribute(Qt::WA_Hover, true);
        auto* lay = new QHBoxLayout(this);
        lay->setContentsMargins(0, 0, 0, 0);
        lay->setSpacing(4);
        btnClose_ = new TrafficLightButton("#FF5F57", "#E0443E", "x", "#4D0000", this);
        btnMin_ = new TrafficLightButton("#FEBC2E", "#D89E24", "-", "#90591D", this);
        btnMax_ = new TrafficLightButton("#28C840", "#1AAB29", "expand", "#006500", this);
        lay->addWidget(btnClose_);
        lay->addWidget(btnMin_);
        lay->addWidget(btnMax_);
        btnClose_->installEventFilter(this);
        btnMin_->installEventFilter(this);
        btnMax_->installEventFilter(this);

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
        if (!active) {
            setGroupHovered(false);
        }
    }

protected:
    void setGroupHovered(bool inside) {
        if (inside == groupHovered_) return;
        groupHovered_ = inside;
        glyphAnim_->stop();
        glyphAnim_->setStartValue(btnClose_->glyphOpacity());
        glyphAnim_->setEndValue(inside ? 1.0 : 0.0);
        glyphAnim_->start();
    }

    bool eventFilter(QObject* obj, QEvent* e) override {
        if (obj == btnClose_ || obj == btnMin_ || obj == btnMax_) {
            if (e->type() == QEvent::Enter || e->type() == QEvent::HoverEnter) {
                setGroupHovered(true);
            } else if (e->type() == QEvent::Leave || e->type() == QEvent::HoverLeave) {
                QPoint gp = QCursor::pos();
                setGroupHovered(rect().contains(mapFromGlobal(gp)));
            }
        }
        return QWidget::eventFilter(obj, e);
    }

    void enterEvent(QEnterEvent* e) override {
        setGroupHovered(true);
        QWidget::enterEvent(e);
    }
    void leaveEvent(QEvent* e) override {
        setGroupHovered(false);
        QWidget::leaveEvent(e);
    }

private:
    QWidget* targetWindow_;
    TrafficLightButton *btnClose_, *btnMin_, *btnMax_;
    QVariantAnimation* glyphAnim_;
    bool groupHovered_ = false;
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
    void setWindowActive(bool active) {
        if (windowActive_ == active) return;
        windowActive_ = active;
        update();
    }

protected:
    QSize sizeHint() const override { return QSize(text().isEmpty() ? 40 : 180, 24); }
    void enterEvent(QEnterEvent* e) override { hovered_ = true; update(); QAbstractButton::enterEvent(e); }
    void leaveEvent(QEvent* e) override { hovered_ = false; update(); QAbstractButton::leaveEvent(e); }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        double tw = 36.0, th = 20.0, ty = (height() - th) / 2.0;
        QColor offFill = dark_ ? QColor(255, 255, 255, 48) : QColor(0, 0, 0, 42);
        QColor onFill = windowActive_
            ? QColor(dark_ ? "#0a84ff" : "#007aff")
            : QColor(dark_ ? "#636366" : "#aeaeb2");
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
    bool dark_ = false, hovered_ = false, windowActive_ = true;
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
    void setSelectedIndex(int idx, bool animate = false) {
        int clamped = std::max(0, std::min(int(labels_.size()) - 1, idx));
        if (clamped == activeIndex_) return;
        activeIndex_ = clamped;
        if (animate) {
            slideAnim_->stop();
            slideAnim_->setStartValue(pillPos_);
            slideAnim_->setEndValue(double(clamped));
            slideAnim_->start();
        } else {
            pillPos_ = double(clamped);
            update();
        }
    }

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
            bool inside = rect().contains(e->position().toPoint());
            int idx = inside ? indexAt(e->position().x()) : -1;
            if (inside && pIdx >= 0 && idx == pIdx && idx != activeIndex_) {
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
    explicit MacPopUpButton(bool dark = false, bool singleChevron = false, QWidget* parent = nullptr)
        : QComboBox(parent), dark_(dark), singleChevron_(singleChevron) {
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
        if (singleChevron_) {
            p.drawPolyline(QPolygonF{QPointF(cx - 3.5, cy - 1.5), QPointF(cx, cy + 2.2), QPointF(cx + 3.5, cy - 1.5)});
        } else {
            p.drawPolyline(QPolygonF{QPointF(cx - 3.0, cy - 1.8), QPointF(cx, cy - 4.3), QPointF(cx + 3.0, cy - 1.8)});
            p.drawPolyline(QPolygonF{QPointF(cx - 3.0, cy + 1.8), QPointF(cx, cy + 4.3), QPointF(cx + 3.0, cy + 1.8)});
        }
    }

private:
    bool dark_ = false, singleChevron_ = false;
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
    explicit MacStepper(bool dark = false, QWidget* parent = nullptr) : QSpinBox(parent) { setMinimumHeight(28); setDarkMode(dark); }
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
    explicit MacDoubleStepper(bool dark = false, QWidget* parent = nullptr) : QDoubleSpinBox(parent) { setMinimumHeight(28); setDarkMode(dark); }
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

class MacOverlayScrollStyle : public QProxyStyle {
    Q_OBJECT
public:
    explicit MacOverlayScrollStyle(QObject* parent = nullptr)
        : QProxyStyle(QStyleFactory::create("Fusion")) {
        setParent(parent);
    }

    int styleHint(StyleHint hint, const QStyleOption* option = nullptr,
                  const QWidget* widget = nullptr, QStyleHintReturn* returnData = nullptr) const override {
        if (hint == SH_ScrollBar_Transient) return 1;
        return QProxyStyle::styleHint(hint, option, widget, returnData);
    }

    int pixelMetric(PixelMetric metric, const QStyleOption* option = nullptr,
                    const QWidget* widget = nullptr) const override {
        if (metric == PM_ScrollBarExtent) return 14;
        if (metric == PM_ScrollView_ScrollBarOverlap) return 14;
        if (metric == PM_ScrollBarSliderMin) return 26;
        return QProxyStyle::pixelMetric(metric, option, widget);
    }

    void drawComplexControl(ComplexControl control, const QStyleOptionComplex* option,
                            QPainter* painter, const QWidget* widget = nullptr) const override {
        if (control != CC_ScrollBar) {
            QProxyStyle::drawComplexControl(control, option, painter, widget);
            return;
        }
        const auto* sb = qstyleoption_cast<const QStyleOptionSlider*>(option);
        if (!sb) return;
        bool dark = false;
        if (widget && widget->window() && widget->window()->property("macDark").isValid()) {
            dark = widget->window()->property("macDark").toBool();
        } else if (widget) {
            dark = widget->palette().color(QPalette::Window).lightness() < 128;
        }
        bool horiz = (sb->orientation == Qt::Horizontal);
        bool hovered = (sb->state & State_MouseOver) || (sb->activeSubControls & SC_ScrollBarSlider);
        bool pressed = (sb->state & State_Sunken);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);

        if (hovered || pressed) {
            QRectF trackR = sb->rect;
            QColor trackCol = dark ? QColor(255, 255, 255, 16) : QColor(255, 255, 255, 140);
            QColor bdrCol = dark ? QColor(255, 255, 255, 22) : QColor(0, 0, 0, 18);
            painter->setBrush(trackCol);
            painter->setPen(QPen(bdrCol, 0.75));
            painter->drawRect(trackR);
        }

        QRect sliderRect = subControlRect(CC_ScrollBar, sb, SC_ScrollBarSlider, widget);
        if (sliderRect.isValid() && !sliderRect.isEmpty()) {
            double thickness = (hovered || pressed) ? 9.5 : 6.5;
            QRectF pill = sliderRect;
            if (horiz) {
                double cy = pill.bottom() - thickness / 2.0 - 2.0;
                pill = QRectF(pill.left() + 2.0, cy - thickness / 2.0,
                              std::max(24.0, pill.width() - 4.0), thickness);
            } else {
                double cx = pill.right() - thickness / 2.0 - 2.0;
                pill = QRectF(cx - thickness / 2.0, pill.top() + 2.0,
                              thickness, std::max(24.0, pill.height() - 4.0));
            }
            int baseAlpha = dark ? (pressed ? 175 : (hovered ? 140 : 68))
                                 : (pressed ? 160 : (hovered ? 128 : 58));
            double fade = 1.0;
            if (widget && widget->property("macScrollAlpha").isValid()) {
                fade = widget->property("macScrollAlpha").toDouble();
            }
            if (hovered || pressed) fade = 1.0;
            int alpha = int(std::round(baseAlpha * std::clamp(fade, 0.0, 1.0)));
            if (alpha > 1) {
                QColor knobCol = dark ? QColor(255, 255, 255, alpha) : QColor(0, 0, 0, alpha);
                painter->setPen(Qt::NoPen);
                painter->setBrush(knobCol);
                double rad = thickness / 2.0;
                painter->drawRoundedRect(pill, rad, rad);
            }
        }
        painter->restore();
    }
};

class OverlayScrollWatcher : public QObject {
    Q_OBJECT
public:
    explicit OverlayScrollWatcher(QAbstractScrollArea* area) : QObject(area), area_(area) {
        if (!area_) return;
        style_ = new MacOverlayScrollStyle(area_);
        area_->setStyle(style_);
        for (QScrollBar* sb : {area_->verticalScrollBar(), area_->horizontalScrollBar()}) {
            if (!sb) continue;
            sb->setStyle(style_);
            sb->setAttribute(Qt::WA_OpaquePaintEvent, false);
            sb->setProperty("macScrollAlpha", 0.0);
            sb->installEventFilter(this);
            connect(sb, &QScrollBar::valueChanged, this, &OverlayScrollWatcher::reveal);
        }
        area_->installEventFilter(this);
        if (area_->viewport()) area_->viewport()->installEventFilter(this);

        idleTimer_ = new QTimer(this);
        idleTimer_->setSingleShot(true);
        connect(idleTimer_, &QTimer::timeout, this, &OverlayScrollWatcher::fadeOut);

        fadeAnim_ = new QVariantAnimation(this);
        fadeAnim_->setDuration(240);
        fadeAnim_->setEasingCurve(QEasingCurve::OutCubic);
        connect(fadeAnim_, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            alpha_ = v.toDouble();
            if (!area_) return;
            for (QScrollBar* sb : {area_->verticalScrollBar(), area_->horizontalScrollBar()}) {
                if (sb) {
                    sb->setProperty("macScrollAlpha", alpha_);
                    sb->update();
                }
            }
        });
    }

    bool eventFilter(QObject* obj, QEvent* ev) override {
        auto t = ev->type();
        if (t == QEvent::Wheel || t == QEvent::Enter || t == QEvent::HoverEnter) {
            reveal();
        } else if (t == QEvent::Leave && (obj == area_ || obj == area_->viewport())) {
            idleTimer_->start(500);
        }
        return QObject::eventFilter(obj, ev);
    }

private slots:
    void reveal() {
        if (!area_) return;
        fadeAnim_->stop();
        alpha_ = 1.0;
        for (QScrollBar* sb : {area_->verticalScrollBar(), area_->horizontalScrollBar()}) {
            if (sb) {
                sb->setProperty("macScrollAlpha", 1.0);
                sb->update();
            }
        }
        idleTimer_->start(850);
    }

    void fadeOut() {
        if (!area_) return;
        auto* vsb = area_->verticalScrollBar();
        auto* hsb = area_->horizontalScrollBar();
        if ((vsb && (vsb->underMouse() || vsb->isSliderDown())) ||
            (hsb && (hsb->underMouse() || hsb->isSliderDown()))) {
            idleTimer_->start(500);
            return;
        }
        fadeAnim_->stop();
        fadeAnim_->setStartValue(alpha_);
        fadeAnim_->setEndValue(0.0);
        fadeAnim_->start();
    }

private:
    QAbstractScrollArea* area_ = nullptr;
    MacOverlayScrollStyle* style_ = nullptr;
    QTimer* idleTimer_ = nullptr;
    QVariantAnimation* fadeAnim_ = nullptr;
    double alpha_ = 0.0;
};

class MacCalendar : public QCalendarWidget {
    Q_OBJECT
public:
    explicit MacCalendar(bool dark = false, QWidget* parent = nullptr) : QCalendarWidget(parent) {
        setObjectName("macCalendar");
        setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
        setGridVisible(false);
        setNavigationBarVisible(true);
        setDarkMode(dark);
    }
    void setDarkMode(bool dark) {
        dark_ = dark;
        surface_ = dark ? QColor("#28282b") : QColor("#ffffff");
        accent_ = dark ? QColor("#0a84ff") : QColor("#007aff");
        QPalette pal;
        QColor fg(dark ? "#f5f5f7" : "#1d1d1f");
        pal.setColor(QPalette::Window, surface_);
        pal.setColor(QPalette::Base, surface_);
        pal.setColor(QPalette::AlternateBase, surface_);
        pal.setColor(QPalette::Text, fg);
        pal.setColor(QPalette::WindowText, fg);
        pal.setColor(QPalette::Button, surface_);
        pal.setColor(QPalette::ButtonText, fg);
        setPalette(pal);
        QTextCharFormat hdrFmt;
        hdrFmt.setBackground(surface_);
        hdrFmt.setForeground(QColor(dark ? "#98989d" : "#86868b"));
        setHeaderTextFormat(hdrFmt);
        QTextCharFormat wkFmt;
        wkFmt.setForeground(QColor(dark ? "#b0b3b8" : "#6e6e73"));
        setWeekdayTextFormat(Qt::Saturday, wkFmt);
        setWeekdayTextFormat(Qt::Sunday, wkFmt);
        update();
    }
protected:
    void paintCell(QPainter* p, const QRect& rect, QDate date) const override {
        if (date != selectedDate()) { QCalendarWidget::paintCell(p, rect, date); return; }
        p->save();
        p->fillRect(rect, surface_);
        p->setRenderHint(QPainter::Antialiasing, true);
        p->setPen(Qt::NoPen);
        p->setBrush(accent_);
        double r = std::min(12.0, (std::min(rect.width(), rect.height()) - 2.0) / 2.0);
        if (r > 0) p->drawEllipse(QRectF(rect).center(), r, r);
        p->setPen(QColor("#ffffff"));
        p->drawText(rect, Qt::AlignCenter, QString::number(date.day()));
        p->restore();
    }
private:
    bool dark_ = false;
    QColor surface_, accent_;
};

class ColorWheelWidget : public QWidget {
    Q_OBJECT
public:
    explicit ColorWheelWidget(const QColor& initial, QWidget* parent = nullptr)
        : QWidget(parent), color_(initial) {
        setFixedSize(164, 164);
        brightness_ = std::clamp(color_.isValid() ? color_.valueF() : 1.0f, 0.0f, 1.0f);
    }
    void setBrightness(double v) {
        brightness_ = std::clamp(v, 0.0, 1.0);
        float h = 0, s = 0, _v = 0, a = 1;
        color_.getHsvF(&h, &s, &_v, &a);
        if (h < 0) h = 0;
        color_ = QColor::fromHsvF(h, s, float(brightness_));
        update();
        emit colorPicked(color_);
    }
    void setColorSilent(const QColor& c) {
        if (!c.isValid()) return;
        color_ = c;
        brightness_ = std::clamp(double(c.valueF()), 0.0, 1.0);
        update();
    }
signals:
    void colorPicked(const QColor& c);
protected:
    void mousePressEvent(QMouseEvent* e) override { if (e->button() == Qt::LeftButton) pickAt(e->position()); }
    void mouseMoveEvent(QMouseEvent* e) override { if (e->buttons() & Qt::LeftButton) pickAt(e->position()); }
    void paintEvent(QPaintEvent*) override {
        static QPixmap sharedWheel;
        if (sharedWheel.isNull()) {
            const int sz = 164;
            QImage img(sz, sz, QImage::Format_ARGB32_Premultiplied);
            img.fill(0);
            double c = sz / 2.0, rad = sz / 2.0 - 4.0;
            for (int y = 0; y < sz; ++y) {
                for (int x = 0; x < sz; ++x) {
                    double dx = x - c, dy = y - c, dist = std::hypot(dx, dy);
                    if (dist <= rad) {
                        double hue = std::fmod(std::atan2(dy, dx) * 180.0 / M_PI + 360.0, 360.0);
                        img.setPixelColor(x, y, QColor::fromHsvF(float(hue / 360.0), float(std::min(1.0, dist / rad)), 1.0f));
                    }
                }
            }
            sharedWheel = QPixmap::fromImage(img);
        }
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.drawPixmap(0, 0, sharedWheel);
        double c = width() / 2.0, rad = width() / 2.0 - 4.0;
        float h = 0, s = 0, _v = 0, a = 1;
        color_.getHsvF(&h, &s, &_v, &a);
        if (h < 0) h = 0;
        double ang = h * 2.0 * M_PI;
        double px = c + std::cos(ang) * (s * rad), py = c + std::sin(ang) * (s * rad);
        p.setBrush(color_);
        p.setPen(QPen(QColor("#ffffff"), 2.0));
        p.drawEllipse(QPointF(px, py), 7.0, 7.0);
    }
private:
    void pickAt(const QPointF& pos) {
        double c = width() / 2.0, rad = width() / 2.0 - 4.0;
        double dx = pos.x() - c, dy = pos.y() - c;
        double dist = std::min(rad, std::hypot(dx, dy));
        double hue = std::fmod(std::atan2(dy, dx) * 180.0 / M_PI + 360.0, 360.0);
        color_ = QColor::fromHsvF(float(hue / 360.0), float(dist / rad), float(brightness_));
        update();
        emit colorPicked(color_);
    }
    QColor color_;
    double brightness_ = 1.0;
};

class MacColorPanel : public QDialog {
    Q_OBJECT
public:
    explicit MacColorPanel(const QColor& initial = QColor("#0a84ff"), const QString& title = "Colors",
                           bool dark = false, QWidget* parent = nullptr)
        : QDialog(parent), color_(initial.isValid() ? initial : QColor("#0a84ff")), dark_(dark) {
        setWindowTitle(title);
        setFixedWidth(290);
        setStyleSheet(dark
            ? "QDialog { background: #262629; color: #f5f5f7; } QLabel { color: #f5f5f7; font-size: 11px; } QLineEdit { background: #1c1c1e; border: 1px solid #3a3a3e; border-radius: 5px; color: #f5f5f7; padding: 3px 6px; }"
            : "QDialog { background: #f2f2f7; color: #1d1d1f; } QLabel { color: #1d1d1f; font-size: 11px; } QLineEdit { background: #ffffff; border: 1px solid #d1d1d6; border-radius: 5px; color: #1d1d1f; padding: 3px 6px; }");
        auto* lay = new QVBoxLayout(this);
        lay->setContentsMargins(14, 12, 14, 12);
        lay->setSpacing(10);

        auto* topRow = new QHBoxLayout();
        wheel_ = new ColorWheelWidget(color_, this);
        brightSlider_ = new QSlider(Qt::Vertical, this);
        brightSlider_->setRange(0, 100);
        brightSlider_->setValue(int(color_.valueF() * 100));
        brightSlider_->setFixedHeight(156);
        topRow->addWidget(wheel_, 1, Qt::AlignCenter);
        topRow->addWidget(brightSlider_);
        lay->addLayout(topRow);

        auto* hexRow = new QHBoxLayout();
        preview_ = new QLabel();
        preview_->setFixedSize(28, 24);
        hexEdit_ = new QLineEdit(color_.name());
        hexRow->addWidget(preview_);
        hexRow->addWidget(new QLabel("Hex:"));
        hexRow->addWidget(hexEdit_, 1);
        lay->addLayout(hexRow);

        auto* swRow = new QHBoxLayout();
        for (const char* hex : {"#ff3b30", "#ff9500", "#ffcc00", "#34c759", "#007aff", "#af52de"}) {
            auto* b = new QPushButton();
            b->setFixedSize(24, 24);
            b->setStyleSheet(QString("background: %1; border-radius: 12px; border: 1px solid rgba(0,0,0,0.2);").arg(hex));
            connect(b, &QPushButton::clicked, this, [this, hex]() { setColor(QColor(hex)); });
            swRow->addWidget(b);
        }
        lay->addLayout(swRow);

        auto* okBtn = new QPushButton("Done");
        connect(okBtn, &QPushButton::clicked, this, &QDialog::accept);
        lay->addWidget(okBtn, 0, Qt::AlignRight);

        connect(wheel_, &ColorWheelWidget::colorPicked, this, [this](const QColor& c) { setColor(c, true); });
        connect(brightSlider_, &QSlider::valueChanged, this, [this](int v) { wheel_->setBrightness(v / 100.0); });
        connect(hexEdit_, &QLineEdit::editingFinished, this, [this]() {
            QColor c(hexEdit_->text().trimmed());
            if (c.isValid()) setColor(c);
        });
        setColor(color_);
    }
    QColor selectedColor() const { return color_; }
signals:
    void colorSelected(const QColor& c);
private:
    void setColor(const QColor& c, bool fromWheel = false) {
        if (!c.isValid()) return;
        color_ = c;
        preview_->setStyleSheet(QString("background: %1; border-radius: 5px; border: 1px solid rgba(0,0,0,0.25);").arg(c.name()));
        if (!fromWheel) wheel_->setColorSilent(c);
        hexEdit_->blockSignals(true);
        hexEdit_->setText(c.name());
        hexEdit_->blockSignals(false);
        emit colorSelected(c);
    }
    QColor color_;
    bool dark_ = false;
    ColorWheelWidget* wheel_;
    QSlider* brightSlider_;
    QLabel* preview_;
    QLineEdit* hexEdit_;
};

class MacChartView : public QWidget {
    Q_OBJECT
public:
    explicit MacChartView(const QVector<QPair<QString, double>>& bars, bool dark = false, QWidget* parent = nullptr)
        : QWidget(parent), bars_(bars), dark_(dark) {
        if (bars_.isEmpty()) bars_ = {{"CPU", 42}, {"GPU", 68}, {"MEM", 55}, {"NET", 30}};
        setMinimumSize(320, 170);
        setMouseTracking(true);
    }
    void setDarkMode(bool dark) { dark_ = dark; update(); }
protected:
    void mouseMoveEvent(QMouseEvent* e) override {
        int nh = -1;
        for (int i = 0; i < barRects_.size(); ++i) if (barRects_[i].contains(e->position())) nh = i;
        if (nh != hoverBar_) { hoverBar_ = nh; update(); }
        QWidget::mouseMoveEvent(e);
    }
    void leaveEvent(QEvent* e) override { hoverBar_ = -1; update(); QWidget::leaveEvent(e); }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        double w = width(), h = height();
        p.setBrush(dark_ ? QColor(255, 255, 255, 10) : QColor("#ffffff"));
        p.setPen(QPen(dark_ ? QColor(255, 255, 255, 24) : QColor(0, 0, 0, 20), 1.0));
        p.drawRoundedRect(QRectF(0.5, 0.5, w - 1.0, h - 1.0), 10.0, 10.0);
        double maxV = 1.0;
        for (const auto& b : bars_) maxV = std::max(maxV, b.second);
        double padL = 24.0, padR = 18.0, padT = 26.0, padB = 30.0;
        double plotW = std::max(40.0, w - padL - padR), plotH = std::max(40.0, h - padT - padB);
        p.setPen(QPen(dark_ ? QColor(255, 255, 255, 16) : QColor(0, 0, 0, 14), 1.0));
        for (int g = 0; g <= 3; ++g) {
            double gy = padT + (plotH * g) / 3.0;
            p.drawLine(QPointF(padL, gy), QPointF(w - padR, gy));
        }
        double step = plotW / std::max(1, int(bars_.size()));
        double bw = std::min(44.0, step * 0.58);
        barRects_.clear();
        for (int i = 0; i < bars_.size(); ++i) {
            double bh = (bars_[i].second / maxV) * plotH;
            double bx = padL + i * step + (step - bw) / 2.0;
            double by = padT + (plotH - bh);
            QRectF br(bx, by, bw, bh);
            barRects_.append(br);
            QLinearGradient gr(bx, by, bx, by + bh);
            bool hov = (i == hoverBar_);
            gr.setColorAt(0.0, QColor(hov ? (dark_ ? "#409cff" : "#3395ff") : (dark_ ? "#0a84ff" : "#007aff")));
            gr.setColorAt(1.0, QColor(hov ? "#70b5ff" : (dark_ ? "#0055d4" : "#3898ff")));
            p.setBrush(gr);
            p.setPen(Qt::NoPen);
            p.drawRoundedRect(br, 5.0, 5.0);
            p.setPen(dark_ ? QColor("#98a2b3") : QColor("#6e6e73"));
            p.drawText(QRectF(bx - 12.0, by - 18.0, bw + 24.0, 16.0), Qt::AlignCenter,
                       QString::number(int(std::round(bars_[i].second))));
            p.setPen(dark_ ? QColor("#dce2ee") : QColor("#1d1d1f"));
            p.drawText(QRectF(bx - 18.0, padT + plotH + 4.0, bw + 36.0, 18.0), Qt::AlignCenter, bars_[i].first);
        }
    }
private:
    QVector<QPair<QString, double>> bars_;
    QVector<QRectF> barRects_;
    bool dark_ = false;
    int hoverBar_ = -1;
};

class MacLottieView : public QWidget {
    Q_OBJECT
public:
    explicit MacLottieView(const QString& anim = "pulse", bool dark = false, QWidget* parent = nullptr)
        : QWidget(parent), anim_(anim), dark_(dark) {
        setFixedSize(116, 116);
        setCursor(Qt::PointingHandCursor);
        setToolTip(QString("Lottie: %1 (click to pause/play)").arg(anim));
        timer_ = new QTimer(this);
        connect(timer_, &QTimer::timeout, this, [this]() {
            if (playing_) { phase_ = std::fmod(phase_ + 0.05, 1.0); update(); }
        });
    }
    void setAppNap(bool nap) {
        appNap_ = nap;
        if (appNap_) timer_->stop();
        else if (playing_ && isVisible() && !timer_->isActive()) timer_->start(33);
    }
protected:
    void showEvent(QShowEvent* e) override { if (playing_ && !appNap_ && !timer_->isActive()) timer_->start(33); QWidget::showEvent(e); }
    void hideEvent(QHideEvent* e) override { timer_->stop(); QWidget::hideEvent(e); }
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            playing_ = !playing_;
            if (playing_ && !appNap_ && !timer_->isActive()) timer_->start(33);
            else timer_->stop();
            update();
        }
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        double cx = width() / 2.0, cy = height() / 2.0;
        QColor accent(dark_ ? "#0a84ff" : "#007aff");
        for (int r = 0; r < 2; ++r) {
            double t = std::fmod(phase_ + r * 0.5, 1.0);
            QColor c = accent;
            c.setAlpha(int((1.0 - t) * 160));
            p.setPen(QPen(c, 2.2));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(QPointF(cx, cy), 18.0 + t * 34.0, 18.0 + t * 34.0);
        }
        p.setPen(Qt::NoPen);
        p.setBrush(accent);
        p.drawEllipse(QPointF(cx, cy), 18.0, 18.0);
        double ang = phase_ * 2.0 * M_PI;
        p.setPen(QPen(QColor("#ffffff"), 2.2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(cx - std::cos(ang) * 7.0, cy - std::sin(ang) * 7.0),
                   QPointF(cx + std::cos(ang) * 7.0, cy + std::sin(ang) * 7.0));
    }
private:
    QString anim_;
    bool dark_ = false, playing_ = true, appNap_ = false;
    double phase_ = 0.0;
    QTimer* timer_;
};

class MacLevelIndicator : public QWidget {
    Q_OBJECT
public:
    MacLevelIndicator(int val = 3, int maxVal = 5, bool dark = false, QWidget* parent = nullptr)
        : QWidget(parent), maxVal_(std::clamp(maxVal, 1, 12)), val_(std::clamp(val, 0, maxVal_)), dark_(dark) {
        setFixedSize(maxVal_ * 22 + 4, 20);
        setFocusPolicy(Qt::StrongFocus);
        setCursor(Qt::PointingHandCursor);
    }
    int value() const { return val_; }
signals:
    void levelChanged(int v);
protected:
    void keyPressEvent(QKeyEvent* e) override {
        if (e->key() == Qt::Key_Left) { val_ = std::max(0, val_ - 1); update(); emit levelChanged(val_); return; }
        if (e->key() == Qt::Key_Right) { val_ = std::min(maxVal_, val_ + 1); update(); emit levelChanged(val_); return; }
        QWidget::keyPressEvent(e);
    }
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            double gap = 3.0, segW = (width() - 4.0 - gap * (maxVal_ - 1)) / maxVal_;
            val_ = std::clamp(int((e->position().x() - 2.0) / (segW + gap)) + 1, 0, maxVal_);
            update();
            emit levelChanged(val_);
        }
    }
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        double gap = 3.0, segW = (width() - 4.0 - gap * (maxVal_ - 1)) / maxVal_;
        QColor offCol = dark_ ? QColor(255, 255, 255, 32) : QColor(0, 0, 0, 26);
        for (int i = 0; i < maxVal_; ++i) {
            QColor col = offCol;
            if (i < val_) col = (i >= maxVal_ - 1) ? QColor("#ff3b30") : (i >= maxVal_ - 2 ? QColor("#ff9f0a") : QColor(dark_ ? "#30d158" : "#34c759"));
            p.setPen(Qt::NoPen);
            p.setBrush(col);
            p.drawRoundedRect(QRectF(2.0 + i * (segW + gap), 3.0, segW, height() - 6.0), 3.0, 3.0);
        }
    }
private:
    int maxVal_, val_;
    bool dark_ = false;
};

class MacPathControl : public QWidget {
    Q_OBJECT
public:
    MacPathControl(const QString& path, bool dark = false, QWidget* parent = nullptr) : QWidget(parent) {
        auto* lay = new QHBoxLayout(this);
        lay->setContentsMargins(6, 2, 6, 2);
        lay->setSpacing(2);
        QStringList segs{"Macintosh HD"};
        for (const QString& s : path.split('/', Qt::SkipEmptyParts)) segs << s;
        QString txt = dark ? "#e5e9f0" : "#1d1d1f", hov = dark ? "#0a84ff" : "#007aff";
        for (int i = 0; i < segs.size(); ++i) {
            if (i > 0) {
                auto* ch = new QLabel("›");
                ch->setStyleSheet("color: #8e8e93; font-size: 13px; background: transparent;");
                lay->addWidget(ch);
            }
            auto* b = new QPushButton(segs[i]);
            b->setFlat(true);
            b->setCursor(Qt::PointingHandCursor);
            b->setStyleSheet(QString("QPushButton { background: transparent; border: none; color: %1; font-size: 12px; font-weight: %2; padding: 2px 4px; } QPushButton:hover { color: %3; }")
                                 .arg(txt, i == segs.size() - 1 ? "600" : "400", hov));
            connect(b, &QPushButton::clicked, this, [this, s = segs[i]]() { emit segmentClicked(s); });
            lay->addWidget(b);
        }
        lay->addStretch(1);
    }
signals:
    void segmentClicked(const QString& seg);
};

class MacTokenField : public QWidget {
    Q_OBJECT
public:
    MacTokenField(const QStringList& tokens, bool dark = false, QWidget* parent = nullptr)
        : QWidget(parent), tokens_(tokens), dark_(dark) {
        lay_ = new QHBoxLayout(this);
        lay_->setContentsMargins(6, 4, 6, 4);
        lay_->setSpacing(4);
        input_ = new QLineEdit();
        input_->setPlaceholderText("Add token...");
        connect(input_, &QLineEdit::returnPressed, this, [this]() {
            QString v = input_->text().trimmed();
            if (!v.isEmpty() && !tokens_.contains(v)) {
                tokens_.append(v);
                input_->clear();
                rebuild();
                emit tokensChanged(tokens_);
            }
        });
        rebuild();
    }
signals:
    void tokensChanged(const QStringList& toks);
private:
    void rebuild() {
        while (lay_->count() > 0) {
            QLayoutItem* it = lay_->takeAt(0);
            if (it->widget() && it->widget() != input_) it->widget()->deleteLater();
            delete it;
        }
        QString bg = dark_ ? "rgba(10,132,255,0.28)" : "rgba(0,122,255,0.14)";
        QString fg = dark_ ? "#64b5ff" : "#0066cc";
        for (const QString& t : tokens_) {
            auto* b = new QPushButton(t + "  ×");
            b->setCursor(Qt::PointingHandCursor);
            b->setStyleSheet(QString("QPushButton { background: %1; color: %2; border: none; border-radius: 6px; padding: 2px 7px; font-size: 11px; font-weight: 600; }").arg(bg, fg));
            connect(b, &QPushButton::clicked, this, [this, t]() {
                tokens_.removeAll(t);
                rebuild();
                emit tokensChanged(tokens_);
            });
            lay_->addWidget(b);
        }
        input_->setStyleSheet(QString("border: none; background: transparent; color: %1; font-size: 12px; min-width: 70px;").arg(dark_ ? "#f5f5f7" : "#1d1d1f"));
        lay_->addWidget(input_, 1);
    }
    QStringList tokens_;
    bool dark_ = false;
    QHBoxLayout* lay_;
    QLineEdit* input_;
};
