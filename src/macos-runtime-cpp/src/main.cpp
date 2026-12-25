#include "MacChrome.hpp"
#include "XcodeConsoleWindow.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDate>
#include <QDateTime>
#include <QDateTimeEdit>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMessageBox>
#include <QLineEdit>
#include <QListWidget>
#include <QMap>
#include <QMenuBar>
#include <QMouseEvent>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPainterPath>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSizePolicy>
#include <QSlider>
#include <QSplitter>
#include <QTextBrowser>
#include <QUrl>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <QWindow>
#include <functional>

class RuntimeMacWindowCpp : public QWidget {
public:
    RuntimeMacWindowCpp(const QJsonObject& rootNode, const QString& sourcePath,
                        bool dark, XcodeConsoleWindow* console)
        : dark_(dark), console_(console) {
        QJsonArray rectArr = rootNode["rect"].toArray();
        int winW = rectArr.size() >= 4 ? qBound(420, int(rectArr[2].toDouble(780)), 1100) : 780;
        int winH = rectArr.size() >= 4 ? qBound(300, int(rectArr[3].toDouble(500)), 800) : 500;
        QString title = rootNode["text"].toString(QFileInfo(sourcePath).fileName());
        winTitle_ = title;

        setWindowTitle(title);
        setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
        setAttribute(Qt::WA_TranslucentBackground, true);
        setMinimumSize(360, 240);
        resize(winW, winH + 24);

        QJsonObject svObj = rootNode["state_vars"].toObject();
        for (auto it = svObj.begin(); it != svObj.end(); ++it) {
            stateVars_[it.key()] = it.value().toBool();
        }

        auto* outer = new QVBoxLayout(this);
        outer->setContentsMargins(8, 8, 8, 8);

        shell_ = new QFrame(this);
        shell_->setObjectName("macRuntimeShell");
        auto* shadow = new QGraphicsDropShadowEffect(shell_);
        shadow->setBlurRadius(18);
        shadow->setOffset(0, 3);
        shadow->setColor(QColor(0, 0, 0, 55));
        shell_->setGraphicsEffect(shadow);
        auto* sLay = new QVBoxLayout(shell_);
        sLay->setContentsMargins(0, 0, 0, 0);
        sLay->setSpacing(0);

        // Titlebar
        auto* tbar = new QFrame();
        tbar->setObjectName("macTitlebar");
        tbar->setFixedHeight(36);
        auto* tbLay = new QHBoxLayout(tbar);
        tbLay->setContentsMargins(14, 0, 14, 0);
        trafficLights_ = new TrafficLightGroup(this, tbar);
        trafficLights_->setDarkMode(dark_);
        auto* tlbl = new QLabel(title);
        tlbl->setAlignment(Qt::AlignCenter);
        tlbl->setStyleSheet(QString("font-weight: 600; font-size: 12px; color: %1; background: transparent;")
                                .arg(dark_ ? "#e5e9f0" : "#1d1d1f"));
        tbLay->addWidget(trafficLights_);
        tbLay->addWidget(tlbl, 1);
        QJsonArray tbItems = rootNode["toolbar_items"].toArray();
        if (!tbItems.isEmpty()) {
            auto* tbBox = new QWidget(tbar);
            auto* tbl = new QHBoxLayout(tbBox);
            tbl->setContentsMargins(0, 0, 0, 0);
            tbl->setSpacing(6);
            for (const QJsonValue& tv : tbItems) {
                QString tl = tv.toString();
                auto* tbtn = new QPushButton(tl);
                tbtn->setStyleSheet("QPushButton { padding: 2px 10px; font-size: 11px; border-radius: 6px; }");
                connect(tbtn, &QPushButton::clicked, this, [this, tl]() {
                    emitLog(QString("NSToolbarItem [%1] clicked").arg(tl));
                });
                tbl->addWidget(tbtn);
            }
            tbLay->addWidget(tbBox);
        } else {
            tbLay->addSpacing(56);
        }
        sLay->addWidget(tbar);

        QJsonArray menus = rootNode["menus"].toArray();
        if (!menus.isEmpty()) {
            auto* mbar = new QMenuBar(shell_);
            mbar->setObjectName("macMenuBar");
            if (dark_) {
                mbar->setStyleSheet(
                    "QMenuBar { background: rgba(255,255,255,0.03); color: #e5e9f0; border-bottom: 1px solid rgba(255,255,255,0.08); padding: 2px 8px; font-size: 12px; }"
                    "QMenuBar::item { padding: 3px 10px; border-radius: 5px; }"
                    "QMenuBar::item:selected { background: #0a84ff; color: #ffffff; }"
                    "QMenu { background: #2c2c2e; color: #f5f5f7; border: 1px solid rgba(255,255,255,0.16); border-radius: 8px; padding: 4px; }"
                    "QMenu::item { padding: 5px 16px; border-radius: 5px; }"
                    "QMenu::item:selected { background: #0a84ff; color: #ffffff; }");
            } else {
                mbar->setStyleSheet(
                    "QMenuBar { background: rgba(0,0,0,0.025); color: #1d1d1f; border-bottom: 1px solid rgba(0,0,0,0.08); padding: 2px 8px; font-size: 12px; }"
                    "QMenuBar::item { padding: 3px 10px; border-radius: 5px; }"
                    "QMenuBar::item:selected { background: #007aff; color: #ffffff; }"
                    "QMenu { background: #ffffff; color: #1d1d1f; border: 1px solid rgba(0,0,0,0.14); border-radius: 8px; padding: 4px; }"
                    "QMenu::item { padding: 5px 16px; border-radius: 5px; }"
                    "QMenu::item:selected { background: #007aff; color: #ffffff; }");
            }
            for (const QJsonValue& mv : menus) {
                QJsonObject mo = mv.toObject();
                QString mTitle = mo["title"].toString("Menu");
                QMenu* qm = mbar->addMenu(mTitle);
                for (const QJsonValue& iv : mo["items"].toArray()) {
                    QString il = iv.toString();
                    QAction* act = qm->addAction(il);
                    connect(act, &QAction::triggered, this, [this, mTitle, il]() {
                        emitLog(QString("NSMenu [%1 -> %2] triggered").arg(mTitle, il));
                    });
                }
            }
            sLay->addWidget(mbar);
        }

        netMgr_ = new QNetworkAccessManager(this);
        httpUrl_ = rootNode["http_url"].toString();

        auto* bodyHost = new QWidget();
        auto* bodyLay = new QVBoxLayout(bodyHost);
        bodyLay->setContentsMargins(10, 10, 10, 10);
        bodyLay->setSpacing(8);

        QJsonArray kids = rootNode["children"].toArray();
        bool hasExpandable = false;
        for (const QJsonValue& kv : kids) {
            QString kc = kv.toObject()["class"].toString();
            if (kc.contains("SplitView") || kc == "NSTabView" || kc == "NSTextView" || kc == "NSScrollView") {
                hasExpandable = true;
            }
            QWidget* kw = buildWidget(kv.toObject());
            if (kw->property("macCenter").toBool()) bodyLay->addWidget(kw, 0, Qt::AlignHCenter);
            else bodyLay->addWidget(kw);
        }
        if (!hasExpandable) bodyLay->setAlignment(Qt::AlignVCenter);
        sLay->addWidget(bodyHost, 1);
        outer->addWidget(shell_);

        applyTheme();
        emitLog(QString("Window initialized: '%1' (%2x%3) [Qt6 C++]").arg(title).arg(winW).arg(winH));
    }

    void setAppNap(bool nap, bool deep = false) {
        deep = deep && nap;
        if (nap == appNap_ && (!nap || deep == appNapDeep_)) return;
        appNap_ = nap;
        appNapDeep_ = deep;
        for (auto* sp : findChildren<MacSpinner*>()) sp->setAppNap(nap);
        for (auto* lt : findChildren<MacLottieView*>()) lt->setAppNap(nap);
        if (console_) console_->setAppNapState(nap, deep);
        emitLog(nap ? "[App Nap] Entered low-power state (timers suspended)"
                    : "[App Nap] Resumed active state (full timer rate)");
    }

protected:
    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton && e->position().y() <= 44) {
            if (windowHandle() && windowHandle()->startSystemMove()) return;
            dragPos_ = e->globalPosition().toPoint() - frameGeometry().topLeft();
            dragging_ = true;
        }
        QWidget::mousePressEvent(e);
    }
    void mouseMoveEvent(QMouseEvent* e) override {
        if (dragging_ && (e->buttons() & Qt::LeftButton)) {
            move(e->globalPosition().toPoint() - dragPos_);
        }
        QWidget::mouseMoveEvent(e);
    }
    void mouseReleaseEvent(QMouseEvent* e) override {
        dragging_ = false;
        QWidget::mouseReleaseEvent(e);
    }
    void changeEvent(QEvent* e) override {
        if (e->type() == QEvent::WindowStateChange) {
            if (isMinimized()) setAppNap(true, true);
            else if (isActiveWindow()) setAppNap(false);
        } else if (e->type() == QEvent::ActivationChange) {
            if (trafficLights_) trafficLights_->setWindowActive(isActiveWindow());
            if (isActiveWindow()) {
                wasActivated_ = true;
                if (!isMinimized()) setAppNap(false);
            } else if (wasActivated_ || isMinimized()) {
                setAppNap(true, isMinimized());
            }
        }
        QWidget::changeEvent(e);
    }
    void closeEvent(QCloseEvent* e) override {
        emitLog("Window closing.");
        if (console_) console_->close();
        QWidget::closeEvent(e);
    }

private:
    void emitLog(const QString& m) {
        if (console_) console_->appendLog(m);
        else {
            std::fprintf(stdout, "[macOS-C++] %s\n", m.toUtf8().constData());
            std::fflush(stdout);
        }
    }

    void applyTheme() {
        QPalette pal = palette();
        pal.setColor(QPalette::Window, dark_ ? QColor("#1c1c1e") : QColor("#f2f2f7"));
        pal.setColor(QPalette::WindowText, dark_ ? QColor("#f0f3f8") : QColor("#1d1d1f"));
        setPalette(pal);
        qApp->setPalette(pal);
        if (dark_) {
            shell_->setStyleSheet(
                "QFrame#macRuntimeShell { background: #1c1c1e; border: 1px solid rgba(255,255,255,0.14); border-radius: 12px; }"
                "QFrame#macTitlebar { background: rgba(255,255,255,0.035); border-top-left-radius: 12px; border-top-right-radius: 12px; }"
                "QFrame#macGlassSidebar { background: rgba(255,255,255,0.06); border: 1px solid rgba(255,255,255,0.12); border-radius: 12px; }"
                "QFrame#macContentCard { background: rgba(255,255,255,0.025); border: 1px solid rgba(255,255,255,0.09); border-radius: 12px; }"
                "QListWidget { background: transparent; border: none; color: #dce2ee; font-size: 13px; outline: none; }"
                "QListWidget::item { padding: 7px 10px; border-radius: 8px; }"
                "QListWidget::item:selected { background: #0a84ff; color: white; font-weight: 600; }"
                "QPushButton { background: rgba(255,255,255,0.12); border: 1px solid rgba(255,255,255,0.18); border-radius: 7px; padding: 5px 15px; color: #f5f7fa; font-size: 12px; font-weight: 500; }"
                "QPushButton:hover { background: rgba(255,255,255,0.18); border-color: #0a84ff; }"
                "QPushButton:disabled { color: #7a808c; background: rgba(255,255,255,0.05); border-color: rgba(255,255,255,0.08); }"
                "QPushButton#primaryBtn { background-color: #0a84ff; border: 1px solid #0a84ff; color: white; font-weight: 600; }"
                "QPushButton#primaryBtn:hover { background-color: #409cff; }"
                "QPushButton#destructiveBtn { background-color: #ff453a; border: none; color: white; font-weight: 600; }"
                "QPushButton#borderlessBtn { background: transparent; border: none; color: #0a84ff; font-weight: 500; padding: 5px 10px; }"
                "QLineEdit, QTextEdit, QSpinBox, QDoubleSpinBox, QDateTimeEdit#macDatePicker { background: rgba(255,255,255,0.07); border: 1px solid rgba(255,255,255,0.16); border-radius: 8px; padding: 5px 10px; color: #f0f3f8; font-size: 12px; }"
                "QDateTimeEdit#macDatePicker::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 18px; border: none; background: transparent; }"
                "QLineEdit:focus, QTextEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QDateTimeEdit#macDatePicker:focus { border-color: #0a84ff; }"
                "QComboBox#macPopupButton { background: rgba(255,255,255,0.07); border: 1px solid rgba(255,255,255,0.18); border-radius: 6px; padding: 3px 26px 3px 9px; color: #f5f5f7; font-size: 12px; }"
                "QComboBox#macPopupButton::drop-down { subcontrol-origin: padding; subcontrol-position: top right; width: 22px; border: none; }"
                "QComboBox#macPopupButton::down-arrow { image: none; }"
                "QComboBox#macPopupButton QAbstractItemView { background: #2c2c2e; color: #f5f5f7; border: 1px solid rgba(255,255,255,0.18); border-radius: 8px; padding: 4px; outline: none; selection-background-color: #0a84ff; selection-color: #ffffff; }"
                "QCheckBox, QRadioButton { color: #e5e9f0; font-size: 12px; spacing: 8px; }"
                "QGroupBox { border: 1px solid rgba(255,255,255,0.12); border-radius: 10px; margin-top: 14px; padding-top: 10px; color: #9ea8ba; font-size: 11px; font-weight: 600; }"
                "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 6px; }"
                "QTabWidget::tab-bar { alignment: center; }"
                "QTabWidget::pane { background: #1c1c1e; border: 1px solid rgba(255,255,255,0.10); border-radius: 10px; padding: 10px; margin-top: 4px; }"
                "QTabWidget > QStackedWidget { background: #1c1c1e; }"
                "QTabBar::tab { background: transparent; color: #9ea8ba; padding: 5px 14px; border-radius: 7px; margin: 0 2px; font-size: 12px; }"
                "QTabBar::tab:selected { background: rgba(255,255,255,0.16); color: #f5f7fa; font-weight: 600; }"
                "QProgressBar { background: rgba(255,255,255,0.14); border: none; border-radius: 3px; min-height: 6px; max-height: 6px; }"
                "QProgressBar::chunk { background: #0a84ff; border-radius: 3px; }"
                "QSlider::groove:horizontal { background: rgba(255,255,255,0.16); height: 4px; border-radius: 2px; }"
                "QSlider::sub-page:horizontal { background: #0a84ff; height: 4px; border-radius: 2px; }"
                "QSlider::add-page:horizontal { background: rgba(255,255,255,0.16); height: 4px; border-radius: 2px; }"
                "QSlider::handle:horizontal { background: #ffffff; width: 16px; height: 16px; margin: -6px 0; border-radius: 8px; }"
                "QHeaderView::section { background: rgba(255,255,255,0.04); color: #9ea8ba; border: none; border-right: 1px solid rgba(255,255,255,0.08); border-bottom: 1px solid rgba(255,255,255,0.10); padding: 4px 10px; font-size: 11px; font-weight: 600; }"
                "QTableWidget { background: transparent; border: 1px solid rgba(255,255,255,0.10); border-radius: 8px; color: #e5e9f0; font-size: 12px; alternate-background-color: rgba(255,255,255,0.03); }"
                "QTableWidget::item:selected { background: #0a84ff; color: #ffffff; }"
                "QScrollBar:vertical { background: transparent; width: 10px; margin: 2px 2px 2px 0; border: none; }"
                "QScrollBar::handle:vertical { background: rgba(255,255,255,0.26); min-height: 24px; border-radius: 4px; }"
                "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical, QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { height: 0px; background: transparent; }"
                "QScrollBar:horizontal { background: transparent; height: 10px; margin: 0 2px 2px 2px; border: none; }"
                "QScrollBar::handle:horizontal { background: rgba(255,255,255,0.26); min-width: 24px; border-radius: 4px; }"
                "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal, QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { width: 0px; background: transparent; }"
                "QAbstractScrollArea::corner, QTableCornerButton::section { background: transparent; border: none; }"
                "QLabel { color: #f0f3f8; background: transparent; }");
        } else {
            shell_->setStyleSheet(
                "QFrame#macRuntimeShell { background: #f2f2f7; border: 1px solid rgba(0,0,0,0.14); border-radius: 12px; }"
                "QFrame#macTitlebar { background: rgba(0,0,0,0.03); border-top-left-radius: 12px; border-top-right-radius: 12px; }"
                "QFrame#macGlassSidebar { background: rgba(255,255,255,0.72); border: 1px solid rgba(0,0,0,0.08); border-radius: 12px; }"
                "QFrame#macContentCard { background: #ffffff; border: 1px solid rgba(0,0,0,0.08); border-radius: 12px; }"
                "QListWidget { background: transparent; border: none; color: #1d1d1f; font-size: 13px; outline: none; }"
                "QListWidget::item { padding: 7px 10px; border-radius: 8px; }"
                "QListWidget::item:selected { background: #007aff; color: white; font-weight: 600; }"
                "QPushButton { background: #ffffff; border: 1px solid rgba(0,0,0,0.14); border-radius: 7px; padding: 5px 15px; color: #1d1d1f; font-size: 12px; font-weight: 500; }"
                "QPushButton:hover { background: #f0f0f5; border-color: #007aff; }"
                "QPushButton:disabled { color: #aeaeb2; background: rgba(0,0,0,0.04); border-color: rgba(0,0,0,0.08); }"
                "QPushButton#primaryBtn { background-color: #007aff; border: 1px solid #007aff; color: white; font-weight: 600; }"
                "QPushButton#primaryBtn:hover { background-color: #1a88ff; }"
                "QPushButton#destructiveBtn { background-color: #ff3b30; border: none; color: white; font-weight: 600; }"
                "QPushButton#borderlessBtn { background: transparent; border: none; color: #007aff; font-weight: 500; padding: 5px 10px; }"
                "QLineEdit, QTextEdit, QSpinBox, QDoubleSpinBox, QDateTimeEdit#macDatePicker { background: #ffffff; border: 1px solid rgba(0,0,0,0.16); border-radius: 8px; padding: 5px 10px; color: #1d1d1f; font-size: 12px; }"
                "QDateTimeEdit#macDatePicker::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 18px; border: none; background: transparent; }"
                "QLineEdit:focus, QTextEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QDateTimeEdit#macDatePicker:focus { border-color: #007aff; }"
                "QComboBox#macPopupButton { background: #ffffff; border: 1px solid rgba(0,0,0,0.16); border-radius: 6px; padding: 3px 26px 3px 9px; color: #1d1d1f; font-size: 12px; }"
                "QComboBox#macPopupButton::drop-down { subcontrol-origin: padding; subcontrol-position: top right; width: 22px; border: none; }"
                "QComboBox#macPopupButton::down-arrow { image: none; }"
                "QComboBox#macPopupButton QAbstractItemView { background: #ffffff; color: #1d1d1f; border: 1px solid rgba(0,0,0,0.16); border-radius: 8px; padding: 4px; outline: none; selection-background-color: #007aff; selection-color: #ffffff; }"
                "QCheckBox, QRadioButton { color: #1d1d1f; font-size: 12px; spacing: 8px; }"
                "QGroupBox { border: 1px solid rgba(0,0,0,0.12); border-radius: 10px; margin-top: 14px; padding-top: 10px; color: #6e6e73; font-size: 11px; font-weight: 600; }"
                "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 6px; }"
                "QTabWidget::tab-bar { alignment: center; }"
                "QTabWidget::pane { background: rgba(255,255,255,0.55); border: 1px solid rgba(0,0,0,0.09); border-radius: 10px; padding: 10px; margin-top: 4px; }"
                "QTabWidget > QStackedWidget { background: transparent; }"
                "QTabBar::tab { background: transparent; color: #6e6e73; padding: 5px 14px; border-radius: 7px; margin: 0 2px; font-size: 12px; }"
                "QTabBar::tab:selected { background: #ffffff; color: #1d1d1f; border: 1px solid rgba(0,0,0,0.08); font-weight: 600; }"
                "QProgressBar { background: rgba(0,0,0,0.12); border: none; border-radius: 3px; min-height: 6px; max-height: 6px; }"
                "QProgressBar::chunk { background: #007aff; border-radius: 3px; }"
                "QSlider::groove:horizontal { background: rgba(0,0,0,0.14); height: 4px; border-radius: 2px; }"
                "QSlider::sub-page:horizontal { background: #007aff; height: 4px; border-radius: 2px; }"
                "QSlider::add-page:horizontal { background: rgba(0,0,0,0.14); height: 4px; border-radius: 2px; }"
                "QSlider::handle:horizontal { background: #ffffff; border: 1px solid rgba(0,0,0,0.22); width: 16px; height: 16px; margin: -6px 0; border-radius: 8px; }"
                "QHeaderView::section { background: #f7f7f9; color: #6e6e73; border: none; border-right: 1px solid rgba(0,0,0,0.07); border-bottom: 1px solid rgba(0,0,0,0.10); padding: 4px 10px; font-size: 11px; font-weight: 600; }"
                "QTableWidget { background: #ffffff; border: 1px solid rgba(0,0,0,0.10); border-radius: 8px; color: #1d1d1f; font-size: 12px; alternate-background-color: #fafafa; }"
                "QTableWidget::item:selected { background: #007aff; color: #ffffff; }"
                "QScrollBar:vertical { background: transparent; width: 10px; margin: 2px 2px 2px 0; border: none; }"
                "QScrollBar::handle:vertical { background: rgba(0,0,0,0.26); min-height: 24px; border-radius: 4px; }"
                "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical, QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { height: 0px; background: transparent; }"
                "QScrollBar:horizontal { background: transparent; height: 10px; margin: 0 2px 2px 2px; border: none; }"
                "QScrollBar::handle:horizontal { background: rgba(0,0,0,0.26); min-width: 24px; border-radius: 4px; }"
                "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal, QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal { width: 0px; background: transparent; }"
                "QAbstractScrollArea::corner, QTableCornerButton::section { background: transparent; border: none; }"
                "QLabel { color: #1d1d1f; background: transparent; }");
        }
    }

    void refreshStateBindings() {
        for (const auto& b : stateBindings_) {
            if (!b.widget) continue;
            bool val = stateVars_.value(b.key, false);
            b.widget->setVisible(b.negated ? !val : val);
        }
    }

    QWidget* buildWidget(const QJsonObject& node) {
        QWidget* w = buildInner(node);
        if (node.contains("frame_size")) {
            QJsonValue fs = node["frame_size"];
            int fw = 0, fh = 0;
            if (fs.isObject()) {
                fw = fs.toObject()["w"].toInt(0);
                fh = fs.toObject()["h"].toInt(0);
            } else if (fs.isArray() && fs.toArray().size() >= 2) {
                fw = fs.toArray()[0].toInt(0);
                fh = fs.toArray()[1].toInt(0);
            }
            if (fw > 0) w->setMinimumWidth(fw);
            if (fh > 0) w->setMinimumHeight(fh);
        }
        QString badgeTxt = node["badge"].toString();
        if (!badgeTxt.isEmpty()) {
            auto* wrap = new QWidget();
            wrap->setProperty("macCenter", w->property("macCenter"));
            auto* gl = new QGridLayout(wrap);
            gl->setContentsMargins(0, 4, 6, 0);
            gl->addWidget(w, 0, 0);
            auto* pill = new QLabel(badgeTxt);
            pill->setAlignment(Qt::AlignCenter);
            pill->setStyleSheet(
                "QLabel { background: #ff3b30; color: #ffffff; font-size: 10px; font-weight: 700; "
                "border-radius: 8px; padding: 1px 6px; min-width: 16px; min-height: 16px; }");
            gl->addWidget(pill, 0, 0, Qt::AlignTop | Qt::AlignRight);
            w = wrap;
        }
        if (node.contains("visible_if")) {
            QString k = node["visible_if"].toString();
            stateBindings_.append({w, k, false});
            if (!stateVars_.value(k, false)) w->setVisible(false);
        } else if (node.contains("visible_if_not")) {
            QString k = node["visible_if_not"].toString();
            stateBindings_.append({w, k, true});
            if (stateVars_.value(k, false)) w->setVisible(false);
        }
        return w;
    }

    QWidget* buildInner(const QJsonObject& node) {
        QString cls = node["class"].toString("NSView");
        QString txt = node["text"].toString();
        QJsonArray kids = node["children"].toArray();

        if (cls.contains("SplitView") && kids.size() >= 2) {
            auto* sp = new QSplitter(node["stack_orient"].toInt(0) == 0 ? Qt::Horizontal : Qt::Vertical);
            for (const QJsonValue& kv : kids) sp->addWidget(buildWidget(kv.toObject()));
            return sp;
        }
        if (cls == "NSBox") {
            QString boxTitle = txt;
            boxTitle.replace("&", "&&");
            auto* gb = new QGroupBox(boxTitle);
            auto* vl = new QVBoxLayout(gb);
            vl->setContentsMargins(10, 10, 10, 10);
            vl->setSpacing(6);
            for (const QJsonValue& kv : kids) {
                QWidget* kw = buildWidget(kv.toObject());
                if (kw->inherits("MacPopUpButton") && kw->property("macCenter").toBool()) {
                    vl->addWidget(kw, 0, Qt::AlignLeft);
                } else if (kw->property("macCenter").toBool() && !kw->inherits("MacSegmentedControl")) {
                    vl->addWidget(kw, 0, Qt::AlignHCenter);
                } else {
                    vl->addWidget(kw);
                }
            }
            return gb;
        }
        if (cls == "NSDivider") {
            auto* line = new QFrame();
            line->setFrameShape(QFrame::HLine);
            line->setFixedHeight(1);
            line->setStyleSheet("background: rgba(128,128,128,0.28); border: none;");
            return line;
        }
        if (cls == "NSSpacer") {
            auto* sp = new QWidget();
            sp->setMinimumHeight(8);
            return sp;
        }
        if (cls == "NSScrollView") {
            auto* sa = new QScrollArea();
            sa->setWidgetResizable(true);
            sa->setFrameShape(QFrame::NoFrame);
            auto* inner = new QWidget();
            inner->setStyleSheet("background: transparent;");
            auto* il = new QVBoxLayout(inner);
            il->setContentsMargins(4, 4, 4, 4);
            il->setSpacing(10);
            for (const QJsonValue& kv : kids) {
                QWidget* kw = buildWidget(kv.toObject());
                if (kw->property("macCenter").toBool()) il->addWidget(kw, 0, Qt::AlignHCenter);
                else il->addWidget(kw);
            }
            il->addStretch(1);
            sa->setWidget(inner);
            new OverlayScrollWatcher(sa);
            return sa;
        }
        if (cls == "NSButton") {
            auto* b = new QPushButton(txt.isEmpty() ? "Button" : txt);
            b->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
            b->setProperty("macCenter", true);
            QString st = node["btn_style"].toString();
            if (st == "primary" || (st.isEmpty() && (txt == "Continue" || txt == "Inspect Binary" || txt == "New Comparison" || txt == "Export Wireframe" || txt == "Apply Settings" || txt == "Run Build" || txt == "Fetch JSON"))) {
                b->setObjectName("primaryBtn");
                b->setStyleSheet(dark_
                    ? "QPushButton { background-color: #0a84ff; border: 1px solid #0a84ff; border-radius: 7px; padding: 5px 15px; color: white; font-size: 12px; font-weight: 600; } QPushButton:hover { background-color: #409cff; }"
                    : "QPushButton { background-color: #007aff; border: 1px solid #007aff; border-radius: 7px; padding: 5px 15px; color: white; font-size: 12px; font-weight: 600; } QPushButton:hover { background-color: #1a88ff; }");
            } else if (st == "destructive") b->setObjectName("destructiveBtn");
            else if (st == "borderless") b->setObjectName("borderlessBtn");
            if (node["disabled"].toBool(false)) b->setEnabled(false);
            connect(b, &QPushButton::clicked, this, [this, b]() {
                QString bTxt = b->text();
                emitLog(QString("NSButton action triggered: [%1]").arg(bTxt));
                QString bLow = bTxt.toLower();
                if (!httpUrl_.isEmpty() && (bLow.contains("fetch") || bLow.contains("request") || bLow.contains("load") || bLow.contains("alamofire"))) {
                    emitLog(QString("Alamofire AF.request('%1') -> sending...").arg(httpUrl_));
                    b->setEnabled(false);
                    QNetworkRequest req{QUrl(httpUrl_)};
                    req.setHeader(QNetworkRequest::UserAgentHeader, "macOS-Runtime-Emulator/1.0");
                    req.setTransferTimeout(5000);
                    QNetworkReply* rep = netMgr_->get(req);
                    connect(rep, &QNetworkReply::finished, this, [this, rep, b]() {
                        if (rep->error() == QNetworkReply::NoError) {
                            int status = rep->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
                            if (status == 0) status = 200;
                            QString body = QString::fromUtf8(rep->readAll().left(4096));
                            emitLog(QString("Alamofire HTTP %1 (%2 bytes)").arg(status).arg(body.size()));
                            for (QTextEdit* te : textViews_) te->setPlainText(body);
                        } else {
                            emitLog(QString("Alamofire error -> %1").arg(rep->errorString()));
                        }
                        b->setEnabled(true);
                        rep->deleteLater();
                    });
                } else if (bLow.contains("popover")) {
                    auto* pop = new QLabel("NSPopover Inspector\nLive macOS Popover Overlay", this, Qt::Popup);
                    pop->setStyleSheet(dark_
                        ? "background:#2a2a2d; color:#f5f5f7; border:1px solid #48484c; border-radius:8px; padding:10px 14px; font-size:12px;"
                        : "background:#ffffff; color:#1d1d1f; border:1px solid #d2d2d7; border-radius:8px; padding:10px 14px; font-size:12px;");
                    pop->move(b->mapToGlobal(QPoint(0, b->height() + 6)));
                    pop->show();
                } else if (bLow.contains("sheet")) {
                    QMessageBox::information(this, "NSSheet", "Presented macOS Sheet (AppKit / SwiftUI .sheet).");
                } else if (bLow.contains("choose binary") || bLow.contains("open panel")) {
                    const QString picked = QFileDialog::getOpenFileName(this, "NSOpenPanel — Choose Binary", QDir::homePath());
                    if (!picked.isEmpty()) emitLog(QString("NSOpenPanel selected -> '%1'").arg(picked));
                } else if (bLow.contains("check for updates")) {
                    QMessageBox::information(this, "Sparkle Updater", "You're up to date!\nmacOS Runtime Emulator is at the latest version.");
                }
            });
            return b;
        }
        if (cls == "NSSegmentedControl") {
            QStringList segs;
            for (const QString& s : txt.split('|')) {
                if (!s.trimmed().isEmpty()) segs << s.trimmed();
            }
            if (segs.isEmpty()) segs << "Overview" << "Telemetry" << "Logs";
            auto* sc = new MacSegmentedControl(segs, dark_);
            sc->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
            sc->setProperty("macCenter", true);
            connect(sc, &MacSegmentedControl::segmentChanged, this, [this](int idx, const QString& lbl) {
                emitLog(QString("NSSegmentedControl -> [%1] '%2'").arg(idx).arg(lbl));
            });
            return sc;
        }
        if (cls == "NSPopUpButton" || cls == "NSComboBox") {
            bool isCombo = (cls == "NSComboBox");
            auto* cb = new MacPopUpButton(dark_, isCombo);
            QStringList opts;
            for (const QJsonValue& ov : node["options"].toArray()) opts << ov.toString();
            if (opts.isEmpty() && !txt.isEmpty()) {
                for (const QString& s : txt.split('|')) {
                    if (!s.trimmed().isEmpty()) opts << s.trimmed();
                }
            }
            if (opts.isEmpty()) opts << "Option 1" << "Option 2" << "macOS 27 (Golden Gate)";
            cb->addItems(opts);
            if (!isCombo) {
                cb->setSizeAdjustPolicy(QComboBox::AdjustToContents);
                cb->setMaximumWidth(320);
                cb->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
                cb->setProperty("macCenter", true);
            } else {
                cb->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
            }
            connect(cb, &QComboBox::currentTextChanged, this, [this, cls](const QString& v) {
                emitLog(QString("%1 selected -> '%2'").arg(cls, v));
            });
            return cb;
        }
        if (cls == "NSStepper") {
            double stepV = node["step"].toDouble(1.0);
            QWidget* spW = nullptr;
            if (std::abs(stepV - std::round(stepV)) > 1e-6) {
                auto* sp = new MacDoubleStepper(dark_);
                sp->setDecimals(2);
                sp->setSingleStep(stepV);
                sp->setRange(node["min_val"].toDouble(0.0), node["max_val"].toDouble(100.0));
                sp->setValue(node["value"].toDouble(node["min_val"].toDouble(0.0)));
                sp->setFixedWidth(100);
                spW = sp;
            } else {
                auto* sp = new MacStepper(dark_);
                sp->setRange(int(node["min_val"].toDouble(0)), int(node["max_val"].toDouble(999)));
                sp->setSingleStep(std::max(1, int(stepV)));
                sp->setValue(int(node["value"].toDouble(node["min_val"].toDouble(0))));
                sp->setFixedWidth(100);
                spW = sp;
            }
            if (!txt.isEmpty()) {
                auto* row = new QWidget();
                auto* rl = new QHBoxLayout(row);
                rl->setContentsMargins(0, 0, 0, 0);
                rl->addWidget(new QLabel(txt));
                rl->addStretch(1);
                rl->addWidget(spW);
                return row;
            }
            return spW;
        }
        if (cls == "NSTableView") {
            QStringList cols;
            for (const QJsonValue& cv : node["columns"].toArray()) cols << cv.toString();
            if (cols.isEmpty()) {
                if (winTitle_.contains("GRDB", Qt::CaseInsensitive) || winTitle_.contains("SQLite", Qt::CaseInsensitive) || winTitle_.contains("Lottie", Qt::CaseInsensitive)) {
                    cols << "ID" << "Package" << "Version";
                } else if (winTitle_.contains("SplitView", Qt::CaseInsensitive) || winTitle_.contains("Golden Gate", Qt::CaseInsensitive)) {
                    cols << "Property" << "Value";
                } else {
                    cols << "Name" << "Type" << "Status";
                }
            }
            QList<QStringList> rows;
            for (const QJsonValue& rv : node["rows"].toArray()) {
                QStringList r;
                for (const QJsonValue& cell : rv.toArray()) r << cell.toString();
                if (!r.isEmpty()) rows << r;
            }
            if (rows.isEmpty()) {
                if (cols == QStringList({"Property", "Value"})) {
                    rows = {{"Titlebar", "Transparent"}, {"Runtime", "Swift 6"}, {"Mach-O", "64-bit"}, {"Constraints", "16 active"}, {"Appearance", "Aqua Light"}};
                } else if (cols == QStringList({"ID", "Package", "Version"})) {
                    rows = {{"1", "Alamofire", "5.9.1"}, {"2", "Kingfisher", "7.11.0"}, {"3", "Lottie", "4.4.3"}, {"4", "GRDB.swift", "6.27.0"}};
                } else if (cols == QStringList({"Symbol", "Arch", "Size", "Status"})) {
                    rows = {{"_swift_allocObject", "arm64", "18 KB", "Active"}, {"_objc_msgSend", "arm64", "12 KB", "Loaded"}, {"_NSApplicationMain", "arm64", "24 KB", "Active"}, {"_mh_execute_header", "universal", "48 KB", "Verified"}, {"_CFRunLoopRun", "x86_64", "96 KB", "Idle"}};
                } else {
                    for (int r = 0; r < 4; ++r) {
                        QStringList row;
                        for (const QString& c : cols) row << QString("%1 #%2").arg(c).arg(r + 1);
                        rows << row;
                    }
                }
            }
            auto* tw = new QTableWidget(rows.size(), cols.size());
            tw->setHorizontalHeaderLabels(cols);
            tw->setShowGrid(false);
            tw->setAlternatingRowColors(true);
            tw->verticalHeader()->setVisible(false);
            tw->verticalHeader()->setDefaultSectionSize(28);
            tw->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
            tw->horizontalHeader()->setHighlightSections(false);
            tw->horizontalHeader()->setSectionsMovable(true);
            tw->horizontalHeader()->setStretchLastSection(true);
            tw->horizontalHeader()->setSectionResizeMode(cols.size() <= 4 ? QHeaderView::Stretch : QHeaderView::Interactive);
            tw->setSortingEnabled(false);
            for (int r = 0; r < rows.size(); ++r) {
                for (int c = 0; c < cols.size(); ++c) {
                    QString val = c < rows[r].size() ? rows[r][c] : "";
                    tw->setItem(r, c, new QTableWidgetItem(val));
                }
            }
            tw->setSortingEnabled(true);
            int tblH = std::min(168, 32 + int(rows.size()) * 27 + 8);
            tw->setMinimumHeight(std::min(140, tblH));
            tw->setMaximumHeight(tblH);
            tables_.append(tw);
            new OverlayScrollWatcher(tw);
            return tw;
        }
        if (cls == "NSGlassEffectView" || cls == "NSVisualEffectView") {
            auto* fr = new QFrame();
            fr->setObjectName("macGlassSidebar");
            fr->setMinimumWidth(180);
            fr->setMaximumWidth(280);
            auto* fl = new QVBoxLayout(fr);
            fl->setContentsMargins(8, 10, 8, 10);
            for (const QJsonValue& kv : kids) {
                QWidget* kw = buildWidget(kv.toObject());
                if (auto* lbl = qobject_cast<QLabel*>(kw)) {
                    lbl->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
                    lbl->setContentsMargins(10, 2, 0, 2);
                }
                if (auto* pb = qobject_cast<QPushButton*>(kw)) {
                    pb->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
                }
                fl->addWidget(kw);
            }
            return fr;
        }
        if (cls.contains("OutlineView")) {
            auto* lw = new QListWidget();
            for (const QJsonValue& kv : kids) {
                QString t = kv.toObject()["text"].toString();
                if (!t.isEmpty()) lw->addItem(t);
            }
            if (lw->count() == 0) lw->addItems({"Overview", "Inspector", "Assets"});
            lw->setCurrentRow(0);
            new OverlayScrollWatcher(lw);
            if (!txt.isEmpty()) {
                auto* wrap = new QWidget();
                auto* wl = new QVBoxLayout(wrap);
                wl->setContentsMargins(0, 0, 0, 0);
                wl->setSpacing(6);
                const QString hdrTxt = (txt.compare("SwiftUI List", Qt::CaseInsensitive) == 0)
                    ? QStringLiteral("WORKSPACE")
                    : txt.toUpper();
                auto* hdr = new QLabel(hdrTxt);
                hdr->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
                hdr->setStyleSheet(QString("font-size: 10px; font-weight: 700; color: %1; padding: 6px 10px 2px 10px;")
                                       .arg(dark_ ? "#8e8e93" : "#6e6e73"));
                wl->addWidget(hdr);
                wl->addWidget(lw, 1);
                return wrap;
            }
            return lw;
        }
        if (cls == "NSSwitch") {
            auto* sw = new MacSwitch(txt.isEmpty() ? "Toggle" : txt, node["checked"].toBool(false), dark_);
            QString sk = node["state_key"].toString();
            connect(sw, &QAbstractButton::toggled, this, [this, sw, sk](bool st) {
                emitLog(QString("NSSwitch [%1] toggled -> %2").arg(sw->text(), st ? "true" : "false"));
                if (!sk.isEmpty()) {
                    stateVars_[sk] = st;
                    refreshStateBindings();
                }
            });
            return sw;
        }
        if (cls == "NSCheckBox") {
            auto* cb = new QCheckBox(txt.isEmpty() ? "Option" : txt);
            cb->setChecked(node["checked"].toBool(false));
            return cb;
        }
        if (cls == "NSRadioButton") {
            auto* rb = new QRadioButton(txt.isEmpty() ? "Choice" : txt);
            rb->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
            return rb;
        }
        if (cls == "NSSlider") {
            auto* sl = new QSlider(Qt::Horizontal);
            sl->setRange(int(node["min_val"].toDouble(0)), int(node["max_val"].toDouble(100)));
            sl->setValue(int(node["value"].toDouble(50)));
            return sl;
        }
        if (cls == "NSProgressIndicator") {
            if (node.contains("value")) {
                auto* pb = new QProgressBar();
                pb->setTextVisible(false);
                pb->setFixedHeight(6);
                double v = node["value"].toDouble(0.5);
                pb->setRange(0, 100);
                pb->setValue(v <= 1.0 ? int(v * 100) : int(v));
                return pb;
            }
            auto* sp = new MacSpinner(24, dark_);
            if (!txt.isEmpty()) {
                auto* row = new QWidget();
                auto* rl = new QHBoxLayout(row);
                rl->setContentsMargins(0, 0, 0, 0);
                rl->setSpacing(8);
                rl->addWidget(sp);
                rl->addWidget(new QLabel(txt));
                rl->addStretch(1);
                return row;
            }
            return sp;
        }
        if (cls == "NSEditableTextField" || cls == "NSSecureTextField" || cls == "NSSearchField") {
            auto* le = new QLineEdit();
            le->setPlaceholderText(txt.isEmpty() ? (cls == "NSSearchField" ? "Search" : "Enter text...") : txt);
            if (cls == "NSSecureTextField") le->setEchoMode(QLineEdit::Password);
            if (cls == "NSSearchField") {
                le->setClearButtonEnabled(true);
                le->setStyleSheet("QLineEdit { border-radius: 10px; padding: 4px 10px; }");
                QPixmap pm(16, 16);
                pm.fill(Qt::transparent);
                QPainter ip(&pm);
                ip.setRenderHint(QPainter::Antialiasing, true);
                ip.setPen(QPen(dark_ ? QColor("#8e8e93") : QColor("#6e6e73"), 1.6));
                ip.drawEllipse(QRectF(2.5, 2.5, 8.0, 8.0));
                ip.drawLine(QPointF(9.5, 9.5), QPointF(13.5, 13.5));
                ip.end();
                le->addAction(QIcon(pm), QLineEdit::LeadingPosition);
                connect(le, &QLineEdit::textChanged, this, [this](const QString& q) {
                    QString ql = q.trimmed().toLower();
                    for (QTableWidget* tbl : tables_) {
                        for (int r = 0; r < tbl->rowCount(); ++r) {
                            bool match = ql.isEmpty();
                            for (int c = 0; !match && c < tbl->columnCount(); ++c) {
                                if (tbl->item(r, c) && tbl->item(r, c)->text().toLower().contains(ql)) match = true;
                            }
                            tbl->setRowHidden(r, !match);
                        }
                    }
                });
            }
            return le;
        }
        if (cls == "NSTextView") {
            auto* te = new QTextEdit();
            te->setPlaceholderText(txt.isEmpty() ? "Multiline editor..." : txt);
            textViews_.append(te);
            new OverlayScrollWatcher(te);
            return te;
        }
        if (cls == "MarkdownView") {
            auto* tb = new QTextBrowser();
            tb->setOpenExternalLinks(true);
            tb->setMarkdown(txt.isEmpty() ? "# MarkdownUI\nRendered natively." : txt);
            tb->setMaximumHeight(110);
            tb->setStyleSheet(dark_
                ? "QTextBrowser { background: rgba(255,255,255,0.04); color: #e5e9f0; border: 1px solid rgba(255,255,255,0.12); border-radius: 8px; padding: 8px; }"
                : "QTextBrowser { background: #ffffff; color: #1d1d1f; border: 1px solid rgba(0,0,0,0.09); border-radius: 8px; padding: 8px; }");
            return tb;
        }
        if (cls == "MacAsyncImageView") {
            auto* lbl = new QLabel(txt.isEmpty() ? "KFImage" : "Loading image...");
            lbl->setAlignment(Qt::AlignCenter);
            lbl->setFixedSize(96, 96);
            lbl->setProperty("macCenter", true);
            lbl->setStyleSheet(dark_
                ? "QLabel { background: rgba(255,255,255,0.06); border: 1px solid rgba(255,255,255,0.14); border-radius: 12px; color: #8e8e93; font-size: 11px; }"
                : "QLabel { background: #ffffff; border: 1px solid rgba(0,0,0,0.12); border-radius: 12px; color: #8e8e93; font-size: 11px; }");
            if (txt.startsWith("http") && netMgr_) {
                QNetworkRequest req{QUrl(txt)};
                req.setTransferTimeout(4000);
                QNetworkReply* rep = netMgr_->get(req);
                connect(rep, &QNetworkReply::finished, lbl, [this, rep, lbl, txt]() {
                    if (rep->error() == QNetworkReply::NoError) {
                        QPixmap pm;
                        if (pm.loadFromData(rep->readAll())) {
                            QPixmap scaled = pm.scaled(94, 94, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
                            QPixmap rounded(94, 94);
                            rounded.fill(Qt::transparent);
                            QPainter rp(&rounded);
                            rp.setRenderHint(QPainter::Antialiasing, true);
                            QPainterPath clip;
                            clip.addRoundedRect(0, 0, 94, 94, 11, 11);
                            rp.setClipPath(clip);
                            rp.drawPixmap((94 - scaled.width()) / 2, (94 - scaled.height()) / 2, scaled);
                            rp.end();
                            lbl->setPixmap(rounded);
                            emitLog(QString("KFImage loaded -> %1").arg(txt));
                            rep->deleteLater();
                            return;
                        }
                    }
                    lbl->setText("Cached Icon");
                    rep->deleteLater();
                });
            }
            return lbl;
        }
        if (cls == "NSTabView") {
            auto* tw = new QTabWidget();
            int i = 1;
            for (const QJsonValue& kv : kids) {
                QJsonObject ko = kv.toObject();
                QWidget* page = buildWidget(ko);
                tw->addTab(page, ko["tab_title"].toString(QString("Tab %1").arg(i++)));
            }
            return tw;
        }
        if (cls == "NSDatePicker") {
            auto* de = new QDateTimeEdit(QDateTime::currentDateTime());
            de->setObjectName("macDatePicker");
            de->setCalendarPopup(true);
            de->setDisplayFormat("M/d/yy h:mm AP");
            de->setCalendarWidget(new MacCalendar(dark_));
            de->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
            connect(de, &QDateTimeEdit::dateTimeChanged, this, [this](const QDateTime& d) {
                emitLog(QString("NSDatePicker -> %1").arg(d.toString(Qt::ISODate)));
            });
            if (!txt.isEmpty()) {
                auto* row = new QWidget();
                auto* rl = new QHBoxLayout(row);
                rl->setContentsMargins(0, 0, 0, 0);
                rl->addWidget(new QLabel(txt));
                rl->addStretch(1);
                rl->addWidget(de);
                return row;
            }
            de->setProperty("macCenter", true);
            return de;
        }
        if (cls == "NSColorWell") {
            auto* cw = new QPushButton();
            cw->setFixedSize(46, 26);
            auto* col = new QColor(node["color"].toString("#0a84ff"));
            if (!col->isValid()) *col = QColor("#0a84ff");
            auto applySwatch = [cw, col]() {
                cw->setStyleSheet(QString(
                    "QPushButton { background: %1; border: 2px solid rgba(128,128,128,0.35); border-radius: 6px; padding: 0; }"
                    "QPushButton:hover { border-color: #007aff; }").arg(col->name()));
            };
            applySwatch();
            connect(cw, &QPushButton::clicked, this, [this, cw, col, applySwatch, txt]() {
                MacColorPanel dlg(*col, txt.isEmpty() ? "Colors" : txt, dark_, this);
                if (dlg.exec() == QDialog::Accepted) {
                    *col = dlg.selectedColor();
                    applySwatch();
                    emitLog(QString("NSColorWell -> %1").arg(col->name()));
                }
            });
            connect(cw, &QObject::destroyed, [col]() { delete col; });
            if (!txt.isEmpty()) {
                auto* row = new QWidget();
                auto* rl = new QHBoxLayout(row);
                rl->setContentsMargins(0, 0, 0, 0);
                rl->addWidget(new QLabel(txt));
                rl->addStretch(1);
                rl->addWidget(cw);
                return row;
            }
            cw->setProperty("macCenter", true);
            return cw;
        }
        if (cls == "MacChartView" || cls == "Chart") {
            QVector<QPair<QString, double>> bars;
            for (const QJsonValue& cv : node["chart_bars"].toArray()) {
                QJsonArray ca = cv.toArray();
                if (ca.size() >= 2) bars.append({ca[0].toString("Item"), ca[1].toDouble(0.0)});
            }
            if (bars.isEmpty()) {
                for (const QJsonValue& bv : node["bars"].toArray()) {
                    QJsonObject bo = bv.toObject();
                    bars.append({bo["label"].toString("Item"), bo["value"].toDouble(50.0)});
                }
            }
            if (bars.isEmpty()) {
                bars = {{"SwiftUI", 88.0}, {"AppKit", 74.0}, {"Metal", 95.0}, {"Qt6 C++", 92.0}};
            }
            return new MacChartView(bars, dark_);
        }
        if (cls == "MacLottieView" || cls == "LottieView") {
            auto* lt = new MacLottieView(txt.isEmpty() ? "pulse" : txt, dark_);
            lt->setProperty("macCenter", true);
            return lt;
        }
        if (cls == "NSLevelIndicator") {
            auto* li = new MacLevelIndicator(int(node["value"].toDouble(3)), int(node["max_val"].toDouble(5)), dark_);
            li->setProperty("macCenter", true);
            connect(li, &MacLevelIndicator::levelChanged, this, [this](int v) {
                emitLog(QString("NSLevelIndicator -> %1").arg(v));
            });
            return li;
        }
        if (cls == "NSPathControl") {
            auto* pc = new MacPathControl(txt.isEmpty() ? "/Users/Sam/Projects/MacOS" : txt, dark_);
            connect(pc, &MacPathControl::segmentClicked, this, [this](const QString& seg) {
                emitLog(QString("NSPathControl clicked -> '%1'").arg(seg));
            });
            return pc;
        }
        if (cls == "NSTokenField") {
            QStringList toks;
            for (const QJsonValue& tv : node["tokens"].toArray()) toks << tv.toString();
            if (toks.isEmpty() && !txt.isEmpty()) {
                for (const QString& s : txt.split(',')) {
                    if (!s.trimmed().isEmpty()) toks << s.trimmed();
                }
            }
            if (toks.isEmpty()) toks << "macOS" << "SwiftUI" << "Qt6";
            auto* tf = new MacTokenField(toks, dark_);
            connect(tf, &MacTokenField::tokensChanged, this, [this](const QStringList& cur) {
                emitLog(QString("NSTokenField -> [%1]").arg(cur.join(", ")));
            });
            return tf;
        }
        if (cls == "NSImageView") {
            const QString symCheck = txt.startsWith("sf:") ? txt.mid(3) : txt;
            if (symCheck == "NSApplicationIcon" || symCheck == "prism.fill") {
                auto* iconLbl = new QLabel();
                iconLbl->setAlignment(Qt::AlignCenter);
                iconLbl->setFixedSize(64, 64);
                iconLbl->setProperty("macCenter", true);
                QPixmap pm(64, 64);
                pm.fill(Qt::transparent);
                QPainter ip(&pm);
                ip.setRenderHint(QPainter::Antialiasing, true);
                QPainterPath prism;
                prism.moveTo(32, 3);
                prism.quadTo(60, 25, 57, 52);
                prism.quadTo(32, 62, 7, 52);
                prism.quadTo(4, 25, 32, 3);
                QLinearGradient gr(10, 8, 54, 54);
                gr.setColorAt(0.0, QColor("#38bdf8"));
                gr.setColorAt(0.5, QColor("#3b82f6"));
                gr.setColorAt(1.0, QColor("#8b5cf6"));
                ip.setBrush(gr);
                ip.setPen(Qt::NoPen);
                ip.drawPath(prism);
                ip.end();
                iconLbl->setPixmap(pm);
                return iconLbl;
            }
            bool isSf = node["is_sf_symbol"].toBool(false) || txt.startsWith("sf:");
            QString symName = txt.startsWith("sf:") ? txt.mid(3) : txt;
            auto* card = new QLabel(isSf ? QString("✦ %1").arg(symName.isEmpty() ? "star.fill" : symName)
                                         : (txt.isEmpty() ? "Image" : txt));
            card->setAlignment(Qt::AlignCenter);
            card->setProperty("macCenter", true);
            card->setStyleSheet(dark_
                ? "QLabel { background: rgba(255,255,255,0.08); border: 1px solid rgba(255,255,255,0.14); border-radius: 10px; padding: 8px 14px; color: #0a84ff; font-weight: 600; font-size: 13px; }"
                : "QLabel { background: rgba(0,122,255,0.08); border: 1px solid rgba(0,122,255,0.22); border-radius: 10px; padding: 8px 14px; color: #007aff; font-weight: 600; font-size: 13px; }");
            return card;
        }
        if (cls == "NSZStackView") {
            auto* zb = new QFrame();
            auto* gl = new QGridLayout(zb);
            QString za = node["z_align"].toString("center").toLower();
            Qt::Alignment align = Qt::AlignCenter;
            if (za == "top") align = Qt::AlignTop | Qt::AlignHCenter;
            else if (za == "bottom") align = Qt::AlignBottom | Qt::AlignHCenter;
            else if (za == "leading") align = Qt::AlignLeft | Qt::AlignVCenter;
            else if (za == "trailing") align = Qt::AlignRight | Qt::AlignVCenter;
            else if (za == "topleading") align = Qt::AlignTop | Qt::AlignLeft;
            else if (za == "toptrailing") align = Qt::AlignTop | Qt::AlignRight;
            else if (za == "bottomleading") align = Qt::AlignBottom | Qt::AlignLeft;
            else if (za == "bottomtrailing") align = Qt::AlignBottom | Qt::AlignRight;
            for (const QJsonValue& kv : kids) gl->addWidget(buildWidget(kv.toObject()), 0, 0, align);
            return zb;
        }
        if (cls.contains("TextField")) {
            auto* lbl = new QLabel(txt);
            lbl->setWordWrap(true);
            lbl->setAlignment(Qt::AlignCenter);
            lbl->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);
            QFont f = lbl->font();
            double fsz = node["font_size"].toDouble(0.0);
            if (fsz > 0.0) f.setPointSizeF(fsz * 0.85);
            if (node["is_bold"].toBool(false)) f.setBold(true);
            lbl->setFont(f);
            return lbl;
        }

        auto* box = new QFrame();
        if (node["stack_orient"].toInt(1) == 0) {
            auto* hl = new QHBoxLayout(box);
            hl->setSpacing(12);
            bool allCompact = !kids.isEmpty();
            for (const QJsonValue& kv : kids) {
                QString kc = kv.toObject()["class"].toString();
                if (kc != "NSButton" && kc != "NSSegmentedControl" && kc != "MacLottieView" && kc != "LottieView" && kc != "MacAsyncImageView" && kc != "NSImageView" && kc != "NSLevelIndicator") {
                    allCompact = false;
                    break;
                }
            }
            if (allCompact) hl->addStretch(1);
            for (const QJsonValue& kv : kids) hl->addWidget(buildWidget(kv.toObject()));
            if (allCompact) hl->addStretch(1);
        } else {
            auto* vl = new QVBoxLayout(box);
            vl->setSpacing(10);
            bool hasExp = false;
            for (const QJsonValue& kv : kids) {
                QString kc = kv.toObject()["class"].toString();
                if (kc.contains("SplitView") || kc == "NSTableView" || kc == "NSTextView" || kc == "NSScrollView" || kc == "NSTabView") {
                    hasExp = true;
                }
            }
            if (!hasExp) vl->addStretch(1);
            for (const QJsonValue& kv : kids) {
                QWidget* kw = buildWidget(kv.toObject());
                if (kw->property("macCenter").toBool()) vl->addWidget(kw, 0, Qt::AlignHCenter);
                else vl->addWidget(kw);
            }
            if (!hasExp) vl->addStretch(1);
        }
        return box;
    }

    struct StateBinding {
        QWidget* widget;
        QString key;
        bool negated;
    };
    bool dark_ = false, dragging_ = false, appNap_ = false, appNapDeep_ = false, wasActivated_ = false;
    QPoint dragPos_;
    QFrame* shell_ = nullptr;
    TrafficLightGroup* trafficLights_ = nullptr;
    XcodeConsoleWindow* console_ = nullptr;
    QMap<QString, bool> stateVars_;
    QList<StateBinding> stateBindings_;
    QList<QTableWidget*> tables_;
    QList<QTextEdit*> textViews_;
    QNetworkAccessManager* netMgr_ = nullptr;
    QString httpUrl_, winTitle_;
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    QCommandLineParser parser;
    parser.addPositionalArgument("source", "Path to .swift, .m, or .json file");
    QCommandLineOption pngOpt("png", "Render headless PNG", "out");
    QCommandLineOption themeOpt("theme", "Theme light|dark|auto", "theme", "light");
    parser.addOption(pngOpt);
    parser.addOption(themeOpt);
    parser.process(app);

    QStringList pos = parser.positionalArguments();
    if (pos.isEmpty()) return 2;
    QString srcPath = pos.first();

    QByteArray jsonBytes;
    if (srcPath.endsWith(".json", Qt::CaseInsensitive)) {
        QFile f(srcPath);
        if (!f.open(QIODevice::ReadOnly)) return 3;
        jsonBytes = f.readAll();
    } else {
        QProcess proc;
        proc.start("/usr/bin/python3", {"/home/fbetancourt/Gemini/macos-wireframe-lab/previewer/swift_objc_parser.py", srcPath, "--json"});
        if (!proc.waitForFinished(10000) || proc.exitCode() != 0) return 4;
        jsonBytes = proc.readAllStandardOutput();
    }

    QJsonDocument doc = QJsonDocument::fromJson(jsonBytes);
    QJsonArray roots = doc.object()["roots"].toArray();
    if (roots.isEmpty()) return 5;
    QJsonObject rootNode = roots.first().toObject();
    bool dark = parser.value(themeOpt).toLower() == "dark";
    bool isObjc = srcPath.endsWith(".m") || srcPath.endsWith(".mm");

    QString outPng = parser.value(pngOpt);
    XcodeConsoleWindow* console = outPng.isEmpty()
        ? new XcodeConsoleWindow(QFileInfo(srcPath).completeBaseName(), QFileInfo(srcPath).fileName(), isObjc ? "NSLog" : "OSLog", dark)
        : nullptr;

    auto* win = new RuntimeMacWindowCpp(rootNode, srcPath, dark, console);
    if (!outPng.isEmpty()) {
        win->show();
        app.processEvents();
        QSize sh = win->sizeHint();
        win->resize(std::max(win->width(), sh.width() + 6), std::max(win->height(), sh.height() + 6));
        app.processEvents();
        bool ok = win->grab().save(outPng);
        win->close();
        win->deleteLater();
        return ok ? 0 : 1;
    }

    if (console) console->show();
    win->show();
    app.processEvents();
    QSize sh = win->sizeHint();
    win->resize(std::max(win->width(), sh.width() + 6), std::max(win->height(), sh.height() + 6));
    win->raise();
    win->activateWindow();
    return app.exec();
}
