#include "MacOSShim.h"
#include "MacChrome.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDateTimeEdit>
#include <QDialog>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDir>
#include <QDoubleSpinBox>
#include <QElapsedTimer>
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
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QTest>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPointer>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QScreen>
#include <QScrollArea>
#include <QShortcut>
#include <QSignalBlocker>
#include <QSlider>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <QWidgetAction>
#include <QWindow>
#include <algorithm>
#include <memory>
#include <vector>

static bool isAppUtilityWindowActive();
static void syncAppWindowsActivation();

namespace {

static QString buildAppKitStyleSheet(bool dark, bool active = true) {
    if (dark) {
        QString selBg = active ? "#0a84ff" : "#3a3a3c";
        QString selFg = active ? "#ffffff" : "#d1d1d6";
        QString tbarBg = active ? "rgba(255,255,255,0.035)" : "rgba(255,255,255,0.015)";
        QString shellBdr = active ? "rgba(255,255,255,0.18)" : "rgba(255,255,255,0.09)";
        return QString(
            "QFrame#macRuntimeShell { background: #1c1c1e; border: 1px solid %1; border-radius: 12px; }"
            "QFrame#macTitlebar { background: %2; border-top-left-radius: 12px; border-top-right-radius: 12px; }"
            "QFrame#macGlassSidebar { background: rgba(255,255,255,0.06); border: 1px solid rgba(255,255,255,0.12); border-radius: 12px; }"
            "QFrame#macContentCard { background: rgba(255,255,255,0.025); border: 1px solid rgba(255,255,255,0.09); border-radius: 12px; }"
            "QListWidget { background: transparent; border: none; color: #dce2ee; font-size: 13px; outline: none; }"
            "QListWidget::item { padding: 7px 10px; border: none; }"
            "QListWidget::item:selected { background: %3; color: %4; font-weight: 600; border: none; }"
            "QPushButton { background: rgba(255,255,255,0.12); border: 1px solid rgba(255,255,255,0.18); border-radius: 7px; padding: 5px 15px; color: #f5f7fa; font-size: 12px; font-weight: 500; }"
            "QPushButton:hover { background: rgba(255,255,255,0.18); border-color: #0a84ff; }"
            "QPushButton#primaryBtn { background-color: %3; border: 1px solid %3; color: %4; font-weight: 600; }"
            "QPushButton#primaryBtn:hover { background-color: #409cff; }"
            "QPushButton#destructiveBtn { background-color: #ff453a; border: none; color: white; font-weight: 600; }"
            "QPushButton#borderlessBtn { background: transparent; border: none; color: #0a84ff; font-weight: 500; padding: 5px 10px; }"
            "QPushButton:disabled { color: #7a808c; background: rgba(255,255,255,0.05); border-color: rgba(255,255,255,0.08); }"
            "QLineEdit, QTextEdit, QDoubleSpinBox, QDateTimeEdit { background: rgba(255,255,255,0.07); border: 1px solid rgba(255,255,255,0.16); border-radius: 8px; padding: 5px 10px; color: #f0f3f8; font-size: 12px; }"
            "QComboBox#macPopupButton { background: rgba(255,255,255,0.07); border: 1px solid rgba(255,255,255,0.18); border-radius: 6px; padding: 3px 26px 3px 9px; color: #f5f5f7; font-size: 12px; }"
            "QCheckBox, QRadioButton { color: #e5e9f0; font-size: 12px; spacing: 8px; }"
            "QGroupBox { border: 1px solid rgba(255,255,255,0.12); border-radius: 10px; margin-top: 14px; padding-top: 10px; color: #9ea8ba; font-size: 11px; font-weight: 600; }"
            "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 6px; }"
            "QTabWidget::tab-bar { alignment: center; }"
            "QTabWidget::pane { background: #1c1c1e; border: 1px solid rgba(255,255,255,0.10); border-radius: 10px; padding: 10px; margin-top: 4px; }"
            "QTabBar::tab { background: transparent; color: #9ea8ba; padding: 5px 14px; border-radius: 7px; margin: 0 2px; font-size: 12px; }"
            "QTabBar::tab:selected { background: rgba(255,255,255,0.16); color: #f5f7fa; font-weight: 600; }"
            "QProgressBar { background: rgba(255,255,255,0.14); border: none; border-radius: 3px; min-height: 6px; max-height: 6px; }"
            "QProgressBar::chunk { background: #0a84ff; border-radius: 3px; }"
            "QSlider::groove:horizontal { background: rgba(255,255,255,0.16); height: 4px; border-radius: 2px; }"
            "QSlider::sub-page:horizontal { background: #0a84ff; height: 4px; border-radius: 2px; }"
            "QSlider::handle:horizontal { background: #ffffff; width: 16px; height: 16px; margin: -6px 0; border-radius: 8px; }"
            "QHeaderView::section { background: rgba(255,255,255,0.04); color: #9ea8ba; border: none; border-right: 1px solid rgba(255,255,255,0.08); border-bottom: 1px solid rgba(255,255,255,0.10); padding: 4px 10px; font-size: 11px; font-weight: 600; }"
            "QTableWidget { background: transparent; border: 1px solid rgba(255,255,255,0.10); border-radius: 8px; color: #e5e9f0; font-size: 12px; alternate-background-color: rgba(255,255,255,0.03); }"
            "QTableWidget::item:selected { background: %3; color: %4; }"
            "QLabel { color: #f0f3f8; background: transparent; }"
        ).arg(shellBdr, tbarBg, selBg, selFg);
    }
    QString selBg = active ? "#007aff" : "#dcdce0";
    QString selFg = active ? "#ffffff" : "#3a3a3c";
    QString tbarBg = active ? "rgba(0,0,0,0.035)" : "rgba(0,0,0,0.012)";
    QString shellBdr = active ? "rgba(0,0,0,0.16)" : "rgba(0,0,0,0.09)";
    return QString(
        "QFrame#macRuntimeShell { background: #f2f2f7; border: 1px solid %1; border-radius: 12px; }"
        "QFrame#macTitlebar { background: %2; border-top-left-radius: 12px; border-top-right-radius: 12px; }"
        "QFrame#macGlassSidebar { background: rgba(255,255,255,0.72); border: 1px solid rgba(0,0,0,0.08); border-radius: 12px; }"
        "QFrame#macContentCard { background: #ffffff; border: 1px solid rgba(0,0,0,0.08); border-radius: 12px; }"
        "QListWidget { background: transparent; border: none; color: #1d1d1f; font-size: 13px; outline: none; }"
        "QListWidget::item { padding: 7px 10px; border: none; }"
        "QListWidget::item:selected { background: %3; color: %4; font-weight: 600; border: none; }"
        "QPushButton { background: #ffffff; border: 1px solid rgba(0,0,0,0.14); border-radius: 7px; padding: 5px 15px; color: #1d1d1f; font-size: 12px; font-weight: 500; }"
        "QPushButton:hover { background: #f0f0f5; border-color: #007aff; }"
        "QPushButton#primaryBtn { background-color: %3; border: 1px solid %3; color: %4; font-weight: 600; }"
        "QPushButton#primaryBtn:hover { background-color: #1a88ff; }"
        "QPushButton#destructiveBtn { background-color: #ff3b30; border: none; color: white; font-weight: 600; }"
        "QPushButton#borderlessBtn { background: transparent; border: none; color: #007aff; font-weight: 500; padding: 5px 10px; }"
        "QPushButton:disabled { color: #aeaeb2; background: rgba(0,0,0,0.04); border-color: rgba(0,0,0,0.08); }"
        "QLineEdit, QTextEdit, QDoubleSpinBox, QDateTimeEdit { background: #ffffff; border: 1px solid rgba(0,0,0,0.16); border-radius: 8px; padding: 5px 10px; color: #1d1d1f; font-size: 12px; }"
        "QComboBox#macPopupButton { background: #ffffff; border: 1px solid rgba(0,0,0,0.16); border-radius: 6px; padding: 3px 26px 3px 9px; color: #1d1d1f; font-size: 12px; }"
        "QCheckBox, QRadioButton { color: #1d1d1f; font-size: 12px; spacing: 8px; }"
        "QGroupBox { border: 1px solid rgba(0,0,0,0.12); border-radius: 10px; margin-top: 14px; padding-top: 10px; color: #6e6e73; font-size: 11px; font-weight: 600; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 6px; }"
        "QTabWidget::tab-bar { alignment: center; }"
        "QTabWidget::pane { background: rgba(255,255,255,0.55); border: 1px solid rgba(0,0,0,0.09); border-radius: 10px; padding: 10px; margin-top: 4px; }"
        "QTabBar::tab { background: transparent; color: #6e6e73; padding: 5px 14px; border-radius: 7px; margin: 0 2px; font-size: 12px; }"
        "QTabBar::tab:selected { background: #ffffff; color: #1d1d1f; border: 1px solid rgba(0,0,0,0.08); font-weight: 600; }"
        "QProgressBar { background: rgba(0,0,0,0.12); border: none; border-radius: 3px; min-height: 6px; max-height: 6px; }"
        "QProgressBar::chunk { background: #007aff; border-radius: 3px; }"
        "QSlider::groove:horizontal { background: rgba(0,0,0,0.14); height: 4px; border-radius: 2px; }"
        "QSlider::sub-page:horizontal { background: #007aff; height: 4px; border-radius: 2px; }"
        "QSlider::handle:horizontal { background: #ffffff; border: 1px solid rgba(0,0,0,0.22); width: 16px; height: 16px; margin: -6px 0; border-radius: 8px; }"
        "QHeaderView::section { background: #f7f7f9; color: #6e6e73; border: none; border-right: 1px solid rgba(0,0,0,0.07); border-bottom: 1px solid rgba(0,0,0,0.10); padding: 4px 10px; font-size: 11px; font-weight: 600; }"
        "QTableWidget { background: #ffffff; border: 1px solid rgba(0,0,0,0.10); border-radius: 8px; color: #1d1d1f; font-size: 12px; alternate-background-color: #fafafa; }"
        "QTableWidget::item:selected { background: %3; color: %4; }"
        "QLabel { color: #1d1d1f; background: transparent; }"
    ).arg(shellBdr, tbarBg, selBg, selFg);
}

struct ShimMenuItem {
    quint64 id = 0;
    QString title;
    QString keyEquiv;
    bool separator = false;
    bool enabled = true;
    int toggleType = 0; // 0=none, 1=checkmark, 2=radio
    bool toggleState = false;
    MacCallback cb = nullptr;
    void* userData = nullptr;
    struct ShimMenu* submenu = nullptr;
};

struct ShimMenu {
    QString title;
    std::vector<ShimMenuItem> items;
};

struct MenuActionEntry {
    MacCallback cb = nullptr;
    void* userData = nullptr;
    bool enabled = true;
};

static quint64 g_nextMenuItemId = 1;
static quint64 g_menuGeneration = 0;
static QHash<quint64, MenuActionEntry> g_activeMenuActions;

static QString formatMacShortcut(const QString& ke) {
    if (ke.isEmpty()) return QString();
    if (ke.contains('+')) return ke;
    if (ke.size() == 1) {
        QChar ch = ke[0];
        if (ch.isUpper()) return QString("Ctrl+Shift+%1").arg(ch);
        return QString("Ctrl+%1").arg(ch.toUpper());
    }
    return ke;
}

static QJsonArray serializeMenuItems(ShimMenu* sm, bool parentEnabled = true) {
    QJsonArray arr;
    if (!sm) return arr;
    for (int i = 0; i < int(sm->items.size()); ++i) {
        auto& it = sm->items[i];
        if (it.id == 0) it.id = g_nextMenuItemId++;
        QJsonObject obj;
        obj["id"] = qint64(it.id);
        if (it.separator) {
            obj["separator"] = true;
        } else if (it.submenu) {
            bool effEnabled = parentEnabled && it.enabled;
            obj["title"] = it.submenu->title;
            obj["enabled"] = effEnabled;
            obj["items"] = serializeMenuItems(it.submenu, effEnabled);
        } else {
            bool effEnabled = parentEnabled && it.enabled && (it.cb != nullptr);
            obj["title"] = it.title;
            obj["enabled"] = effEnabled;
            if (it.toggleType == 1) {
                obj["toggleType"] = "checkmark";
                obj["toggleState"] = it.toggleState;
                obj["checked"] = it.toggleState;
            } else if (it.toggleType == 2) {
                obj["toggleType"] = "radio";
                obj["toggleState"] = it.toggleState;
                obj["checked"] = it.toggleState;
            }
            QString sc = formatMacShortcut(it.keyEquiv);
            if (!sc.isEmpty()) obj["shortcut"] = sc;
            g_activeMenuActions.insert(it.id, MenuActionEntry{it.cb, it.userData, effEnabled});
        }
        arr.append(obj);
    }
    return arr;
}

static void clearGlobalMenuDBus() {
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected() || !bus.interface() || !bus.interface()->isServiceRegistered("org.macos.GlobalMenu")) return;
    QDBusInterface iface("org.macos.GlobalMenu", "/org/macos/GlobalMenu", "org.macos.GlobalMenu", bus);
    if (iface.isValid()) {
        iface.call(QDBus::NoBlock, "ClearMenu", QString::number(QCoreApplication::applicationPid()));
    }
}

class GlobalMenuListener : public QObject {
    Q_OBJECT
public:
    explicit GlobalMenuListener(ShimMenu* menu, QObject* parent = nullptr)
        : QObject(parent), menu_(menu) {
        QDBusConnection::sessionBus().connect(
            "org.macos.GlobalMenu",
            "/org/macos/GlobalMenu",
            "org.macos.GlobalMenu",
            "ActionTriggered",
            this,
            SLOT(onActionTriggered(QString))
        );
    }
    void setMenu(ShimMenu* menu) { menu_ = menu; }

public slots:
    void onActionTriggered(const QString& actionId) {
        if (!menu_) return;
        QStringList parts = actionId.split(':');
        if (parts.size() < 3) return;
        bool okPid = false;
        qint64 targetPid = parts[0].toLongLong(&okPid);
        if (!okPid || targetPid != QCoreApplication::applicationPid()) return;

        // New generation-scoped format: "pid:gen:itemId"
        if (parts.size() == 3 && parts[1].startsWith('g')) {
            bool okGen = false;
            quint64 gen = parts[1].mid(1).toULongLong(&okGen);
            bool okId = false;
            quint64 itemId = parts[2].toULongLong(&okId);
            if (!okGen || !okId || gen != g_menuGeneration) return;
            auto entry = g_activeMenuActions.value(itemId);
            if (entry.enabled && entry.cb) {
                entry.cb(entry.userData);
            }
            return;
        }

        // Legacy index-path fallback
        ShimMenu* cur = menu_;
        for (int p = 1; p < parts.size(); ++p) {
            bool okIdx = false;
            int idx = parts[p].toInt(&okIdx);
            if (!okIdx || !cur || idx < 0 || idx >= int(cur->items.size())) return;
            const auto& it = cur->items[idx];
            if (p == parts.size() - 1) {
                if (it.enabled && it.cb) it.cb(it.userData);
                return;
            }
            cur = it.submenu;
        }
    }

private:
    ShimMenu* menu_ = nullptr;
};

static GlobalMenuListener* g_menuListener = nullptr;

static bool publishGlobalMenuDBus(const QString& appName, ShimMenu* menu) {
    if (!menu) return false;
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected() || !bus.interface() || !bus.interface()->isServiceRegistered("org.macos.GlobalMenu")) return false;
    QDBusInterface iface("org.macos.GlobalMenu", "/org/macos/GlobalMenu", "org.macos.GlobalMenu", bus);
    if (!iface.isValid()) return false;
    if (!g_menuListener) {
        g_menuListener = new GlobalMenuListener(menu, qApp);
    } else {
        g_menuListener->setMenu(menu);
    }
    g_activeMenuActions.clear();
    ++g_menuGeneration;
    QJsonObject payload;
    payload["pid"] = QCoreApplication::applicationPid();
    payload["gen"] = qint64(g_menuGeneration);
    payload["app"] = appName;
    payload["menus"] = serializeMenuItems(menu, true);
    iface.call(QDBus::NoBlock, "SetMenu", QString::fromUtf8(QJsonDocument(payload).toJson(QJsonDocument::Compact)));
    return true;
}

static ShimMenu* getActiveMainMenu();

static QMenu* buildQMenu(ShimMenu* sm, QWidget* parent) {
    if (!sm) return nullptr;
    auto* m = new QMenu(sm->title, parent);
    for (const auto& it : sm->items) {
        if (it.separator) {
            m->addSeparator();
        } else if (it.submenu) {
            m->addMenu(buildQMenu(it.submenu, m));
        } else {
            QAction* act = m->addAction(it.title);
            act->setEnabled(it.enabled);
            if (it.toggleType != 0) {
                act->setCheckable(true);
                act->setChecked(it.toggleState != 0);
            }
            QString sc = formatMacShortcut(it.keyEquiv);
            if (!sc.isEmpty()) {
                act->setShortcut(QKeySequence(sc));
            }
            if (it.cb) {
                MacCallback cb = it.cb;
                void* ud = it.userData;
                QObject::connect(act, &QAction::triggered, parent, [cb, ud]() { cb(ud); });
            }
        }
    }
    return m;
}

class ShimWindow : public QWidget {
public:
    ShimWindow(const QString& title, int w, int h, bool dark)
        : QWidget(nullptr), title_(title), dark_(dark) {
        setWindowTitle(title);
        setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
        setAttribute(Qt::WA_TranslucentBackground, true);
        setAttribute(Qt::WA_DeleteOnClose, true);
        setMinimumSize(360, 240);
        resize(w, h);

        outer_ = new QVBoxLayout(this);
        outer_->setContentsMargins(10, 10, 10, 10);

        shell_ = new QFrame(this);
        shell_->setObjectName("macRuntimeShell");
        shadow_ = new QGraphicsDropShadowEffect(shell_);
        shadow_->setBlurRadius(16);
        shadow_->setOffset(0, 2);
        shadow_->setColor(QColor(0, 0, 0, 55));
        shell_->setGraphicsEffect(shadow_);

        shellLayout_ = new QVBoxLayout(shell_);
        shellLayout_->setContentsMargins(0, 0, 0, 0);
        shellLayout_->setSpacing(0);

        auto* tbar = new QFrame();
        tbar->setObjectName("macTitlebar");
        tbar->setFixedHeight(36);
        auto* tbLay = new QHBoxLayout(tbar);
        tbLay->setContentsMargins(14, 0, 14, 0);

        traffic_ = new TrafficLightGroup(this, tbar);
        traffic_->setDarkMode(dark_);

        titleLbl_ = new QLabel(title);
        titleLbl_->setAlignment(Qt::AlignCenter);
        titleLbl_->setStyleSheet(QString("font-weight: 600; font-size: 12px; color: %1; background: transparent;")
                                     .arg(dark_ ? "#e5e9f0" : "#1d1d1f"));

        tbLay->addWidget(traffic_);
        tbLay->addWidget(titleLbl_, 1);
        tbLay->addSpacing(56);
        titleLbl_->setAttribute(Qt::WA_TransparentForMouseEvents, true);
        tbar->installEventFilter(this);
        tbar->setMouseTracking(true);

        shellLayout_->addWidget(tbar);

        contentHost_ = new QWidget(shell_);
        contentHost_->setProperty("macWindowContentHost", true);
        contentLayout_ = new QVBoxLayout(contentHost_);
        contentLayout_->setContentsMargins(12, 12, 12, 12);
        contentLayout_->setSpacing(0);
        shellLayout_->addWidget(contentHost_, 1);

        outer_->addWidget(shell_);
        shell_->setStyleSheet(buildAppKitStyleSheet(dark_));
        setMouseTracking(true);
        setAttribute(Qt::WA_Hover, true);
        shell_->setMouseTracking(true);
        shell_->setCursor(Qt::ArrowCursor);

        auto focusMenuFn = [this]() {
            QDBusConnection bus = QDBusConnection::sessionBus();
            if (bus.isConnected() && bus.interface() && bus.interface()->isServiceRegistered("org.macos.GlobalMenu")) {
                QDBusInterface iface("org.macos.GlobalMenu", "/org/macos/GlobalMenu", "org.macos.GlobalMenu", bus);
                if (iface.isValid()) {
                    iface.call(QDBus::NoBlock, "FocusMenu", 0);
                    return;
                }
            }
            if (menuBar_ && !menuBar_->actions().isEmpty()) {
                menuBar_->setFocus();
                menuBar_->setActiveAction(menuBar_->actions().first());
            }
        };
        auto* scF10 = new QShortcut(QKeySequence(Qt::Key_F10), this);
        scF10->setContext(Qt::ApplicationShortcut);
        QObject::connect(scF10, &QShortcut::activated, this, focusMenuFn);
        auto* scCtrlF2 = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_F2), this);
        scCtrlF2->setContext(Qt::ApplicationShortcut);
        QObject::connect(scCtrlF2, &QShortcut::activated, this, focusMenuFn);
    }

    void setShimTitle(const QString& t) {
        title_ = t;
        setWindowTitle(t);
        if (titleLbl_) titleLbl_->setText(t);
    }

    void setShimContent(QWidget* root) {
        if (!root) return;
        if (contentLayout_->count() == 1 && contentLayout_->itemAt(0)->widget() == root) return;

        // Capture focus, cursor, and scroll state before replacing the widget tree.
        QString focusClass;
        QString focusObjName;
        int focusOrdinal = -1;
        int cursorPos = -1;
        int selStart = -1;
        int selLen = 0;

        QWidget* fw = QApplication::focusWidget();
        if (fw && contentHost_ && contentHost_->isAncestorOf(fw)) {
            focusClass = QString::fromLatin1(fw->metaObject()->className());
            focusObjName = fw->objectName();
            int ord = 0;
            for (QWidget* w : contentHost_->findChildren<QWidget*>()) {
                if (QString::fromLatin1(w->metaObject()->className()) == focusClass) {
                    if (w == fw) {
                        focusOrdinal = ord;
                        break;
                    }
                    ++ord;
                }
            }
            if (auto* le = qobject_cast<QLineEdit*>(fw)) {
                cursorPos = le->cursorPosition();
                if (le->hasSelectedText()) {
                    selStart = le->selectionStart();
                    selLen = le->selectedText().length();
                }
            }
        }

        struct ScrollSnap { int v; int h; };
        QList<ScrollSnap> scrollSnaps;
        if (contentHost_) {
            for (QAbstractScrollArea* sa : contentHost_->findChildren<QAbstractScrollArea*>()) {
                int vv = sa->verticalScrollBar() ? sa->verticalScrollBar()->value() : 0;
                int hv = sa->horizontalScrollBar() ? sa->horizontalScrollBar()->value() : 0;
                scrollSnaps.append({vv, hv});
            }
        }

        while (contentLayout_->count() > 0) {
            QLayoutItem* it = contentLayout_->takeAt(0);
            if (it->widget() && it->widget() != root) it->widget()->deleteLater();
            delete it;
        }
        contentLayout_->addWidget(root, 1);

        // Restore focus & cursor immediately if matching widget exists.
        if (!focusClass.isEmpty() && focusOrdinal >= 0) {
            QWidget* target = nullptr;
            if (!focusObjName.isEmpty()) {
                target = root->findChild<QWidget*>(focusObjName);
            }
            if (!target) {
                int ord = 0;
                for (QWidget* w : root->findChildren<QWidget*>()) {
                    if (QString::fromLatin1(w->metaObject()->className()) == focusClass) {
                        if (ord == focusOrdinal) {
                            target = w;
                            break;
                        }
                        ++ord;
                    }
                }
            }
            if (target) {
                target->setFocus(Qt::OtherFocusReason);
                if (auto* le = qobject_cast<QLineEdit*>(target)) {
                    if (selStart >= 0 && selLen > 0) {
                        le->setSelection(selStart, selLen);
                    } else if (cursorPos >= 0) {
                        le->setCursorPosition(qMin(cursorPos, le->text().length()));
                    }
                }
            }
        }

        if (!scrollSnaps.isEmpty()) {
            QPointer<QWidget> rootGuard(root);
            QTimer::singleShot(0, this, [rootGuard, scrollSnaps]() {
                if (rootGuard.isNull()) return;
                auto areas = rootGuard->findChildren<QAbstractScrollArea*>();
                int n = qMin(areas.size(), scrollSnaps.size());
                for (int i = 0; i < n; ++i) {
                    if (areas[i]->verticalScrollBar()) {
                        areas[i]->verticalScrollBar()->setValue(scrollSnaps[i].v);
                    }
                    if (areas[i]->horizontalScrollBar()) {
                        areas[i]->horizontalScrollBar()->setValue(scrollSnaps[i].h);
                    }
                }
            });
        }
    }

    void setShimMenu(ShimMenu* rootMenu, bool buildFallbackBar = true) {
        if (!rootMenu) return;
        winMenu_ = rootMenu;
        if (menuBar_) {
            shellLayout_->removeWidget(menuBar_);
            menuBar_->deleteLater();
            menuBar_ = nullptr;
        }
        if (!buildFallbackBar) return;
        menuBar_ = new QMenuBar(shell_);
        menuBar_->setObjectName("macMenuBar");
        menuBar_->setStyleSheet(
            dark_
                ? "QMenuBar { background: rgba(255,255,255,0.03); color: #e5e9f0; border-bottom: 1px solid rgba(255,255,255,0.08); padding: 2px 8px; font-size: 12px; }"
                  "QMenuBar::item { padding: 3px 10px; border-radius: 5px; }"
                  "QMenuBar::item:selected { background: #0a84ff; color: #ffffff; }"
                : "QMenuBar { background: rgba(0,0,0,0.025); color: #1d1d1f; border-bottom: 1px solid rgba(0,0,0,0.08); padding: 2px 8px; font-size: 12px; }"
                  "QMenuBar::item { padding: 3px 10px; border-radius: 5px; }"
                  "QMenuBar::item:selected { background: #007aff; color: #ffffff; }"
        );
        for (const auto& item : rootMenu->items) {
            if (item.submenu) {
                menuBar_->addMenu(buildQMenu(item.submenu, menuBar_));
            } else if (!item.separator) {
                auto* act = menuBar_->addAction(item.title);
                if (item.cb) {
                    MacCallback cb = item.cb;
                    void* ud = item.userData;
                    QObject::connect(act, &QAction::triggered, menuBar_, [cb, ud]() { cb(ud); });
                }
            }
        }
        shellLayout_->insertWidget(1, menuBar_);
    }

protected:
    Qt::Edges edgesAt(const QPointF& p) const {
        if (isMaximized()) return Qt::Edges();
        const int pad = 10;
        const int edgeReach = pad + 4;
        const int topReach = pad + 3;
        const int cornerSpan = pad + 11;
        Qt::Edges e;
        if (p.x() <= edgeReach) e |= Qt::LeftEdge;
        else if (p.x() >= width() - edgeReach) e |= Qt::RightEdge;
        if (p.y() <= topReach) e |= Qt::TopEdge;
        else if (p.y() >= height() - edgeReach) e |= Qt::BottomEdge;

        bool nearLeft = (p.x() <= cornerSpan);
        bool nearRight = (p.x() >= width() - cornerSpan);
        bool nearTop = (p.y() <= cornerSpan);
        bool nearBottom = (p.y() >= height() - cornerSpan);
        if ((nearLeft || nearRight) && (nearTop || nearBottom)) {
            if (nearLeft) e |= Qt::LeftEdge;
            if (nearRight) e |= Qt::RightEdge;
            if (nearTop) e |= Qt::TopEdge;
            if (nearBottom) e |= Qt::BottomEdge;
        }
        return e;
    }

    void updateResizeCursor(Qt::Edges e) {
        if ((e == (Qt::LeftEdge | Qt::TopEdge)) || (e == (Qt::RightEdge | Qt::BottomEdge))) {
            setCursor(Qt::SizeFDiagCursor);
        } else if ((e == (Qt::RightEdge | Qt::TopEdge)) || (e == (Qt::LeftEdge | Qt::BottomEdge))) {
            setCursor(Qt::SizeBDiagCursor);
        } else if (e & (Qt::LeftEdge | Qt::RightEdge)) {
            setCursor(Qt::SizeHorCursor);
        } else if (e & (Qt::TopEdge | Qt::BottomEdge)) {
            setCursor(Qt::SizeVerCursor);
        } else {
            unsetCursor();
        }
    }

    void endSystemMoveSync(bool force = false) {
        if (!movingBySystem_) return;
        if (!force && dragClock_.isValid() && dragClock_.elapsed() < 180) return;
        movingBySystem_ = false;
        bool active = isActiveWindow();
        if (traffic_) traffic_->setWindowActive(active);
        applyFocusAndMaximizeStyle();
        if (!active && QApplication::activeWindow() == nullptr) {
            clearGlobalMenuDBus();
        }
    }

    bool beginSystemMoveOrDrag(const QPoint& globalPos) {
        movingBySystem_ = true;
        dragClock_.restart();
        if (traffic_) traffic_->setWindowActive(true);
        applyFocusAndMaximizeStyle();
        if (ShimMenu* mm = winMenu_ ? winMenu_ : getActiveMainMenu()) {
            publishGlobalMenuDBus(title_, mm);
        }
        if (windowHandle() && windowHandle()->startSystemMove()) {
            return true;
        }
        movingBySystem_ = false;
        dragPos_ = globalPos - frameGeometry().topLeft();
        dragging_ = true;
        return false;
    }

    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            Qt::Edges edges = edgesAt(e->position());
            if (edges != Qt::Edges()) {
                movingBySystem_ = true;
                dragClock_.restart();
                if (traffic_) traffic_->setWindowActive(true);
                applyFocusAndMaximizeStyle();
                if (ShimMenu* mm = winMenu_ ? winMenu_ : getActiveMainMenu()) {
                    publishGlobalMenuDBus(title_, mm);
                }
                if (windowHandle() && windowHandle()->startSystemResize(edges)) return;
                movingBySystem_ = false;
            }
            if (e->position().y() <= 48) {
                beginSystemMoveOrDrag(e->globalPosition().toPoint());
                return;
            }
        }
        QWidget::mousePressEvent(e);
    }

    void mouseMoveEvent(QMouseEvent* e) override {
        if (dragging_ && (e->buttons() & Qt::LeftButton)) {
            move(e->globalPosition().toPoint() - dragPos_);
            return;
        }
        updateResizeCursor(edgesAt(e->position()));
        QWidget::mouseMoveEvent(e);
    }

    void mouseReleaseEvent(QMouseEvent* e) override {
        dragging_ = false;
        QWidget::mouseReleaseEvent(e);
    }

    void leaveEvent(QEvent* e) override {
        if (!dragging_) unsetCursor();
        QWidget::leaveEvent(e);
    }

    bool event(QEvent* e) override {
        if (!dragging_ && !movingBySystem_) {
            if (e->type() == QEvent::HoverMove) {
                auto* he = static_cast<QHoverEvent*>(e);
                updateResizeCursor(edgesAt(he->position()));
            } else if (e->type() == QEvent::HoverLeave) {
                unsetCursor();
            }
        }
        return QWidget::event(e);
    }

    void enterEvent(QEnterEvent* e) override {
        QWidget::enterEvent(e);
    }

    void mouseDoubleClickEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton && e->position().y() <= 48) {
            if (isMaximized()) showNormal();
            else showMaximized();
            return;
        }
        QWidget::mouseDoubleClickEvent(e);
    }

    bool eventFilter(QObject* obj, QEvent* e) override {
        auto* srcW = qobject_cast<QWidget*>(obj);
        if (e->type() == QEvent::MouseButtonPress) {
            auto* me = static_cast<QMouseEvent*>(e);
            if (me->button() == Qt::LeftButton) {
                QPointF winPos = srcW ? QPointF(srcW->mapTo(this, me->position().toPoint())) : me->position();
                if (edgesAt(winPos) != Qt::Edges()) return false;
                tbarPressed_ = true;
                pressGlobalPos_ = me->globalPosition().toPoint();
                dragPos_ = pressGlobalPos_ - frameGeometry().topLeft();
                return true;
            }
        } else if (e->type() == QEvent::MouseMove) {
            auto* me = static_cast<QMouseEvent*>(e);
            if (tbarPressed_ && (me->buttons() & Qt::LeftButton)) {
                if ((me->globalPosition().toPoint() - pressGlobalPos_).manhattanLength() >= 4) {
                    tbarPressed_ = false;
                    beginSystemMoveOrDrag(me->globalPosition().toPoint());
                }
                return true;
            }
            if (dragging_ && (me->buttons() & Qt::LeftButton)) {
                move(me->globalPosition().toPoint() - dragPos_);
                return true;
            }
            if (srcW) {
                QPointF winPos(srcW->mapTo(this, me->position().toPoint()));
                updateResizeCursor(edgesAt(winPos));
            }
        } else if (e->type() == QEvent::MouseButtonRelease) {
            tbarPressed_ = false;
            dragging_ = false;
        } else if (e->type() == QEvent::MouseButtonDblClick) {
            auto* me = static_cast<QMouseEvent*>(e);
            if (me->button() == Qt::LeftButton) {
                tbarPressed_ = false;
                dragging_ = false;
                if (isMaximized()) showNormal();
                else showMaximized();
                return true;
            }
        }
        return QWidget::eventFilter(obj, e);
    }

    void applyFocusAndMaximizeStyle() {
        bool active = isActiveWindow() || movingBySystem_ || isAppUtilityWindowActive();
        bool max = isMaximized();
        if (outer_) outer_->setContentsMargins(max ? 0 : 10, max ? 0 : 10, max ? 0 : 10, max ? 0 : 10);
        if (shadow_) {
            shadow_->setEnabled(!max);
            shadow_->setBlurRadius(active ? 16 : 10);
            shadow_->setColor(QColor(0, 0, 0, active ? 62 : 26));
        }
        if (titleLbl_) {
            QString tCol = dark_
                ? (active ? "#e5e9f0" : "#6e6e73")
                : (active ? "#1d1d1f" : "#8e8e93");
            titleLbl_->setStyleSheet(QString("font-weight: 600; font-size: 12px; color: %1; background: transparent;").arg(tCol));
        }
        if (shell_) {
            QString ss = buildAppKitStyleSheet(dark_, active);
            if (max) {
                ss.replace("border-radius: 12px;", "border-radius: 0px;");
                ss.replace("border-top-left-radius: 12px; border-top-right-radius: 12px;", "border-top-left-radius: 0px; border-top-right-radius: 0px;");
            }
            shell_->setStyleSheet(ss);
        }
    }

    void changeEvent(QEvent* e) override {
        if (e->type() == QEvent::ActivationChange) {
            bool active = isActiveWindow() || isAppUtilityWindowActive();
            if (active) {
                endSystemMoveSync(false);
                syncAppWindowsActivation();
                if (ShimMenu* mm = winMenu_ ? winMenu_ : getActiveMainMenu()) {
                    publishGlobalMenuDBus(title_, mm);
                }
            } else {
                if (!movingBySystem_) {
                    if (traffic_) traffic_->setWindowActive(false);
                    applyFocusAndMaximizeStyle();
                    QTimer::singleShot(120, this, []() {
                        syncAppWindowsActivation();
                        if (QApplication::activeWindow() == nullptr) {
                            clearGlobalMenuDBus();
                        }
                    });
                }
            }
        } else if (e->type() == QEvent::WindowStateChange) {
            applyFocusAndMaximizeStyle();
        }
        QWidget::changeEvent(e);
    }

public:
    void syncFocusAppearance() {
        bool active = isActiveWindow() || movingBySystem_ || isAppUtilityWindowActive();
        if (lastVisualActive_ == active) return;
        lastVisualActive_ = active;
        if (traffic_) traffic_->setWindowActive(active);
        applyFocusAndMaximizeStyle();
    }

public:
    ShimMenu* windowMenu() const { return winMenu_; }

private:
    QString title_;
    bool dark_ = false;
    bool dragging_ = false;
    bool tbarPressed_ = false;
    bool movingBySystem_ = false;
    bool lastVisualActive_ = true;
    QElapsedTimer dragClock_;
    QPoint dragPos_;
    QPoint pressGlobalPos_;
    QVBoxLayout* outer_ = nullptr;
    QGraphicsDropShadowEffect* shadow_ = nullptr;
    QFrame* shell_ = nullptr;
    QVBoxLayout* shellLayout_ = nullptr;
    TrafficLightGroup* traffic_ = nullptr;
    QLabel* titleLbl_ = nullptr;
    QMenuBar* menuBar_ = nullptr;
    ShimMenu* winMenu_ = nullptr;
    QWidget* contentHost_ = nullptr;
    QVBoxLayout* contentLayout_ = nullptr;
};

struct ShimApp {
    std::unique_ptr<QApplication> qapp;
    int argcStorage = 0;
    std::vector<std::string> argvStrings;
    std::vector<char*> argvPtrs;
    ShimMenu* mainMenu = nullptr;
    QTimer* idleTimer = nullptr;
    std::vector<ShimWindow*> windows;
};

static ShimApp* g_activeShimApp = nullptr;
static ShimMenu* getActiveMainMenu() {
    return g_activeShimApp ? g_activeShimApp->mainMenu : nullptr;
}

static QPixmap renderSFSymbol(const QString& sym, int w, int h, bool dark) {
    QPixmap pm(w, h);
    pm.fill(Qt::transparent);
    QPainter ip(&pm);
    ip.setRenderHint(QPainter::Antialiasing, true);

    if (sym == "NSApplicationIcon" || sym == "prism.fill") {
        ip.save();
        ip.scale(w / 64.0, h / 64.0);
        QLinearGradient g(10, 6, 56, 56);
        g.setColorAt(0.0, QColor("#2ee5d0"));
        g.setColorAt(0.5, QColor("#1e88ff"));
        g.setColorAt(1.0, QColor("#6c4dff"));
        QPainterPath prism;
        prism.moveTo(32, 3);
        prism.quadTo(60, 25, 57, 52);
        prism.quadTo(32, 62, 7, 52);
        prism.quadTo(4, 25, 32, 3);
        prism.closeSubpath();
        ip.setPen(Qt::NoPen);
        ip.setBrush(g);
        ip.drawPath(prism);
        ip.restore();
    } else {
        QColor fg(dark ? "#0a84ff" : "#007aff");
        ip.setPen(QPen(fg, 2.2));
        ip.setBrush(QColor(fg.red(), fg.green(), fg.blue(), 36));
        ip.drawRoundedRect(QRectF(4, 4, w - 8, h - 8), 10, 10);
        ip.setPen(fg);
        ip.setFont(QFont("Inter", std::max(10, h / 5), QFont::DemiBold));
        ip.drawText(QRect(0, 0, w, h), Qt::AlignCenter, sym.left(6));
    }
    return pm;
}

} // namespace

extern "C" {

MacAppHandle mac_app_init(int argc, char** argv) {
    auto* sa = new ShimApp();
    if (argc <= 0 || !argv) {
        sa->argvStrings.push_back("macos-swift-app");
    } else {
        for (int i = 0; i < argc; ++i) {
            sa->argvStrings.push_back(argv[i] ? argv[i] : "");
        }
    }
    for (auto& s : sa->argvStrings) {
        sa->argvPtrs.push_back(s.data());
    }
    sa->argvPtrs.push_back(nullptr);
    sa->argcStorage = int(sa->argvStrings.size());
    sa->qapp = std::make_unique<QApplication>(sa->argcStorage, sa->argvPtrs.data());
    g_activeShimApp = sa;
    QObject::connect(sa->qapp.get(), &QCoreApplication::aboutToQuit, []() {
        clearGlobalMenuDBus();
    });
    return static_cast<MacAppHandle>(sa);
}

int mac_app_run(MacAppHandle app) {
    auto* sa = static_cast<ShimApp*>(app);
    if (!sa || !sa->qapp) return 1;
    if (sa->mainMenu) {
        QString appTitle = sa->windows.empty() ? QString("macOS App") : sa->windows.front()->windowTitle();
        bool exportedDBus = publishGlobalMenuDBus(appTitle, sa->mainMenu);
        if (!exportedDBus) {
            for (ShimWindow* w : sa->windows) {
                w->setShimMenu(sa->mainMenu);
            }
        }
    }
    return sa->qapp->exec();
}

void mac_app_quit(MacAppHandle app) {
    auto* sa = static_cast<ShimApp*>(app);
    if (sa && sa->qapp) sa->qapp->quit();
}

void mac_app_set_main_menu(MacAppHandle app, MacMenuHandle menu) {
    auto* sa = static_cast<ShimApp*>(app);
    auto* sm = static_cast<ShimMenu*>(menu);
    if (!sa || !sm) return;
    sa->mainMenu = sm;
    if (!publishGlobalMenuDBus("macOS App", sm)) {
        for (ShimWindow* w : sa->windows) {
            w->setShimMenu(sm);
        }
    }
}

void mac_app_set_idle_tick(MacAppHandle app, MacCallback cb, void* user_data) {
    auto* sa = static_cast<ShimApp*>(app);
    if (!sa || !sa->qapp) return;
    if (sa->idleTimer) {
        sa->idleTimer->stop();
        sa->idleTimer->deleteLater();
        sa->idleTimer = nullptr;
    }
    if (!cb) return;
    sa->idleTimer = new QTimer(sa->qapp.get());
    sa->idleTimer->setInterval(16);
    QObject::connect(sa->idleTimer, &QTimer::timeout, sa->qapp.get(), [cb, user_data]() {
        cb(user_data);
    });
    sa->idleTimer->start();
}

MacMenuHandle mac_menu_create(const char* title) {
    auto* sm = new ShimMenu();
    sm->title = title ? QString::fromUtf8(title) : QString("Menu");
    return static_cast<MacMenuHandle>(sm);
}

void mac_menu_add_item_ex(MacMenuHandle menu, const char* title, const char* key_equiv, int enabled, int toggle_type, int toggle_state, MacCallback cb, void* user_data) {
    auto* sm = static_cast<ShimMenu*>(menu);
    if (!sm) return;
    ShimMenuItem it;
    it.id = g_nextMenuItemId++;
    it.title = title ? QString::fromUtf8(title) : QString();
    it.keyEquiv = key_equiv ? QString::fromUtf8(key_equiv) : QString();
    it.enabled = (enabled != 0);
    it.toggleType = toggle_type;
    it.toggleState = (toggle_state != 0);
    it.cb = cb;
    it.userData = user_data;
    sm->items.push_back(std::move(it));
}

void mac_menu_add_item(MacMenuHandle menu, const char* title, const char* key_equiv, MacCallback cb, void* user_data) {
    mac_menu_add_item_ex(menu, title, key_equiv, 1, 0, 0, cb, user_data);
}

void mac_menu_add_separator(MacMenuHandle menu) {
    auto* sm = static_cast<ShimMenu*>(menu);
    if (!sm) return;
    ShimMenuItem it;
    it.separator = true;
    sm->items.push_back(std::move(it));
}

void mac_menu_add_submenu(MacMenuHandle parent, MacMenuHandle child) {
    auto* p = static_cast<ShimMenu*>(parent);
    auto* c = static_cast<ShimMenu*>(child);
    if (!p || !c) return;
    ShimMenuItem it;
    it.title = c->title;
    it.submenu = c;
    p->items.push_back(std::move(it));
}

static QSet<ShimWindow*> g_liveWindows;

static ShimWindow* validWindow(MacWindowHandle win) {
    auto* w = static_cast<ShimWindow*>(win);
    return (w && g_liveWindows.contains(w)) ? w : nullptr;
}

MacWindowHandle mac_window_create(const char* title, int width, int height, int dark) {
    auto* w = new ShimWindow(title ? QString::fromUtf8(title) : QString("Window"),
                             width > 0 ? width : 800,
                             height > 0 ? height : 520,
                             dark != 0);
    g_liveWindows.insert(w);
    QObject::connect(w, &QObject::destroyed, [w]() {
        g_liveWindows.remove(w);
        if (!g_activeShimApp) return;
        auto& ws = g_activeShimApp->windows;
        ws.erase(std::remove(ws.begin(), ws.end(), w), ws.end());
    });
    if (g_activeShimApp) {
        g_activeShimApp->windows.push_back(w);
        if (g_activeShimApp->mainMenu && !publishGlobalMenuDBus(w->windowTitle(), g_activeShimApp->mainMenu)) {
            w->setShimMenu(g_activeShimApp->mainMenu);
        }
    }
    return static_cast<MacWindowHandle>(w);
}

int mac_window_is_alive(MacWindowHandle win) {
    return validWindow(win) ? 1 : 0;
}

void mac_window_set_title(MacWindowHandle win, const char* title) {
    if (auto* w = validWindow(win); w && title) w->setShimTitle(QString::fromUtf8(title));
}

void mac_window_set_content(MacWindowHandle win, MacViewHandle root) {
    auto* v = static_cast<QWidget*>(root);
    if (auto* w = validWindow(win); w && v) w->setShimContent(v);
}

void mac_window_set_menu(MacWindowHandle win, MacMenuHandle menu) {
    auto* sm = static_cast<ShimMenu*>(menu);
    if (auto* w = validWindow(win); w && sm) {
        bool published = publishGlobalMenuDBus(w->windowTitle(), sm);
        w->setShimMenu(sm, !published);
    }
}

void mac_window_show(MacWindowHandle win) {
    if (auto* w = validWindow(win)) w->show();
}

void mac_window_activate(MacWindowHandle win) {
    if (auto* w = validWindow(win)) {
        w->show();
        w->raise();
        w->activateWindow();
        if (ShimMenu* mm = w->windowMenu() ? w->windowMenu() : getActiveMainMenu()) {
            publishGlobalMenuDBus(w->windowTitle(), mm);
        }
    }
}

void mac_window_close(MacWindowHandle win) {
    if (auto* w = validWindow(win)) w->close();
}

int mac_window_save_png(MacWindowHandle win, const char* png_path) {
    auto* w = validWindow(win);
    if (!w || !png_path) return 0;
    if (g_activeShimApp) {
        const auto& ws = g_activeShimApp->windows;
        if (std::find(ws.begin(), ws.end(), w) == ws.end()) return 0;
    }
    QPointer<ShimWindow> guard(w);
    w->show();
    QApplication::processEvents();
    if (guard.isNull()) return 0;
    QString outPath = QString::fromUtf8(png_path);
    QDir().mkpath(QFileInfo(outPath).absolutePath());
    return guard->grab().save(outPath) ? 1 : 0;
}

static QHash<ShimWindow*, QPointer<QDialog>> g_activeSheets;
static QHash<QDialog*, QMetaObject::Connection> g_sheetDismissConns;

void mac_window_present_sheet(MacWindowHandle parent, MacViewHandle content, int width, int height, MacCallback on_dismiss, void* user_data) {
    auto* pw = validWindow(parent);
    auto* cw = static_cast<QWidget*>(content);
    if (!pw || !cw) return;

    if (auto existing = g_activeSheets.value(pw); !existing.isNull() && existing->isVisible()) {
        if (auto* lay = qobject_cast<QVBoxLayout*>(existing->layout())) {
            while (lay->count() > 0) {
                QLayoutItem* it = lay->takeAt(0);
                if (it->widget() && it->widget() != cw) {
                    it->widget()->hide();
                    it->widget()->deleteLater();
                }
                delete it;
            }
            lay->addWidget(cw);
        }
        if (g_sheetDismissConns.contains(existing.data())) {
            QObject::disconnect(g_sheetDismissConns.take(existing.data()));
        }
        QDialog* rawDlg = existing.data();
        QPointer<QDialog> safeDlg(rawDlg);
        auto conn = QObject::connect(rawDlg, &QDialog::finished, pw, [pw, safeDlg, rawDlg, on_dismiss, user_data](int) {
            g_activeSheets.remove(pw);
            g_sheetDismissConns.remove(rawDlg);
            if (on_dismiss) on_dismiss(user_data);
            if (!safeDlg.isNull()) safeDlg->deleteLater();
        });
        g_sheetDismissConns.insert(rawDlg, conn);
        return;
    }

    auto* dlg = new QDialog(pw, Qt::Sheet | Qt::FramelessWindowHint);
    dlg->setAttribute(Qt::WA_DeleteOnClose, true);
    dlg->setModal(true);
    if (width > 0 && height > 0) {
        dlg->resize(width, height);
    } else {
        dlg->resize(380, 260);
    }
    dlg->setStyleSheet(
        "QDialog { background: #ffffff; border: 1px solid rgba(0,0,0,0.16); border-radius: 12px; }"
    );
    auto* lay = new QVBoxLayout(dlg);
    lay->setContentsMargins(14, 14, 14, 14);
    lay->addWidget(cw);

    QPointer<QDialog> safeDlg(dlg);
    auto conn = QObject::connect(dlg, &QDialog::finished, pw, [pw, safeDlg, dlg, on_dismiss, user_data](int) {
        g_activeSheets.remove(pw);
        g_sheetDismissConns.remove(dlg);
        if (on_dismiss) on_dismiss(user_data);
        if (!safeDlg.isNull()) safeDlg->deleteLater();
    });
    g_sheetDismissConns.insert(dlg, conn);

    QObject::connect(pw, &QObject::destroyed, pw, [pw, safeDlg]() {
        g_activeSheets.remove(pw);
        if (!safeDlg.isNull()) {
            g_sheetDismissConns.remove(safeDlg.data());
        }
    });

    g_activeSheets.insert(pw, dlg);
    dlg->open();
}

void mac_window_dismiss_sheet(MacWindowHandle parent) {
    auto* pw = validWindow(parent);
    if (!pw) return;
    if (auto dlg = g_activeSheets.take(pw); !dlg.isNull()) {
        dlg->close();
    }
}

static QHash<ShimWindow*, QPointer<QDialog>> g_activePopovers;
static QHash<QDialog*, QMetaObject::Connection> g_popoverDismissConns;

void mac_window_present_popover(MacWindowHandle parent, MacViewHandle content, int width, int height, MacCallback on_dismiss, void* user_data) {
    auto* pw = validWindow(parent);
    auto* cw = static_cast<QWidget*>(content);
    if (!pw || !cw) return;

    if (auto existing = g_activePopovers.value(pw); !existing.isNull() && existing->isVisible()) {
        if (g_popoverDismissConns.contains(existing.data())) {
            QObject::disconnect(g_popoverDismissConns.take(existing.data()));
        }
        existing->close();
    }

    auto* pop = new QDialog(pw, Qt::Popup | Qt::FramelessWindowHint);
    pop->setAttribute(Qt::WA_DeleteOnClose, true);
    pop->setAttribute(Qt::WA_TranslucentBackground, true);
    pop->resize(width > 0 ? width : 320, height > 0 ? height : 220);

    auto* outer = new QVBoxLayout(pop);
    outer->setContentsMargins(8, 8, 8, 8);
    auto* card = new QFrame(pop);
    card->setStyleSheet("QFrame { background: #f8f8fa; border: 1px solid rgba(0,0,0,0.16); border-radius: 12px; }");
    auto* shadow = new QGraphicsDropShadowEffect(card);
    shadow->setBlurRadius(20);
    shadow->setOffset(0, 6);
    shadow->setColor(QColor(0, 0, 0, 65));
    card->setGraphicsEffect(shadow);
    outer->addWidget(card);

    auto* lay = new QVBoxLayout(card);
    lay->setContentsMargins(12, 12, 12, 12);
    lay->addWidget(cw);

    QPointer<QDialog> safePop(pop);
    auto conn = QObject::connect(pop, &QDialog::finished, pw, [pw, safePop, pop, on_dismiss, user_data](int) {
        g_activePopovers.remove(pw);
        g_popoverDismissConns.remove(pop);
        if (on_dismiss) on_dismiss(user_data);
        if (!safePop.isNull()) safePop->deleteLater();
    });
    g_popoverDismissConns.insert(pop, conn);
    QObject::connect(pw, &QObject::destroyed, pw, [pw, safePop]() {
        g_activePopovers.remove(pw);
        if (!safePop.isNull()) g_popoverDismissConns.remove(safePop.data());
    });

    g_activePopovers.insert(pw, pop);
    QPoint centerPos = pw->mapToGlobal(QPoint(pw->width() / 2 - pop->width() / 2, 72));
    pop->move(centerPos);
    pop->show();
}

void mac_window_dismiss_popover(MacWindowHandle parent) {
    auto* pw = validWindow(parent);
    if (!pw) return;
    if (auto pop = g_activePopovers.take(pw); !pop.isNull()) {
        pop->close();
    }
}

int mac_open_panel_run_filtered(MacWindowHandle parent, const char* title, const char* filter_spec, int can_choose_files, int can_choose_dirs, int allow_multiple, char* out_buf, int buf_len) {
    auto* pw = validWindow(parent);
    QString t = title ? QString::fromUtf8(title) : QString("Open");
    QString flt = (filter_spec && filter_spec[0]) ? QString::fromUtf8(filter_spec) : QString();
    QString chosen;
    if (can_choose_dirs && !can_choose_files) {
        chosen = QFileDialog::getExistingDirectory(pw, t);
    } else if (allow_multiple) {
        QStringList list = QFileDialog::getOpenFileNames(pw, t, QString(), flt);
        chosen = list.join("\n");
    } else {
        chosen = QFileDialog::getOpenFileName(pw, t, QString(), flt);
    }
    if (chosen.isEmpty()) return 0; // NSModalResponseCancel
    if (out_buf && buf_len > 0) {
        QByteArray utf8 = chosen.toUtf8();
        int copyLen = std::min(int(utf8.size()), buf_len - 1);
        memcpy(out_buf, utf8.constData(), copyLen);
        out_buf[copyLen] = '\0';
    }
    return 1; // NSModalResponseOK
}

int mac_open_panel_run(MacWindowHandle parent, const char* title, int can_choose_files, int can_choose_dirs, int allow_multiple, char* out_buf, int buf_len) {
    return mac_open_panel_run_filtered(parent, title, nullptr, can_choose_files, can_choose_dirs, allow_multiple, out_buf, buf_len);
}

int mac_save_panel_run(MacWindowHandle parent, const char* title, const char* default_name, char* out_buf, int buf_len) {
    auto* pw = validWindow(parent);
    QString t = title ? QString::fromUtf8(title) : QString("Save");
    QString def = default_name ? QString::fromUtf8(default_name) : QString();
    QString chosen = QFileDialog::getSaveFileName(pw, t, def);
    if (chosen.isEmpty()) return 0;
    if (out_buf && buf_len > 0) {
        QByteArray utf8 = chosen.toUtf8();
        int copyLen = std::min(int(utf8.size()), buf_len - 1);
        memcpy(out_buf, utf8.constData(), copyLen);
        out_buf[copyLen] = '\0';
    }
    return 1;
}

int mac_alert_run(MacWindowHandle parent, const char* title, const char* info, int style, const char* btn1, const char* btn2, const char* btn3) {
    auto* pw = validWindow(parent);
    QPointer<QMessageBox> box(new QMessageBox(pw));
    box->setWindowTitle(title ? QString::fromUtf8(title) : QString("Alert"));
    box->setText(title ? QString::fromUtf8(title) : QString());
    if (info) box->setInformativeText(QString::fromUtf8(info));
    if (style == 2) box->setIcon(QMessageBox::Critical);
    else if (style == 1) box->setIcon(QMessageBox::Information);
    else box->setIcon(QMessageBox::Warning);

    QPushButton* b1 = box->addButton(btn1 && btn1[0] ? QString::fromUtf8(btn1) : QString("OK"), QMessageBox::AcceptRole);
    QPushButton* b2 = (btn2 && btn2[0]) ? box->addButton(QString::fromUtf8(btn2), QMessageBox::RejectRole) : nullptr;
    QPushButton* b3 = (btn3 && btn3[0]) ? box->addButton(QString::fromUtf8(btn3), QMessageBox::DestructiveRole) : nullptr;
    box->setDefaultButton(b1);
    box->exec();
    int res = 1000;
    if (!box.isNull()) {
        QAbstractButton* clicked = box->clickedButton();
        if (clicked == b2) res = 1001; // NSAlertSecondButtonReturn
        else if (clicked == b3) res = 1002; // NSAlertThirdButtonReturn
        delete box.data();
    }
    return res;
}

void mac_view_bind_release(MacViewHandle view, MacCallback on_release, void* user_data) {
    if (!on_release) return;
    auto* w = static_cast<QWidget*>(view);
    if (!w) {
        on_release(user_data);
        return;
    }
    QObject::connect(w, &QObject::destroyed, w, [on_release, user_data](QObject*) {
        on_release(user_data);
    });
}

MacViewHandle mac_view_create(void) {
    auto* w = new QWidget();
    auto* lay = new QVBoxLayout(w);
    lay->setContentsMargins(10, 8, 10, 8);
    lay->setSpacing(8);
    return static_cast<MacViewHandle>(w);
}

void mac_view_add_subview(MacViewHandle parent, MacViewHandle child) {
    auto* p = static_cast<QWidget*>(parent);
    auto* c = static_cast<QWidget*>(child);
    if (!p || !c) return;
    if (p->property("macAbsolute").toBool()) {
        c->setParent(p);
        c->show();
        return;
    }
    if (!p->layout()) {
        auto* lay = new QVBoxLayout(p);
        lay->setContentsMargins(8, 8, 8, 8);
        lay->setSpacing(8);
    }
    if (auto* bl = qobject_cast<QBoxLayout*>(p->layout())) {
        int stretch = (qobject_cast<QListWidget*>(c) || qobject_cast<QTableWidget*>(c) || qobject_cast<QSplitter*>(c)) ? 1 : 0;
        if (c->property("macCenter").toBool()) {
            bl->addWidget(c, stretch, Qt::AlignHCenter);
        } else {
            bl->addWidget(c, stretch);
        }
    }
}

void mac_view_set_frame(MacViewHandle view, int x, int y, int width, int height, int parent_height) {
    auto* w = static_cast<QWidget*>(view);
    if (!w) return;
    if (QWidget* p = w->parentWidget()) {
        if (p->property("macWindowContentHost").toBool()) {
            w->setFixedSize(width, height);
            return;
        }
        if (p->layout()) {
            delete p->layout();
        }
        p->setProperty("macAbsolute", true);
        int qtY = parent_height > 0 ? std::max(0, parent_height - y - height) : y;
        w->setGeometry(x, qtY, width, height);
    } else {
        w->setFixedSize(width, height);
    }
}

void mac_view_set_frame_size(MacViewHandle view, int width, int height) {
    auto* w = static_cast<QWidget*>(view);
    if (!w) return;
    if (width > 0 && height > 0) w->setFixedSize(width, height);
    else if (width > 0) w->setFixedWidth(width);
    else if (height > 0) w->setFixedHeight(height);
}

void mac_view_set_full_width(MacViewHandle view, int full_width) {
    if (auto* w = static_cast<QWidget*>(view)) {
        w->setProperty("macFullWidth", full_width != 0);
    }
}

MacViewHandle mac_splitview_create(int vertical) {
    auto* sp = new QSplitter(vertical ? Qt::Vertical : Qt::Horizontal);
    sp->setChildrenCollapsible(false);
    sp->setHandleWidth(4);
    return static_cast<MacViewHandle>(sp);
}

void mac_splitview_add_pane(MacViewHandle split, MacViewHandle pane, int stretch) {
    auto* sp = qobject_cast<QSplitter*>(static_cast<QWidget*>(split));
    auto* p = static_cast<QWidget*>(pane);
    if (!sp || !p) return;
    int idx = sp->count();
    sp->addWidget(p);
    sp->setStretchFactor(idx, stretch);
}

MacViewHandle mac_glass_sidebar_create(int dark) {
    Q_UNUSED(dark);
    auto* fr = new QFrame();
    fr->setObjectName("macGlassSidebar");
    fr->setMinimumWidth(180);
    fr->setMaximumWidth(280);
    auto* fl = new QVBoxLayout(fr);
    fl->setContentsMargins(8, 10, 8, 10);
    fl->setSpacing(6);
    return static_cast<MacViewHandle>(fr);
}

void mac_glass_sidebar_add_view(MacViewHandle sidebar, MacViewHandle child, int stretch) {
    auto* fr = static_cast<QWidget*>(sidebar);
    auto* kw = static_cast<QWidget*>(child);
    if (!fr || !kw) return;
    auto* fl = qobject_cast<QVBoxLayout*>(fr->layout());
    if (!fl) return;
    if (auto* lbl = qobject_cast<QLabel*>(kw)) {
        lbl->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        lbl->setContentsMargins(10, 2, 0, 2);
    }
    if (auto* pb = qobject_cast<QPushButton*>(kw)) {
        pb->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    }
    fl->addWidget(kw, stretch);
}

MacViewHandle mac_stack_create(int vertical, int spacing) {
    auto* w = new QWidget();
    QBoxLayout* lay = vertical ? static_cast<QBoxLayout*>(new QVBoxLayout(w))
                               : static_cast<QBoxLayout*>(new QHBoxLayout(w));
    lay->setContentsMargins(vertical ? 10 : 0, vertical ? 6 : 0, vertical ? 10 : 0, vertical ? 6 : 0);
    lay->setSpacing(spacing >= 0 ? spacing : 8);
    if (!vertical) w->setProperty("macHStack", true);
    return static_cast<MacViewHandle>(w);
}

void mac_stack_add_view(MacViewHandle stack, MacViewHandle child, int stretch, int align) {
    auto* w = static_cast<QWidget*>(stack);
    auto* kw = static_cast<QWidget*>(child);
    if (!w || !kw) return;
    auto* lay = qobject_cast<QBoxLayout*>(w->layout());
    if (!lay) return;
    bool fullWidth = qobject_cast<QGroupBox*>(kw) || qobject_cast<QScrollArea*>(kw) || qobject_cast<QTabWidget*>(kw) || qobject_cast<QTableWidget*>(kw) || kw->property("macFullWidth").toBool();
    int useStretch = qobject_cast<QTableWidget*>(kw) || qobject_cast<QScrollArea*>(kw) || qobject_cast<QTabWidget*>(kw) ? std::max(stretch, 1) : stretch;
    if (fullWidth) {
        lay->addWidget(kw, useStretch);
        return;
    }
    Qt::Alignment a = Qt::AlignLeft;
    if (align == 1) a = Qt::AlignCenter;
    else if (align == 2) a = Qt::AlignRight;
    if (qobject_cast<QVBoxLayout*>(lay) && (kw->property("macCenter").toBool() || align == 1)) {
        lay->addWidget(kw, useStretch, Qt::AlignHCenter);
    } else {
        lay->addWidget(kw, useStretch, a);
    }
}

void mac_stack_add_spacer(MacViewHandle stack) {
    auto* w = static_cast<QWidget*>(stack);
    if (!w) return;
    if (auto* lay = qobject_cast<QBoxLayout*>(w->layout())) {
        lay->addStretch(1);
    }
}

void mac_stack_clear(MacViewHandle stack) {
    auto* w = static_cast<QWidget*>(stack);
    if (!w) return;
    auto* lay = qobject_cast<QBoxLayout*>(w->layout());
    if (!lay) return;
    while (lay->count() > 0) {
        QLayoutItem* it = lay->takeAt(0);
        if (it->widget()) {
            it->widget()->hide();
            it->widget()->deleteLater();
        }
        delete it;
    }
}

MacViewHandle mac_box_create(const char* title, int dark) {
    Q_UNUSED(dark);
    auto* gb = new QGroupBox(title ? QString::fromUtf8(title) : QString());
    gb->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    auto* lay = new QVBoxLayout(gb);
    lay->setContentsMargins(12, 14, 12, 12);
    lay->setSpacing(8);
    return static_cast<MacViewHandle>(gb);
}

void mac_box_add_view(MacViewHandle box, MacViewHandle child) {
    auto* gb = static_cast<QWidget*>(box);
    auto* kw = static_cast<QWidget*>(child);
    if (!gb || !kw) return;
    if (auto* lay = qobject_cast<QVBoxLayout*>(gb->layout())) {
        lay->addWidget(kw);
    }
}

MacViewHandle mac_scrollview_create(MacViewHandle content) {
    auto* sa = new QScrollArea();
    sa->setWidgetResizable(true);
    sa->setFrameShape(QFrame::NoFrame);
    sa->setStyleSheet("QScrollArea { background: transparent; border: none; } QScrollArea > QWidget > QWidget { background: transparent; }");
    if (auto* w = static_cast<QWidget*>(content)) {
        sa->setWidget(w);
    }
    new OverlayScrollWatcher(sa);
    return static_cast<MacViewHandle>(sa);
}

MacViewHandle mac_tabview_create(void) {
    return static_cast<MacViewHandle>(new QTabWidget());
}

void mac_tabview_add_tab(MacViewHandle tabview, const char* title, MacViewHandle page) {
    auto* tw = qobject_cast<QTabWidget*>(static_cast<QWidget*>(tabview));
    auto* p = static_cast<QWidget*>(page);
    if (tw && p) tw->addTab(p, title ? QString::fromUtf8(title) : QString("Tab"));
}

MacViewHandle mac_label_create(const char* text, int style, int dark) {
    auto* lbl = new QLabel(text ? QString::fromUtf8(text) : QString());
    lbl->setWordWrap(false);
    lbl->setAlignment(Qt::AlignCenter);
    lbl->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    lbl->setProperty("macCenter", true);
    if (style == 1) {
        lbl->setStyleSheet("font-size: 19px; font-weight: 700;");
    } else if (style == 2) {
        lbl->setStyleSheet("font-size: 13px; font-weight: 700;");
    } else if (style == 3) {
        lbl->setStyleSheet(QString("font-size: 11px; color: %1;").arg(dark ? "#98989d" : "#6e6e73"));
    } else {
        lbl->setStyleSheet(QString("font-size: 12px; color: %1;").arg(dark ? "#c7cbd1" : "#3a3a3c"));
    }
    return static_cast<MacViewHandle>(lbl);
}

MacViewHandle mac_label_set_font(MacViewHandle lbl_h, int size_pt, int bold, int dark) {
    auto* lbl = qobject_cast<QLabel*>(static_cast<QWidget*>(lbl_h));
    if (!lbl) return lbl_h;
    lbl->setStyleSheet(QString("font-size: %1px; font-weight: %2; color: %3;")
                           .arg(size_pt > 0 ? size_pt : 12)
                           .arg(bold ? "700" : "400")
                           .arg(dark ? "#e5e9f0" : "#1d1d1f"));
    return lbl_h;
}

void mac_label_set_text(MacViewHandle lbl_h, const char* text) {
    auto* lbl = qobject_cast<QLabel*>(static_cast<QWidget*>(lbl_h));
    if (lbl) lbl->setText(text ? QString::fromUtf8(text) : QString());
}

MacViewHandle mac_button_create(const char* title, int primary, MacCallback cb, void* user_data) {
    return mac_button_create_styled(title, primary ? 1 : 0, 1, cb, user_data);
}

MacViewHandle mac_button_create_styled(const char* title, int btn_style, int enabled, MacCallback cb, void* user_data) {
    auto* b = new QPushButton(title ? QString::fromUtf8(title) : QString("Button"));
    b->setMinimumHeight(26);
    b->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    b->setCursor(enabled ? Qt::PointingHandCursor : Qt::ArrowCursor);
    b->setEnabled(enabled != 0);
    b->setProperty("macCenter", true);
    if (btn_style == 1) b->setObjectName("primaryBtn");
    else if (btn_style == 2) b->setObjectName("destructiveBtn");
    else if (btn_style == 3) b->setObjectName("borderlessBtn");
    if (cb) {
        QObject::connect(b, &QPushButton::clicked, b, [cb, user_data]() { cb(user_data); });
    }
    return static_cast<MacViewHandle>(b);
}

MacViewHandle mac_checkbox_create(const char* title, int checked, MacBoolCallback cb, void* user_data) {
    auto* ch = new QCheckBox(title ? QString::fromUtf8(title) : QString());
    ch->setChecked(checked != 0);
    if (cb) {
        QObject::connect(ch, &QCheckBox::toggled, ch, [cb, user_data](bool on) { cb(on ? 1 : 0, user_data); });
    }
    return static_cast<MacViewHandle>(ch);
}

MacViewHandle mac_radio_create(const char* title, int checked, MacBoolCallback cb, void* user_data) {
    auto* rb = new QRadioButton(title ? QString::fromUtf8(title) : QString());
    rb->setChecked(checked != 0);
    if (cb) {
        QObject::connect(rb, &QRadioButton::toggled, rb, [cb, user_data](bool on) { cb(on ? 1 : 0, user_data); });
    }
    return static_cast<MacViewHandle>(rb);
}

MacViewHandle mac_segmented_create(const char** items, int count, int selected, int dark, MacIndexCallback cb, void* user_data) {
    QStringList segs;
    for (int i = 0; i < count; ++i) {
        if (items && items[i]) segs << QString::fromUtf8(items[i]);
    }
    auto* sc = new MacSegmentedControl(segs, dark != 0);
    Q_UNUSED(selected);
    sc->setProperty("macCenter", true);
    if (cb) {
        QObject::connect(sc, &MacSegmentedControl::segmentChanged, sc, [cb, user_data](int idx, const QString&) {
            cb(idx, user_data);
        });
    }
    return static_cast<MacViewHandle>(sc);
}

MacViewHandle mac_popup_create(const char** items, int count, int selected, MacIndexCallback cb, void* user_data) {
    auto* combo = new QComboBox();
    combo->setObjectName("macPopupButton");
    for (int i = 0; i < count; ++i) {
        if (items && items[i]) combo->addItem(QString::fromUtf8(items[i]));
    }
    if (selected >= 0 && selected < combo->count()) combo->setCurrentIndex(selected);
    if (cb) {
        QObject::connect(combo, QOverload<int>::of(&QComboBox::currentIndexChanged), combo, [cb, user_data](int idx) {
            cb(idx, user_data);
        });
    }
    return static_cast<MacViewHandle>(combo);
}

MacViewHandle mac_slider_create(double min_val, double max_val, double value, MacDoubleCallback cb, void* user_data) {
    auto* sl = new QSlider(Qt::Horizontal);
    sl->setRange(0, 1000);
    sl->setProperty("macMin", min_val);
    sl->setProperty("macMax", max_val);
    double span = (max_val > min_val) ? (max_val - min_val) : 1.0;
    double norm = std::isnan(value) ? 0.0 : std::clamp((value - min_val) / span, 0.0, 1.0);
    sl->setValue(int(std::round(norm * 1000.0)));
    if (cb) {
        QObject::connect(sl, &QSlider::valueChanged, sl, [sl, cb, user_data](int v) {
            double mn = sl->property("macMin").toDouble();
            double mx = sl->property("macMax").toDouble();
            double sp = (mx > mn) ? (mx - mn) : 1.0;
            cb(mn + (v / 1000.0) * sp, user_data);
        });
    }
    return static_cast<MacViewHandle>(sl);
}

MacViewHandle mac_stepper_create(double min_val, double max_val, double value, MacDoubleCallback cb, void* user_data) {
    return mac_stepper_create_step(min_val, max_val, value, 1.0, cb, user_data);
}

MacViewHandle mac_stepper_create_step(double min_val, double max_val, double value, double step, MacDoubleCallback cb, void* user_data) {
    auto* sp = new QDoubleSpinBox();
    sp->setRange(min_val, max_val);
    sp->setSingleStep(step > 0 ? step : 1.0);
    sp->setDecimals(step < 1.0 ? 2 : 0);
    sp->setValue(value);
    sp->setMinimumHeight(30);
    if (cb) {
        QObject::connect(sp, QOverload<double>::of(&QDoubleSpinBox::valueChanged), sp, [cb, user_data](double v) {
            cb(v, user_data);
        });
    }
    return static_cast<MacViewHandle>(sp);
}

MacViewHandle mac_progress_create(double value, int indeterminate) {
    auto* pb = new QProgressBar();
    pb->setTextVisible(false);
    if (indeterminate) {
        pb->setRange(0, 0);
    } else {
        pb->setRange(0, 100);
        pb->setValue(value <= 1.0 ? int(value * 100.0) : int(value));
    }
    return static_cast<MacViewHandle>(pb);
}

MacViewHandle mac_datepicker_create(void) {
    auto* dp = new QDateTimeEdit(QDateTime::currentDateTime());
    dp->setCalendarPopup(true);
    dp->setMinimumHeight(30);
    return static_cast<MacViewHandle>(dp);
}

class ShimColorWell;
class ShimMacColorPanel;
static QPointer<ShimMacColorPanel> g_sharedColorPanel;
static QPointer<ShimColorWell> g_activeColorWell;
static MacTextCallback g_colorPanelCb = nullptr;
static void* g_colorPanelUserData = nullptr;
static bool g_colorPanelSupportsOpacity = true;
static bool g_updatingColorPanel = false;
static int g_activeColorWellKey = -1;
static QString g_activeColorWellKeyStr;

static QString formatMacColorHex(const QColor& c, bool supportsOpacity) {
    if (!c.isValid()) return QString("#007aff");
    if (supportsOpacity && c.alpha() < 255) {
        return c.name(QColor::HexArgb);
    }
    return c.name(QColor::HexRgb);
}

static void drawCheckerboard(QPainter& p, const QRectF& r) {
    const int sq = 5;
    QImage tile(int(std::ceil(r.width())) * 2, int(std::ceil(r.height())) * 2, QImage::Format_ARGB32_Premultiplied);
    tile.setDevicePixelRatio(2.0);
    tile.fill(Qt::transparent);
    QPainter tp(&tile);
    tp.setRenderHint(QPainter::Antialiasing, true);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(0, 0, r.width(), r.height()), 4.0, 4.0);
    tp.fillPath(clip, QColor(255, 255, 255));
    tp.setCompositionMode(QPainter::CompositionMode_SourceIn);
    QColor gray(212, 212, 216);
    for (int y = 0; y < int(std::ceil(r.height())); y += sq) {
        for (int x = 0; x < int(std::ceil(r.width())); x += sq) {
            bool isOdd = ((x / sq + y / sq) % 2 == 1);
            tp.fillRect(QRectF(x, y, sq, sq), isOdd ? gray : QColor(255, 255, 255));
        }
    }
    tp.end();
    p.drawImage(r, tile);
}

class MacColorWheelWidget : public QWidget {
    Q_OBJECT
public:
    explicit MacColorWheelWidget(QWidget* parent = nullptr) : QWidget(parent) {
        setFixedSize(184, 184);
        setCursor(Qt::CrossCursor);
    }

    void setHsv(double h, double s, double v) {
        hue_ = qBound(0.0, h, 359.9);
        sat_ = qBound(0.0, s, 1.0);
        val_ = qBound(0.0, v, 1.0);
        update();
    }

signals:
    void hsChanged(double h, double s);

protected:
    void paintEvent(QPaintEvent*) override {
        ensureWheelImage();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        QRectF r(6, 6, width() - 12, height() - 12);
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.drawImage(r, wheelImg_);

        if (val_ < 0.999) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0, 0, 0, int((1.0 - val_) * 255.0)));
            p.drawEllipse(r);
        }

        // Subtle macOS outer ring (no dark halo)
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(0, 0, 0, 18), 0.75));
        p.drawEllipse(r.adjusted(0.25, 0.25, -0.25, -0.25));

        double rad = hue_ * M_PI / 180.0;
        double dist = sat_ * (r.width() * 0.5);
        QPointF pt(r.center().x() + dist * std::cos(rad),
                   r.center().y() - dist * std::sin(rad));
        p.setPen(QPen(QColor(0, 0, 0, 140), 2.5));
        p.drawEllipse(pt, 5.5, 5.5);
        p.setPen(QPen(Qt::white, 1.8));
        p.drawEllipse(pt, 5.5, 5.5);
    }

    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            pickAt(e->position());
            dragging_ = true;
            e->accept();
        }
    }
    void mouseMoveEvent(QMouseEvent* e) override {
        if (dragging_) {
            pickAt(e->position());
            e->accept();
        }
    }
    void mouseReleaseEvent(QMouseEvent*) override { dragging_ = false; }

private:
    void ensureWheelImage() {
        double dpr = qMax(2.0, devicePixelRatioF() * 2.0);
        int sz = width() - 12;
        int px = int(std::round(sz * dpr));
        if (!wheelImg_.isNull() && wheelImg_.width() == px) return;
        wheelImg_ = QImage(px, px, QImage::Format_ARGB32_Premultiplied);
        wheelImg_.setDevicePixelRatio(dpr);
        wheelImg_.fill(Qt::transparent);
        double rad = px * 0.5;
        for (int y = 0; y < px; ++y) {
            QRgb* row = reinterpret_cast<QRgb*>(wheelImg_.scanLine(y));
            double dy = rad - y;
            for (int x = 0; x < px; ++x) {
                double dx = x - rad;
                double d = std::hypot(dx, dy);
                if (d <= rad) {
                    double deg = std::atan2(dy, dx) * 180.0 / M_PI;
                    if (deg < 0) deg += 360.0;
                    double s = qBound(0.0, d / rad, 1.0);
                    QColor c = QColor::fromHsvF(deg / 360.0, s, 1.0);
                    double aa = 1.8 * dpr;
                    if (d > rad - aa) {
                        int a = int(qBound(0.0, (rad - d) / aa, 1.0) * 255.0);
                        c.setAlpha(a);
                    }
                    row[x] = qPremultiply(c.rgba());
                } else {
                    row[x] = 0;
                }
            }
        }
    }

    void pickAt(const QPointF& pos) {
        QRectF r(6, 6, width() - 12, height() - 12);
        double rad = r.width() * 0.5;
        double dx = pos.x() - r.center().x();
        double dy = r.center().y() - pos.y();
        double d = std::hypot(dx, dy);
        double s = qBound(0.0, d / rad, 1.0);
        double deg = std::atan2(dy, dx) * 180.0 / M_PI;
        if (deg < 0) deg += 360.0;
        hue_ = deg;
        sat_ = s;
        update();
        emit hsChanged(hue_, sat_);
    }

    QImage wheelImg_;
    double hue_ = 210.0;
    double sat_ = 1.0;
    double val_ = 1.0;
    bool dragging_ = false;
};

class MacGradientSlider : public QWidget {
    Q_OBJECT
public:
    explicit MacGradientSlider(int minVal, int maxVal, QWidget* parent = nullptr)
        : QWidget(parent), min_(minVal), max_(maxVal), val_(maxVal) {
        setFixedHeight(20);
        setCursor(Qt::PointingHandCursor);
    }

    void setRange(int minVal, int maxVal) { min_ = minVal; max_ = maxVal; update(); }
    void setValue(int v) { val_ = qBound(min_, v, max_); update(); }
    int value() const { return val_; }

    void setGradient(const QColor& startC, const QColor& endC, bool checkerboard = false) {
        startColor_ = startC;
        endColor_ = endC;
        checkerboard_ = checkerboard;
        rainbow_ = false;
        update();
    }

    void setRainbow(bool enabled) {
        rainbow_ = enabled;
        checkerboard_ = false;
        update();
    }

signals:
    void valueChanged(int v);

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        QRectF track(7, (height() - 6.0) * 0.5, width() - 14, 6.0);
        QPainterPath clip;
        clip.addRoundedRect(track, 3.0, 3.0);

        p.save();
        p.setClipPath(clip);
        if (checkerboard_) {
            const int sq = 4;
            p.fillRect(track, Qt::white);
            QColor g(200, 200, 200);
            for (int y = int(track.top()); y < int(track.bottom()); y += sq) {
                for (int x = int(track.left()); x < int(track.right()); x += sq) {
                    if (((x - int(track.left())) / sq + (y - int(track.top())) / sq) % 2 == 1) {
                        p.fillRect(QRectF(x, y, sq, sq), g);
                    }
                }
            }
        }
        QLinearGradient grad(track.left(), 0, track.right(), 0);
        if (rainbow_) {
            grad.setColorAt(0.00, QColor("#ff0000"));
            grad.setColorAt(0.17, QColor("#ffff00"));
            grad.setColorAt(0.33, QColor("#00ff00"));
            grad.setColorAt(0.50, QColor("#00ffff"));
            grad.setColorAt(0.67, QColor("#0000ff"));
            grad.setColorAt(0.83, QColor("#ff00ff"));
            grad.setColorAt(1.00, QColor("#ff0000"));
        } else {
            grad.setColorAt(0.0, startColor_);
            grad.setColorAt(1.0, endColor_);
        }
        p.fillRect(track, grad);
        p.restore();

        p.setPen(QPen(QColor(0, 0, 0, 42), 1.0));
        p.setBrush(Qt::NoBrush);
        p.drawPath(clip);

        double ratio = (max_ > min_) ? double(val_ - min_) / double(max_ - min_) : 0.0;
        double kx = track.left() + ratio * track.width();
        QPointF kc(kx, track.center().y());

        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 35));
        p.drawEllipse(kc + QPointF(0, 1.0), 7.2, 7.2);

        p.setBrush(Qt::white);
        p.setPen(QPen(QColor(0, 0, 0, 70), 1.0));
        p.drawEllipse(kc, 6.8, 6.8);
    }

    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            dragging_ = true;
            updateFromX(e->position().x());
            e->accept();
        }
    }
    void mouseMoveEvent(QMouseEvent* e) override {
        if (dragging_) {
            updateFromX(e->position().x());
            e->accept();
        }
    }
    void mouseReleaseEvent(QMouseEvent*) override { dragging_ = false; }

private:
    void updateFromX(double x) {
        double left = 7.0;
        double w = qMax(1.0, double(width()) - 14.0);
        double ratio = qBound(0.0, (x - left) / w, 1.0);
        int nv = min_ + int(std::round(ratio * (max_ - min_)));
        if (nv != val_) {
            val_ = nv;
            update();
            emit valueChanged(val_);
        }
    }

    int min_ = 0;
    int max_ = 255;
    int val_ = 255;
    bool dragging_ = false;
    bool checkerboard_ = false;
    bool rainbow_ = false;
    QColor startColor_ = Qt::black;
    QColor endColor_ = Qt::white;
};

class ShimPanelPopUpButton : public QWidget {
    Q_OBJECT
public:
    explicit ShimPanelPopUpButton(const QStringList& items, QWidget* parent = nullptr)
        : QWidget(parent), items_(items) {
        setFixedHeight(26);
        setCursor(Qt::PointingHandCursor);
    }

    int currentIndex() const { return idx_; }

signals:
    void currentIndexChanged(int index);

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        QRectF r = rect().adjusted(0.5, 0.5, -0.5, -1.5);
        QPainterPath pill;
        pill.addRoundedRect(r, 6.0, 6.0);

        // Subtle drop shadow
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 18));
        p.drawRoundedRect(r.translated(0, 1.0), 6.0, 6.0);

        // White macOS button surface + subtle border
        p.setBrush(pressed_ ? QColor("#ececef") : QColor("#ffffff"));
        p.setPen(QPen(QColor(0, 0, 0, 42), 1.0));
        p.drawPath(pill);

        // Right blue chevron badge (#007aff)
        QRectF badge(r.right() - 21.0, r.top() + 3.0, 18.0, r.height() - 6.0);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#007aff"));
        p.drawRoundedRect(badge, 4.5, 4.5);

        // Double white chevrons inside badge
        QPointF c = badge.center();
        p.setPen(QPen(Qt::white, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(Qt::NoBrush);
        QPainterPath up;
        up.moveTo(c.x() - 3.0, c.y() - 1.5);
        up.lineTo(c.x(), c.y() - 4.3);
        up.lineTo(c.x() + 3.0, c.y() - 1.5);
        p.drawPath(up);
        QPainterPath dn;
        dn.moveTo(c.x() - 3.0, c.y() + 1.5);
        dn.lineTo(c.x(), c.y() + 4.3);
        dn.lineTo(c.x() + 3.0, c.y() + 1.5);
        p.drawPath(dn);

        // Current item label
        QRectF textR(r.left() + 10.0, r.top(), r.width() - 36.0, r.height());
        p.setPen(QColor("#1d1d1f"));
        QFont f = font();
        f.setPointSize(11);
        f.setWeight(QFont::Medium);
        p.setFont(f);
        QString label = (idx_ >= 0 && idx_ < items_.size()) ? items_[idx_] : QString();
        p.drawText(textR, Qt::AlignLeft | Qt::AlignVCenter, label);
    }

    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            pressed_ = true;
            update();
            openPopup();
            pressed_ = false;
            update();
            e->accept();
        }
    }

private:
    void openPopup() {
        QMenu menu(this);
        menu.setStyleSheet(
            "QMenu { background: rgba(250,250,252,0.98); border: 1px solid rgba(0,0,0,0.16); border-radius: 9px; padding: 4px; }"
            "QMenu::item { padding: 5px 18px 5px 10px; border-radius: 6px; color: #1d1d1f; font-size: 12px; }"
            "QMenu::item:selected { background: #007aff; color: #ffffff; }"
        );
        for (int i = 0; i < items_.size(); ++i) {
            QString t = (i == idx_ ? QString::fromUtf8("✓  ") : QString("    ")) + items_[i];
            QAction* act = menu.addAction(t);
            QObject::connect(act, &QAction::triggered, this, [this, i]() {
                if (idx_ != i) {
                    idx_ = i;
                    update();
                    emit currentIndexChanged(idx_);
                }
            });
        }
        menu.setMinimumWidth(width());
        menu.exec(mapToGlobal(QPoint(0, height() + 2)));
    }

    QStringList items_;
    int idx_ = 0;
    bool pressed_ = false;
};

class ShimMacColorPanel : public QDialog {
    Q_OBJECT
public:
    explicit ShimMacColorPanel(QWidget* parent = nullptr)
        : QDialog(parent, Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint) {
        setAttribute(Qt::WA_TranslucentBackground, true);
        setFixedSize(284, 412);

        auto* outer = new QVBoxLayout(this);
        outer->setContentsMargins(8, 8, 8, 8);

        auto* card = new QFrame(this);
        card->setObjectName("macColorPanelCard");
        card->setStyleSheet(
            "#macColorPanelCard { background: #f2f2f4; border: 1px solid rgba(0,0,0,0.18); border-radius: 12px; }"
            "QLabel { color: #1d1d1f; font-size: 12px; }"
            "QLineEdit { background: #ffffff; color: #1d1d1f; border: 1px solid rgba(0,0,0,0.16); border-radius: 6px; padding: 3px 8px; font-family: monospace; font-size: 12px; }"
            "QLineEdit:focus { border: 1.5px solid #007aff; }"
            "QComboBox { background: #ffffff; color: #1d1d1f; border: 1px solid rgba(0,0,0,0.16); border-radius: 6px; padding: 3px 8px; font-size: 12px; }"
        );
        auto* shadow = new QGraphicsDropShadowEffect(card);
        shadow->setBlurRadius(22);
        shadow->setOffset(0, 6);
        shadow->setColor(QColor(0, 0, 0, 80));
        card->setGraphicsEffect(shadow);
        outer->addWidget(card);

        auto* lay = new QVBoxLayout(card);
        lay->setContentsMargins(12, 8, 12, 12);
        lay->setSpacing(8);

        auto* titleRow = new QHBoxLayout();
        titleRow->setContentsMargins(0, 0, 0, 0);
        auto* closeDot = new TrafficLightButton("#FF5F57", "#E0443E", "x", "#4D0000", card);
        closeDot->setAttribute(Qt::WA_Hover, true);
        closeDot->setMouseTracking(true);
        closeDot->installEventFilter(this);
        closeDot_ = closeDot;
        QObject::connect(closeDot, &QPushButton::clicked, this, &QDialog::hide);
        titleLbl_ = new QLabel("Colors", card);
        titleLbl_->setAlignment(Qt::AlignCenter);
        titleLbl_->setStyleSheet("font-weight: 600; font-size: 12px; color: #1d1d1f;");
        titleRow->addWidget(closeDot);
        titleRow->addStretch(1);
        titleRow->addWidget(titleLbl_);
        titleRow->addStretch(1);
        titleRow->addSpacing(12);
        lay->addLayout(titleRow);

        auto* modeSeg = new QHBoxLayout();
        modeSeg->setSpacing(4);
        const char* modes[3] = {"Wheel", "Sliders", "Palettes"};
        for (int i = 0; i < 3; ++i) {
            auto* b = new QPushButton(modes[i], card);
            b->setCheckable(true);
            b->setChecked(i == 0);
            b->setCursor(Qt::PointingHandCursor);
            b->setStyleSheet(
                "QPushButton { background: transparent; color: #3c3c43; border: none; border-radius: 6px; padding: 4px 10px; font-size: 11px; font-weight: 500; }"
                "QPushButton:checked { background: #ffffff; color: #1d1d1f; border: 1px solid rgba(0,0,0,0.12); }"
            );
            modeBtns_[i] = b;
            QObject::connect(b, &QPushButton::clicked, this, [this, i]() { setMode(i); });
            modeSeg->addWidget(b);
        }
        lay->addLayout(modeSeg);

        pages_ = new QWidget(card);
        auto* pageHost = new QVBoxLayout(pages_);
        pageHost->setContentsMargins(0, 0, 0, 0);

        pageWheel_ = new QWidget(pages_);
        auto* pwLay = new QVBoxLayout(pageWheel_);
        pwLay->setContentsMargins(0, 0, 0, 0);
        pwLay->setSpacing(6);
        wheel_ = new MacColorWheelWidget(pageWheel_);
        pwLay->addWidget(wheel_, 0, Qt::AlignHCenter);
        auto* valRow = new QHBoxLayout();
        valSlider_ = new MacGradientSlider(0, 100, pageWheel_);
        valSlider_->setValue(100);
        valRow->addWidget(new QLabel("Brightness", pageWheel_));
        valRow->addWidget(valSlider_, 1);
        pwLay->addLayout(valRow);
        pageHost->addWidget(pageWheel_);

        pageSliders_ = new QWidget(pages_);
        auto* psLay = new QVBoxLayout(pageSliders_);
        psLay->setContentsMargins(0, 4, 0, 4);
        psLay->setSpacing(8);

        sliderSpaceBtn_ = new ShimPanelPopUpButton({"RGB Sliders", "HSB Sliders", "Grayscale"}, pageSliders_);
        psLay->addWidget(sliderSpaceBtn_);

        auto makeChannel = [&](const char* name, QLabel*& nameLbl, MacGradientSlider*& sl, QLabel*& val) {
            auto* row = new QHBoxLayout();
            nameLbl = new QLabel(name, pageSliders_);
            nameLbl->setFixedWidth(56);
            sl = new MacGradientSlider(0, 255, pageSliders_);
            val = new QLabel("255", pageSliders_);
            val->setFixedWidth(36);
            val->setAlignment(Qt::AlignCenter);
            val->setStyleSheet("background: #ffffff; border: 1px solid rgba(0,0,0,0.14); border-radius: 5px; padding: 2px 4px; font-size: 11px;");
            row->addWidget(nameLbl);
            row->addWidget(sl, 1);
            row->addWidget(val);
            psLay->addLayout(row);
        };
        makeChannel("Red", c1Lbl_, c1Slider_, c1Val_);
        makeChannel("Green", c2Lbl_, c2Slider_, c2Val_);
        makeChannel("Blue", c3Lbl_, c3Slider_, c3Val_);

        auto* hexRow = new QHBoxLayout();
        hexRow->addWidget(new QLabel("Hex Color #", pageSliders_));
        hexEdit_ = new QLineEdit(pageSliders_);
        hexEdit_->setPlaceholderText("007aff");
        hexRow->addWidget(hexEdit_, 1);
        psLay->addLayout(hexRow);
        psLay->addStretch(1);
        pageSliders_->hide();
        pageHost->addWidget(pageSliders_);

        pagePalettes_ = new QWidget(pages_);
        auto* ppGrid = new QGridLayout(pagePalettes_);
        ppGrid->setContentsMargins(4, 8, 4, 8);
        ppGrid->setSpacing(6);
        static const char* kCrayons[24] = {
            "#ff3b30", "#ff9500", "#ffcc00", "#34c759", "#00c7be", "#007aff",
            "#5856d6", "#af52de", "#ff2d55", "#a2845e", "#8e8e93", "#1d1d1f",
            "#ff6961", "#ffb340", "#ffd426", "#30d158", "#66d4cf", "#409cff",
            "#7d7aff", "#da8fff", "#ff6482", "#c7a987", "#d1d1d6", "#ffffff"
        };
        for (int i = 0; i < 24; ++i) {
            QColor sw(kCrayons[i]);
            auto* b = new QPushButton(pagePalettes_);
            b->setFixedSize(33, 26);
            b->setCursor(Qt::PointingHandCursor);
            b->setStyleSheet(QString("background: %1; border: 1px solid rgba(0,0,0,0.2); border-radius: 6px;").arg(kCrayons[i]));
            QObject::connect(b, &QPushButton::clicked, this, [this, sw]() {
                QColor out = sw;
                out.setAlpha(supportsOpacity_ ? opacitySlider_->value() : 255);
                applyColor(out, true);
            });
            ppGrid->addWidget(b, i / 6, i % 6);
        }
        pagePalettes_->hide();
        pageHost->addWidget(pagePalettes_);
        lay->addWidget(pages_, 1);

        opacityRow_ = new QWidget(card);
        auto* opLay = new QHBoxLayout(opacityRow_);
        opLay->setContentsMargins(0, 0, 0, 0);
        opLay->addWidget(new QLabel("Opacity", opacityRow_));
        opacitySlider_ = new MacGradientSlider(0, 255, opacityRow_);
        opacitySlider_->setValue(255);
        opacityLbl_ = new QLabel("100%", opacityRow_);
        opacityLbl_->setFixedWidth(40);
        opacityLbl_->setAlignment(Qt::AlignCenter);
        opacityLbl_->setStyleSheet("background: #ffffff; border: 1px solid rgba(0,0,0,0.14); border-radius: 5px; padding: 2px 4px; font-size: 11px;");
        opLay->addWidget(opacitySlider_, 1);
        opLay->addWidget(opacityLbl_);
        lay->addWidget(opacityRow_);

        // Bottom macOS NSColorPanel Favorites bar: [Active Swatch] [+] [6 favorite slots]
        auto* bottomRow = new QHBoxLayout();
        bottomRow->setSpacing(5);
        previewChip_ = new QLabel(card);
        previewChip_->setFixedSize(34, 24);
        previewChip_->setStyleSheet("background: #007aff; border: 1px solid rgba(0,0,0,0.22); border-radius: 5px;");
        bottomRow->addWidget(previewChip_);

        auto* eyedropperBtn = new QPushButton(QString::fromUtf8("⌖"), card);
        eyedropperBtn->setFixedSize(22, 22);
        eyedropperBtn->setCursor(Qt::PointingHandCursor);
        eyedropperBtn->setToolTip("Sample color from screen (Eyedropper)");
        eyedropperBtn->setStyleSheet("QPushButton { background: #ffffff; color: #1d1d1f; border: 1px solid rgba(0,0,0,0.18); border-radius: 5px; font-size: 13px; }");
        QObject::connect(eyedropperBtn, &QPushButton::clicked, this, [this]() {
            samplingScreen_ = true;
            setCursor(Qt::CrossCursor);
            grabMouse(Qt::CrossCursor);
        });
        bottomRow->addWidget(eyedropperBtn);

        auto* addFavBtn = new QPushButton("+", card);
        addFavBtn->setFixedSize(22, 22);
        addFavBtn->setCursor(Qt::PointingHandCursor);
        addFavBtn->setToolTip("Save current color to Favorites");
        addFavBtn->setStyleSheet("QPushButton { background: #ffffff; color: #1d1d1f; border: 1px solid rgba(0,0,0,0.18); border-radius: 5px; font-weight: 600; }");
        bottomRow->addWidget(addFavBtn);

        static const char* kInitFavs[6] = {"#007aff", "#34c759", "#ff9500", "#ff3b30", "#af52de", "#ffffff"};
        for (int i = 0; i < 6; ++i) {
            favColors_[i] = QColor(kInitFavs[i]);
            auto* fb = new QPushButton(card);
            fb->setFixedSize(22, 22);
            fb->setCursor(Qt::PointingHandCursor);
            fb->setStyleSheet(QString("background: %1; border: 1px solid rgba(0,0,0,0.2); border-radius: 4px;").arg(kInitFavs[i]));
            QObject::connect(fb, &QPushButton::clicked, this, [this, i]() {
                QColor out = favColors_[i];
                if (!supportsOpacity_) out.setAlpha(255);
                applyColor(out, true);
            });
            favBtns_[i] = fb;
            bottomRow->addWidget(fb);
        }
        QObject::connect(addFavBtn, &QPushButton::clicked, this, [this]() {
            favColors_[nextFavIdx_] = color_;
            favBtns_[nextFavIdx_]->setStyleSheet(
                QString("background: %1; border: 1px solid rgba(0,0,0,0.22); border-radius: 4px;")
                    .arg(color_.name(QColor::HexArgb)));
            nextFavIdx_ = (nextFavIdx_ + 1) % 6;
        });
        bottomRow->addStretch(1);
        lay->addLayout(bottomRow);

        QObject::connect(wheel_, &MacColorWheelWidget::hsChanged, this, [this](double h, double s) {
            double v = valSlider_->value() / 100.0;
            QColor c = QColor::fromHsvF(h / 360.0, s, v);
            c.setAlpha(supportsOpacity_ ? opacitySlider_->value() : 255);
            applyColor(c, true);
        });
        QObject::connect(valSlider_, &MacGradientSlider::valueChanged, this, [this](int val) {
            if (syncing_) return;
            float h = 0, s = 0, v = 0, a = 1;
            color_.getHsvF(&h, &s, &v, &a);
            if (h < 0) h = 0;
            QColor c = QColor::fromHsvF(h, s, val / 100.0);
            c.setAlpha(supportsOpacity_ ? opacitySlider_->value() : 255);
            applyColor(c, true);
        });
        QObject::connect(sliderSpaceBtn_, &ShimPanelPopUpButton::currentIndexChanged, this, [this](int idx) {
            sliderSpace_ = idx;
            applyColor(color_, false);
        });
        auto onSliderChanged = [this]() {
            if (syncing_) return;
            int a = supportsOpacity_ ? opacitySlider_->value() : 255;
            QColor c;
            if (sliderSpace_ == 0) {
                c = QColor(c1Slider_->value(), c2Slider_->value(), c3Slider_->value(), a);
            } else if (sliderSpace_ == 1) {
                c = QColor::fromHsvF(c1Slider_->value() / 360.0, c2Slider_->value() / 100.0, c3Slider_->value() / 100.0);
                c.setAlpha(a);
            } else {
                int g = c1Slider_->value();
                c = QColor(g, g, g, a);
            }
            applyColor(c, true);
        };
        QObject::connect(c1Slider_, &MacGradientSlider::valueChanged, this, onSliderChanged);
        QObject::connect(c2Slider_, &MacGradientSlider::valueChanged, this, onSliderChanged);
        QObject::connect(c3Slider_, &MacGradientSlider::valueChanged, this, onSliderChanged);
        QObject::connect(opacitySlider_, &MacGradientSlider::valueChanged, this, [this](int a) {
            if (syncing_) return;
            QColor c = color_;
            c.setAlpha(a);
            applyColor(c, true);
        });
        QObject::connect(hexEdit_, &QLineEdit::editingFinished, this, [this]() {
            if (syncing_) return;
            QString t = hexEdit_->text().trimmed();
            if (!t.startsWith('#')) t = "#" + t;
            QColor c(t);
            if (c.isValid()) {
                if (!supportsOpacity_) c.setAlpha(255);
                applyColor(c, true);
            }
        });
    }

    void configure(const QColor& c, bool supportsOpacity) {
        supportsOpacity_ = supportsOpacity;
        opacityRow_->setVisible(supportsOpacity);
        applyColor(c, false);
        syncPanelFocusAppearance(true);
    }

    void syncPanelFocusAppearance(bool appActive) {
        if (lastAppActive_ == appActive) return;
        lastAppActive_ = appActive;
        if (closeDot_) closeDot_->setActiveMix(appActive ? 1.0 : 0.0);
        if (titleLbl_) {
            titleLbl_->setStyleSheet(QString("font-weight: 600; font-size: 12px; color: %1;")
                                         .arg(appActive ? "#1d1d1f" : "#8e8e93"));
        }
    }

signals:
    void currentColorChanged(const QColor& c);

protected:
    bool eventFilter(QObject* obj, QEvent* e) override {
        if (obj == closeDot_) {
            if (e->type() == QEvent::Enter || e->type() == QEvent::HoverEnter || e->type() == QEvent::HoverMove) {
                closeDot_->setGlyphOpacity(1.0);
                closeDot_->setHoveredState(true);
            } else if (e->type() == QEvent::Leave || e->type() == QEvent::HoverLeave) {
                closeDot_->setGlyphOpacity(0.0);
                closeDot_->setHoveredState(false);
            }
        }
        return QDialog::eventFilter(obj, e);
    }

    void changeEvent(QEvent* e) override {
        if (e->type() == QEvent::ActivationChange) {
            if (isActiveWindow()) {
                syncAppWindowsActivation();
                QString appTitle = QString("SwiftUI Window");
                ShimMenu* mm = getActiveMainMenu();
                if (g_activeShimApp && !g_activeShimApp->windows.empty()) {
                    if (auto* w = g_activeShimApp->windows.back()) {
                        appTitle = w->windowTitle();
                        if (w->windowMenu()) mm = w->windowMenu();
                    }
                }
                if (mm) publishGlobalMenuDBus(appTitle, mm);
            } else {
                QTimer::singleShot(120, this, []() {
                    syncAppWindowsActivation();
                    if (QApplication::activeWindow() == nullptr) {
                        clearGlobalMenuDBus();
                    }
                });
            }
        }
        QDialog::changeEvent(e);
    }

    void hideEvent(QHideEvent* e) override {
        QDialog::hideEvent(e);
        syncAppWindowsActivation();
    }

    void mousePressEvent(QMouseEvent* e) override {
        if (samplingScreen_) {
            samplingScreen_ = false;
            releaseMouse();
            unsetCursor();
            if (e->button() == Qt::LeftButton) {
                QPoint gp = e->globalPosition().toPoint();
                if (QScreen* scr = QGuiApplication::screenAt(gp) ? QGuiApplication::screenAt(gp) : QGuiApplication::primaryScreen()) {
                    QImage img = scr->grabWindow(0, gp.x(), gp.y(), 1, 1).toImage();
                    if (!img.isNull()) {
                        QColor sampled = img.pixelColor(0, 0);
                        if (sampled.isValid()) {
                            sampled.setAlpha(supportsOpacity_ ? opacitySlider_->value() : 255);
                            applyColor(sampled, true);
                        }
                    }
                }
            }
            e->accept();
            return;
        }
        if (e->button() == Qt::LeftButton) {
            if (windowHandle() && windowHandle()->startSystemMove()) {
                e->accept();
                return;
            }
            draggingWin_ = true;
            dragStart_ = e->globalPosition().toPoint() - frameGeometry().topLeft();
            e->accept();
            return;
        }
        QDialog::mousePressEvent(e);
    }
    void mouseMoveEvent(QMouseEvent* e) override {
        if (draggingWin_) {
            move(e->globalPosition().toPoint() - dragStart_);
            e->accept();
            return;
        }
        QDialog::mouseMoveEvent(e);
    }
    void mouseReleaseEvent(QMouseEvent*) override { draggingWin_ = false; }

private:
    void setMode(int m) {
        for (int i = 0; i < 3; ++i) modeBtns_[i]->setChecked(i == m);
        pageWheel_->setVisible(m == 0);
        pageSliders_->setVisible(m == 1);
        pagePalettes_->setVisible(m == 2);
    }

    void applyColor(const QColor& c, bool emitSignal) {
        if (!c.isValid()) return;
        syncing_ = true;
        color_ = c;
        if (!supportsOpacity_) color_.setAlpha(255);

        float h = 0, s = 0, v = 0, a = 1;
        color_.getHsvF(&h, &s, &v, &a);
        if (h < 0) h = 0;
        wheel_->setHsv(h * 360.0, s, v);
        valSlider_->setValue(int(std::round(v * 100.0)));
        valSlider_->setGradient(Qt::black, QColor::fromHsvF(h, s, 1.0));

        if (sliderSpace_ == 0) {
            c1Lbl_->setText("Red"); c2Lbl_->setText("Green"); c3Lbl_->setText("Blue");
            c2Lbl_->setVisible(true); c2Slider_->setVisible(true); c2Val_->setVisible(true);
            c3Lbl_->setVisible(true); c3Slider_->setVisible(true); c3Val_->setVisible(true);
            c1Slider_->setRange(0, 255); c2Slider_->setRange(0, 255); c3Slider_->setRange(0, 255);
            c1Slider_->setValue(color_.red());
            c2Slider_->setValue(color_.green());
            c3Slider_->setValue(color_.blue());
            c1Slider_->setGradient(QColor(0, color_.green(), color_.blue()), QColor(255, color_.green(), color_.blue()));
            c2Slider_->setGradient(QColor(color_.red(), 0, color_.blue()), QColor(color_.red(), 255, color_.blue()));
            c3Slider_->setGradient(QColor(color_.red(), color_.green(), 0), QColor(color_.red(), color_.green(), 255));
            c1Val_->setText(QString::number(color_.red()));
            c2Val_->setText(QString::number(color_.green()));
            c3Val_->setText(QString::number(color_.blue()));
        } else if (sliderSpace_ == 1) {
            c1Lbl_->setText("Hue"); c2Lbl_->setText("Sat"); c3Lbl_->setText("Bright");
            c2Lbl_->setVisible(true); c2Slider_->setVisible(true); c2Val_->setVisible(true);
            c3Lbl_->setVisible(true); c3Slider_->setVisible(true); c3Val_->setVisible(true);
            c1Slider_->setRange(0, 359); c2Slider_->setRange(0, 100); c3Slider_->setRange(0, 100);
            int hDeg = int(std::round(h * 360.0)) % 360;
            int sPct = int(std::round(s * 100.0));
            int vPct = int(std::round(v * 100.0));
            c1Slider_->setValue(hDeg);
            c2Slider_->setValue(sPct);
            c3Slider_->setValue(vPct);
            c1Slider_->setRainbow(true);
            c2Slider_->setGradient(QColor::fromHsvF(h, 0.0, v), QColor::fromHsvF(h, 1.0, v));
            c3Slider_->setGradient(Qt::black, QColor::fromHsvF(h, s, 1.0));
            c1Val_->setText(QString("%1°").arg(hDeg));
            c2Val_->setText(QString("%1%").arg(sPct));
            c3Val_->setText(QString("%1%").arg(vPct));
        } else {
            c1Lbl_->setText("Gray");
            c2Lbl_->setVisible(false); c2Slider_->setVisible(false); c2Val_->setVisible(false);
            c3Lbl_->setVisible(false); c3Slider_->setVisible(false); c3Val_->setVisible(false);
            int gVal = qGray(color_.rgb());
            c1Slider_->setRange(0, 255);
            c1Slider_->setValue(gVal);
            c1Slider_->setGradient(Qt::black, Qt::white);
            c1Val_->setText(QString::number(gVal));
        }

        opacitySlider_->setValue(color_.alpha());
        QColor op0 = color_; op0.setAlpha(0);
        QColor op1 = color_; op1.setAlpha(255);
        opacitySlider_->setGradient(op0, op1, true);
        opacityLbl_->setText(QString("%1%").arg(int(std::round(color_.alpha() * 100.0 / 255.0))));

        QString hex = formatMacColorHex(color_, supportsOpacity_);
        hexEdit_->setText(hex.mid(1));
        previewChip_->setStyleSheet(QString("background: %1; border: 1px solid rgba(0,0,0,0.22); border-radius: 5px;")
                                        .arg(color_.name(QColor::HexArgb)));
        syncing_ = false;
        if (emitSignal) emit currentColorChanged(color_);
    }

    QColor color_ = QColor("#007aff");
    bool supportsOpacity_ = true;
    bool syncing_ = false;
    bool draggingWin_ = false;
    bool samplingScreen_ = false;
    bool lastAppActive_ = true;
    int sliderSpace_ = 0;
    int nextFavIdx_ = 0;
    QPoint dragStart_;
    QPushButton* modeBtns_[3] = {nullptr, nullptr, nullptr};
    TrafficLightButton* closeDot_ = nullptr;
    QLabel* titleLbl_ = nullptr;
    QWidget* pages_ = nullptr;
    QWidget* pageWheel_ = nullptr;
    QWidget* pageSliders_ = nullptr;
    QWidget* pagePalettes_ = nullptr;
    MacColorWheelWidget* wheel_ = nullptr;
    MacGradientSlider* valSlider_ = nullptr;
    ShimPanelPopUpButton* sliderSpaceBtn_ = nullptr;
    QLabel* c1Lbl_ = nullptr; QLabel* c2Lbl_ = nullptr; QLabel* c3Lbl_ = nullptr;
    MacGradientSlider* c1Slider_ = nullptr; MacGradientSlider* c2Slider_ = nullptr; MacGradientSlider* c3Slider_ = nullptr;
    QLabel* c1Val_ = nullptr; QLabel* c2Val_ = nullptr; QLabel* c3Val_ = nullptr;
    QLineEdit* hexEdit_ = nullptr;
    QWidget* opacityRow_ = nullptr;
    MacGradientSlider* opacitySlider_ = nullptr;
    QLabel* opacityLbl_ = nullptr;
    QLabel* previewChip_ = nullptr;
    QColor favColors_[6];
    QPushButton* favBtns_[6] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
};

extern "C++" {
static bool isAppUtilityWindowActive() {
    return !g_sharedColorPanel.isNull()
        && g_sharedColorPanel->isVisible()
        && g_sharedColorPanel->isActiveWindow();
}

static void syncAppWindowsActivation() {
    static bool inSync = false;
    if (inSync) return;
    inSync = true;
    bool appActive = (QApplication::activeWindow() != nullptr);
    for (ShimWindow* w : g_liveWindows) {
        if (w) w->syncFocusAppearance();
    }
    if (!g_sharedColorPanel.isNull() && g_sharedColorPanel->isVisible()) {
        g_sharedColorPanel->syncPanelFocusAppearance(appActive);
    }
    inSync = false;
}
}

class ShimColorWell : public QWidget {
    Q_OBJECT
public:
    ShimColorWell(const QColor& initial, bool supportsOpacity, int styleMode, MacTextCallback cb, void* userData)
        : QWidget(nullptr), color_(initial), supportsOpacity_(supportsOpacity), styleMode_(styleMode), cb_(cb), userData_(userData) {
        setFixedSize(styleMode_ == 1 ? 66 : 46, 26);
        setCursor(Qt::PointingHandCursor);
        if (styleMode_ == 1) {
            setToolTip("Click swatch for quick palette, or palette button for NSColorPanel");
        } else if (styleMode_ == 2) {
            setToolTip("Click for quick color popover (.minimal)");
        } else {
            setToolTip("Click to open Colors panel (.default)");
        }
        QObject::connect(this, &QObject::destroyed, [this]() {
            if (g_activeColorWell.data() == this) {
                g_activeColorWell = nullptr;
            }
            if (g_colorPanelUserData == userData_) {
                g_colorPanelCb = nullptr;
                g_colorPanelUserData = nullptr;
            }
        });
    }

    void setWellKey(int k) {
        wellKey_ = k;
        if (k >= 0 && k == g_activeColorWellKey && g_activeColorWellKeyStr.isEmpty()
            && !g_sharedColorPanel.isNull() && g_sharedColorPanel->isVisible()) {
            g_activeColorWell = this;
            g_colorPanelCb = cb_;
            g_colorPanelUserData = userData_;
            g_colorPanelSupportsOpacity = supportsOpacity_;
        }
    }

    void setWellKeyStr(const QString& keyStr) {
        wellKeyStr_ = keyStr;
        if (!keyStr.isEmpty() && keyStr == g_activeColorWellKeyStr
            && !g_sharedColorPanel.isNull() && g_sharedColorPanel->isVisible()) {
            g_activeColorWell = this;
            g_colorPanelCb = cb_;
            g_colorPanelUserData = userData_;
            g_colorPanelSupportsOpacity = supportsOpacity_;
        }
    }

    void setColorFromUI(const QColor& c, bool emitCb) {
        if (!c.isValid()) return;
        color_ = c;
        if (!supportsOpacity_) color_.setAlpha(255);
        update();
        if (emitCb && cb_) {
            QByteArray utf8 = formatMacColorHex(color_, supportsOpacity_).toUtf8();
            cb_(utf8.constData(), userData_);
        }
    }

    QColor currentColor() const { return color_; }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform, true);

        QRectF full = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        QPainterPath framePath;
        framePath.addRoundedRect(full, 6.0, 6.0);
        p.fillPath(framePath, QColor(246, 246, 248));

        if (styleMode_ != 1) {
            QRectF sw = full.adjusted(2.5, 2.5, -2.5, -2.5);
            if (color_.alpha() < 255) drawCheckerboard(p, sw);
            QPainterPath swPath;
            swPath.addRoundedRect(sw, 4.0, 4.0);
            p.fillPath(swPath, color_);
            p.setPen(QPen(QColor(0, 0, 0, 20), 0.75));
            p.drawPath(swPath);
            p.setPen(QPen(QColor(0, 0, 0, 46), 1.0));
            p.drawPath(framePath);
            return;
        }

        // Expanded macOS NSColorWell: [swatch | color-wheel button]
        QRectF swRect(full.left() + 2.5, full.top() + 2.5, 39.0, full.height() - 5.0);
        if (color_.alpha() < 255) drawCheckerboard(p, swRect);
        QPainterPath swPath;
        swPath.addRoundedRect(swRect, 4.0, 4.0);
        p.fillPath(swPath, color_);
        p.setPen(QPen(QColor(0, 0, 0, 20), 0.75));
        p.drawPath(swPath);

        // Divider
        double divX = full.right() - 21.0;
        p.setPen(QPen(QColor(0, 0, 0, 32), 1.0));
        p.drawLine(QPointF(divX, full.top() + 3.5), QPointF(divX, full.bottom() - 3.5));

        // Mini color wheel icon on the right segment
        QPointF center(divX + 10.5, full.center().y());
        QConicalGradient grad(center, 0);
        grad.setColorAt(0.00, QColor("#ff3b30"));
        grad.setColorAt(0.17, QColor("#ff9500"));
        grad.setColorAt(0.33, QColor("#ffcc00"));
        grad.setColorAt(0.50, QColor("#34c759"));
        grad.setColorAt(0.67, QColor("#007aff"));
        grad.setColorAt(0.83, QColor("#af52de"));
        grad.setColorAt(1.00, QColor("#ff3b30"));
        p.setPen(Qt::NoPen);
        p.setBrush(grad);
        p.drawEllipse(center, 6.0, 6.0);
        p.setBrush(QColor(246, 246, 248));
        p.drawEllipse(center, 2.3, 2.3);

        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(0, 0, 0, 46), 1.0));
        p.drawPath(framePath);
    }

    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            if (styleMode_ == 2 || (styleMode_ == 1 && e->position().x() < width() - 22)) {
                openQuickPopover();
            } else {
                openSharedColorPanel();
            }
            e->accept();
            return;
        }
        QWidget::mousePressEvent(e);
    }

private:
    void openSharedColorPanel() {
        g_activeColorWell = this;
        g_activeColorWellKey = wellKey_;
        g_activeColorWellKeyStr = wellKeyStr_;
        g_colorPanelCb = cb_;
        g_colorPanelUserData = userData_;
        g_colorPanelSupportsOpacity = supportsOpacity_;

        if (g_sharedColorPanel.isNull()) {
            g_sharedColorPanel = new ShimMacColorPanel(window());
            QObject::connect(g_sharedColorPanel.data(), &ShimMacColorPanel::currentColorChanged,
                             g_sharedColorPanel.data(), [](const QColor& c) {
                if (g_updatingColorPanel || !c.isValid()) return;
                QColor out = c;
                if (!g_colorPanelSupportsOpacity) out.setAlpha(255);
                if (!g_activeColorWell.isNull()) {
                    g_activeColorWell->setColorFromUI(out, false);
                }
                if (g_colorPanelCb) {
                    QByteArray utf8 = formatMacColorHex(out, g_colorPanelSupportsOpacity).toUtf8();
                    g_colorPanelCb(utf8.constData(), g_colorPanelUserData);
                }
            });
            QObject::connect(g_sharedColorPanel.data(), &QDialog::finished,
                             g_sharedColorPanel.data(), [](int) {
                g_colorPanelCb = nullptr;
                g_colorPanelUserData = nullptr;
            });
        }

        g_updatingColorPanel = true;
        g_sharedColorPanel->configure(color_, supportsOpacity_);
        g_updatingColorPanel = false;
        g_sharedColorPanel->move(mapToGlobal(QPoint(width() + 10, -20)));
        g_sharedColorPanel->show();
        g_sharedColorPanel->raise();
        g_sharedColorPanel->activateWindow();
    }

    void openQuickPopover() {
        auto* menu = new QMenu(this);
        menu->setAttribute(Qt::WA_DeleteOnClose, true);
        menu->setStyleSheet(
            "QMenu { background: rgba(250,250,252,0.98); border: 1px solid rgba(0,0,0,0.16); border-radius: 10px; padding: 6px; }"
            "QMenu::item { padding: 5px 10px; border-radius: 6px; color: #1d1d1f; }"
            "QMenu::item:selected { background: #007aff; color: #ffffff; }"
        );

        auto* gridWidget = new QWidget(menu);
        auto* grid = new QGridLayout(gridWidget);
        grid->setContentsMargins(4, 4, 4, 4);
        grid->setSpacing(4);

        static const char* kSwatches[24] = {
            "#ff3b30", "#ff9500", "#ffcc00", "#34c759", "#00c7be", "#007aff",
            "#5856d6", "#af52de", "#ff2d55", "#a2845e", "#8e8e93", "#1d1d1f",
            "#ff8a80", "#ffd180", "#ffff8d", "#b9f6ca", "#80d8ff", "#82b1ff",
            "#b388ff", "#ea80fc", "#ff80ab", "#d7ccc8", "#e5e5ea", "#ffffff"
        };
        for (int i = 0; i < 24; ++i) {
            QColor swCol(kSwatches[i]);
            auto* sb = new QPushButton(gridWidget);
            sb->setFixedSize(20, 20);
            sb->setCursor(Qt::PointingHandCursor);
            sb->setStyleSheet(QString("background: %1; border: 1px solid rgba(0,0,0,0.22); border-radius: 4px;").arg(kSwatches[i]));
            QObject::connect(sb, &QPushButton::clicked, menu, [this, menu, swCol]() {
                setColorFromUI(swCol, true);
                menu->close();
            });
            grid->addWidget(sb, i / 6, i % 6);
        }

        auto* wa = new QWidgetAction(menu);
        wa->setDefaultWidget(gridWidget);
        menu->addAction(wa);
        menu->addSeparator();
        QAction* showColors = menu->addAction("Show Colors...");
        QObject::connect(showColors, &QAction::triggered, this, [this]() {
            openSharedColorPanel();
        });
        menu->popup(mapToGlobal(QPoint(0, height() + 4)));
    }

    QColor color_;
    bool supportsOpacity_;
    int styleMode_;
    MacTextCallback cb_;
    void* userData_;
    int wellKey_ = -1;
    QString wellKeyStr_;
};

void mac_colorwell_set_key(MacViewHandle well, int key) {
    if (auto* cw = qobject_cast<ShimColorWell*>(static_cast<QWidget*>(well))) {
        cw->setWellKey(key);
    }
}

void mac_colorwell_set_key_str(MacViewHandle well, const char* key) {
    if (auto* cw = qobject_cast<ShimColorWell*>(static_cast<QWidget*>(well))) {
        cw->setWellKeyStr(key ? QString::fromUtf8(key) : QString());
    }
}

MacViewHandle mac_colorwell_create_ex(const char* hex_color, int supports_opacity, int style_mode, MacTextCallback cb, void* user_data) {
    QColor initial(hex_color ? QString::fromUtf8(hex_color) : QString("#007aff"));
    if (!initial.isValid()) initial = QColor("#007aff");
    if (!supports_opacity) initial.setAlpha(255);
    auto* well = new ShimColorWell(initial, supports_opacity != 0, style_mode, cb, user_data);
    return static_cast<MacViewHandle>(well);
}

MacViewHandle mac_colorwell_create(const char* hex_color, MacTextCallback cb, void* user_data) {
    return mac_colorwell_create_ex(hex_color, 1, 1, cb, user_data);
}

MacViewHandle mac_color_view_create(const char* hex_color) {
    QColor col(hex_color ? QString::fromUtf8(hex_color) : QString("#007aff"));
    if (!col.isValid()) col = QColor("#007aff");
    auto* w = new QWidget();
    w->setProperty("macFullWidth", true);
    w->setMinimumSize(64, 36);
    w->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::MinimumExpanding);
    w->setAutoFillBackground(true);
    QPalette pal = w->palette();
    pal.setColor(QPalette::Window, col);
    w->setPalette(pal);
    return static_cast<MacViewHandle>(w);
}

MacViewHandle mac_outline_create(const char** items, int count, MacIndexCallback cb, void* user_data) {
    auto* lw = new QListWidget();
    lw->setFocusPolicy(Qt::NoFocus);
    lw->setFrameShape(QFrame::NoFrame);
    lw->setUniformItemSizes(true);
    QObject::connect(lw, &QListWidget::itemSelectionChanged, lw, [lw]() {
        lw->update();
        if (lw->viewport()) lw->viewport()->update();
    });
    for (int i = 0; i < count; ++i) {
        if (items && items[i]) lw->addItem(QString::fromUtf8(items[i]));
    }
    if (lw->count() > 0) lw->setCurrentRow(0);
    new OverlayScrollWatcher(lw);
    if (cb) {
        QObject::connect(lw, &QListWidget::currentRowChanged, lw, [cb, user_data](int row) {
            cb(row, user_data);
        });
    }
    return static_cast<MacViewHandle>(lw);
}

MacViewHandle mac_outline_add_item(MacViewHandle outline, const char* text) {
    auto* lw = qobject_cast<QListWidget*>(static_cast<QWidget*>(outline));
    if (lw && text) {
        lw->addItem(QString::fromUtf8(text));
        if (lw->count() == 1) lw->setCurrentRow(0);
    }
    return outline;
}

MacViewHandle mac_table_create(const char** cols, int col_count) {
    QStringList colList;
    for (int i = 0; i < col_count; ++i) {
        if (cols && cols[i]) colList << QString::fromUtf8(cols[i]);
    }
    auto* tw = new QTableWidget(0, colList.size());
    if (!colList.isEmpty()) tw->setHorizontalHeaderLabels(colList);
    tw->setShowGrid(false);
    tw->setAlternatingRowColors(true);
    tw->verticalHeader()->setVisible(false);
    tw->verticalHeader()->setDefaultSectionSize(28);
    tw->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    tw->horizontalHeader()->setHighlightSections(false);
    tw->horizontalHeader()->setStretchLastSection(true);
    tw->horizontalHeader()->setSectionResizeMode(colList.size() <= 4 ? QHeaderView::Stretch : QHeaderView::Interactive);
    new OverlayScrollWatcher(tw);
    return static_cast<MacViewHandle>(tw);
}

void mac_table_add_column(MacViewHandle tbl, const char* title) {
    auto* tw = qobject_cast<QTableWidget*>(static_cast<QWidget*>(tbl));
    if (!tw) return;
    int col = tw->columnCount();
    tw->insertColumn(col);
    tw->setHorizontalHeaderItem(col, new QTableWidgetItem(title ? QString::fromUtf8(title) : QString()));
    tw->horizontalHeader()->setSectionResizeMode(tw->columnCount() <= 4 ? QHeaderView::Stretch : QHeaderView::Interactive);
}

void mac_table_add_row(MacViewHandle tbl, const char** cells, int cell_count) {
    auto* tw = qobject_cast<QTableWidget*>(static_cast<QWidget*>(tbl));
    if (!tw) return;
    int r = tw->rowCount();
    tw->insertRow(r);
    for (int c = 0; c < std::min(cell_count, tw->columnCount()); ++c) {
        QString val = (cells && cells[c]) ? QString::fromUtf8(cells[c]) : QString();
        tw->setItem(r, c, new QTableWidgetItem(val));
    }
}

void mac_table_clear(MacViewHandle tbl) {
    auto* tw = qobject_cast<QTableWidget*>(static_cast<QWidget*>(tbl));
    if (tw) tw->setRowCount(0);
}

MacViewHandle mac_image_sf_create(const char* symbol_name, int width, int height, int dark) {
    int w = width > 0 ? width : 64;
    int h = height > 0 ? height : 64;
    auto* lbl = new QLabel();
    lbl->setFixedSize(w, h);
    lbl->setAlignment(Qt::AlignCenter);
    lbl->setProperty("macCenter", true);
    lbl->setPixmap(renderSFSymbol(symbol_name ? QString::fromUtf8(symbol_name) : QString(), w, h, dark != 0));
    return static_cast<MacViewHandle>(lbl);
}

MacViewHandle mac_textfield_create(const char* placeholder, MacTextCallback cb, void* user_data) {
    auto* le = new QLineEdit();
    if (placeholder) le->setPlaceholderText(QString::fromUtf8(placeholder));
    if (cb) {
        QObject::connect(le, &QLineEdit::textChanged, le, [cb, user_data](const QString& t) {
            QByteArray utf8 = t.toUtf8();
            cb(utf8.constData(), user_data);
        });
    }
    return static_cast<MacViewHandle>(le);
}

void mac_textfield_set_placeholder(MacViewHandle view, const char* placeholder) {
    if (auto* le = qobject_cast<QLineEdit*>(static_cast<QWidget*>(view))) {
        le->setPlaceholderText(placeholder ? QString::fromUtf8(placeholder) : QString());
    }
}

void mac_textfield_set_text(MacViewHandle view, const char* text) {
    if (auto* le = qobject_cast<QLineEdit*>(static_cast<QWidget*>(view))) {
        QSignalBlocker blocker(le);
        le->setText(text ? QString::fromUtf8(text) : QString());
    }
}

void mac_popup_set_items(MacViewHandle view, const char** items, int count) {
    if (auto* combo = qobject_cast<QComboBox*>(static_cast<QWidget*>(view))) {
        QSignalBlocker blocker(combo);
        int prev = combo->currentIndex();
        combo->clear();
        for (int i = 0; i < count; ++i) {
            if (items && items[i]) combo->addItem(QString::fromUtf8(items[i]));
        }
        if (prev >= 0 && prev < combo->count()) combo->setCurrentIndex(prev);
        else if (combo->count() > 0) combo->setCurrentIndex(0);
    }
}

void mac_slider_set_value(MacViewHandle view, double min_val, double max_val, double value) {
    if (auto* sl = qobject_cast<QSlider*>(static_cast<QWidget*>(view))) {
        QSignalBlocker blocker(sl);
        sl->setProperty("macMin", min_val);
        sl->setProperty("macMax", max_val);
        double span = (max_val > min_val) ? (max_val - min_val) : 1.0;
        double norm = std::isnan(value) ? 0.0 : std::clamp((value - min_val) / span, 0.0, 1.0);
        sl->setValue(int(std::round(norm * 1000.0)));
    }
}

void mac_progress_set_value(MacViewHandle view, double value) {
    if (auto* pb = qobject_cast<QProgressBar*>(static_cast<QWidget*>(view))) {
        pb->setRange(0, 100);
        pb->setValue(value <= 1.0 ? int(value * 100.0) : int(value));
    }
}

MacViewHandle mac_textview_create(const char* initial_text, const char* placeholder) {
    auto* te = new QTextEdit();
    if (initial_text) te->setPlainText(QString::fromUtf8(initial_text));
    if (placeholder) te->setPlaceholderText(QString::fromUtf8(placeholder));
    new OverlayScrollWatcher(te);
    return static_cast<MacViewHandle>(te);
}

MacViewHandle mac_pathcontrol_create(const char* path, int dark) {
    return static_cast<MacViewHandle>(new MacPathControl(path ? QString::fromUtf8(path) : QString("/"), dark != 0));
}

MacViewHandle mac_levelindicator_create(int value, int max_val, int dark) {
    return static_cast<MacViewHandle>(new MacLevelIndicator(value, max_val, dark != 0));
}

MacViewHandle mac_chart_create(const char** labels, const double* values, int count, int dark) {
    QVector<QPair<QString, double>> pts;
    for (int i = 0; i < count; ++i) {
        QString l = (labels && labels[i]) ? QString::fromUtf8(labels[i]) : QString::number(i);
        double v = values ? values[i] : 0.0;
        pts.append({l, v});
    }
    auto* ch = new MacChartView(pts, dark != 0);
    ch->setMinimumSize(360, 160);
    return static_cast<MacViewHandle>(ch);
}

MacViewHandle mac_markdown_create(const char* md, int dark) {
    auto* te = new QTextEdit();
    te->setReadOnly(true);
    te->setMarkdown(md ? QString::fromUtf8(md) : QString());
    te->setMaximumHeight(110);
    te->setStyleSheet(QString("background: transparent; border: none; color: %1; font-size: 13px;")
                          .arg(dark ? "#e5e9f0" : "#1d1d1f"));
    return static_cast<MacViewHandle>(te);
}

MacViewHandle mac_lottie_create(const char* anim_name, int dark) {
    auto* lt = new MacLottieView(anim_name ? QString::fromUtf8(anim_name) : QString("pulse"), dark != 0);
    lt->setFixedSize(110, 110);
    return static_cast<MacViewHandle>(lt);
}

class EagleCanvasWidget : public QWidget {
public:
    enum Kind { Line, Rect, Circle, Arc, Text };
    struct Prim {
        Kind kind;
        double x1 = 0, y1 = 0, x2 = 0, y2 = 0;
        double strokeW = 0.2;
        QColor color;
        bool filled = false;
        double alpha = 1.0;
        QString text;
    };

    explicit EagleCanvasWidget(bool dark, QWidget* parent = nullptr)
        : QWidget(parent), dark_(dark) {
        setMinimumSize(480, 360);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setProperty("macFullWidth", true);
        setMouseTracking(true);
    }

    void clearPrimitives() {
        prims_.clear();
        update();
    }

    void setBounds(double minX, double minY, double maxX, double maxY) {
        minX_ = minX; minY_ = minY;
        maxX_ = (maxX > minX) ? maxX : (minX + 10.0);
        maxY_ = (maxY > minY) ? maxY : (minY + 10.0);
        hasBounds_ = true;
        fitToView();
    }

    void addPrimitive(const Prim& p) {
        prims_.append(p);
        update();
    }

    void fitToView() {
        zoom_ = 1.0;
        pan_ = QPointF(0.0, 0.0);
        update();
    }

    void zoomBy(double factor) {
        zoom_ = qBound(0.15, zoom_ * factor, 40.0);
        update();
    }

protected:
    void wheelEvent(QWheelEvent* e) override {
        double delta = e->angleDelta().y();
        if (delta != 0.0) {
            zoomBy(delta > 0 ? 1.15 : 1.0 / 1.15);
            e->accept();
            return;
        }
        QWidget::wheelEvent(e);
    }

    void mousePressEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton || e->button() == Qt::MiddleButton) {
            panning_ = true;
            lastMouse_ = e->position();
            setCursor(Qt::ClosedHandCursor);
            e->accept();
            return;
        }
        QWidget::mousePressEvent(e);
    }

    void mouseMoveEvent(QMouseEvent* e) override {
        if (panning_) {
            QPointF d = e->position() - lastMouse_;
            lastMouse_ = e->position();
            pan_ += d;
            update();
            e->accept();
            return;
        }
        QWidget::mouseMoveEvent(e);
    }

    void mouseReleaseEvent(QMouseEvent* e) override {
        if (panning_) {
            panning_ = false;
            unsetCursor();
        }
        QWidget::mouseReleaseEvent(e);
    }

    void mouseDoubleClickEvent(QMouseEvent* e) override {
        if (e->button() == Qt::LeftButton) {
            fitToView();
            e->accept();
            return;
        }
        QWidget::mouseDoubleClickEvent(e);
    }

    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        QColor bg = dark_ ? QColor("#111318") : QColor("#181b22");
        p.fillRect(rect(), bg);

        // Subtle CAD grid
        p.setPen(QPen(QColor(255, 255, 255, 14), 1.0));
        for (int gx = 0; gx < width(); gx += 32) p.drawLine(gx, 0, gx, height());
        for (int gy = 0; gy < height(); gy += 32) p.drawLine(0, gy, width(), gy);

        double bw = hasBounds_ ? (maxX_ - minX_) : 100.0;
        double bh = hasBounds_ ? (maxY_ - minY_) : 100.0;
        double pad = 28.0;
        double availW = qMax(10.0, width() - pad * 2.0);
        double availH = qMax(10.0, height() - pad * 2.0);
        double baseScale = qMin(availW / bw, availH / bh) * zoom_;

        double cxWorld = minX_ + bw * 0.5;
        double cyWorld = minY_ + bh * 0.5;
        double cxScreen = width() * 0.5 + pan_.x();
        double cyScreen = height() * 0.5 + pan_.y();

        auto mapPt = [&](double wx, double wy) -> QPointF {
            return QPointF(cxScreen + (wx - cxWorld) * baseScale,
                           cyScreen - (wy - cyWorld) * baseScale);
        };

        for (const Prim& pr : prims_) {
            QColor c = pr.color;
            c.setAlphaF(qBound(0.05, pr.alpha, 1.0));
            double sw = qMax(1.0, pr.strokeW * baseScale);

            switch (pr.kind) {
            case Line: {
                QPen pen(c, sw, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
                p.setPen(pen);
                p.setBrush(Qt::NoBrush);
                p.drawLine(mapPt(pr.x1, pr.y1), mapPt(pr.x2, pr.y2));
                break;
            }
            case Rect: {
                QPointF p1 = mapPt(pr.x1, pr.y1);
                QPointF p2 = mapPt(pr.x1 + pr.x2, pr.y1 + pr.y2);
                QRectF rr(QPointF(qMin(p1.x(), p2.x()), qMin(p1.y(), p2.y())),
                          QPointF(qMax(p1.x(), p2.x()), qMax(p1.y(), p2.y())));
                if (pr.filled) {
                    p.setPen(Qt::NoPen);
                    p.setBrush(c);
                } else {
                    p.setPen(QPen(c, sw));
                    p.setBrush(Qt::NoBrush);
                }
                p.drawRect(rr);
                break;
            }
            case Circle: {
                QPointF ctr = mapPt(pr.x1, pr.y1);
                double rad = qMax(1.2, pr.x2 * baseScale);
                if (pr.filled) {
                    p.setPen(Qt::NoPen);
                    p.setBrush(c);
                } else {
                    p.setPen(QPen(c, sw));
                    p.setBrush(Qt::NoBrush);
                }
                p.drawEllipse(ctr, rad, rad);
                break;
            }
            case Arc: {
                QPointF ctr = mapPt(pr.x1, pr.y1);
                double rad = qMax(1.5, pr.x2 * baseScale);
                QRectF rr(ctr.x() - rad, ctr.y() - rad, rad * 2.0, rad * 2.0);
                p.setPen(QPen(c, 1.8, Qt::SolidLine, Qt::RoundCap));
                p.setBrush(Qt::NoBrush);
                p.drawArc(rr, int(pr.y2 * 16.0), int(pr.strokeW * 16.0));
                break;
            }
            case Text: {
                QPointF pt = mapPt(pr.x1, pr.y1);
                p.setPen(c);
                QFont f = p.font();
                f.setPixelSize(qBound(8, int(pr.x2 * baseScale), 24));
                f.setBold(true);
                p.setFont(f);
                p.drawText(pt, pr.text);
                break;
            }
            }
        }
    }

private:
    bool dark_ = true;
    bool hasBounds_ = false;
    double minX_ = 0, minY_ = 0, maxX_ = 100, maxY_ = 100;
    double zoom_ = 1.0;
    QPointF pan_{0.0, 0.0};
    bool panning_ = false;
    QPointF lastMouse_;
    QVector<Prim> prims_;
};

MacViewHandle mac_canvas_create(int dark) {
    return static_cast<MacViewHandle>(new EagleCanvasWidget(dark != 0));
}

void mac_canvas_clear(MacViewHandle canvas) {
    if (auto* c = static_cast<EagleCanvasWidget*>(canvas)) c->clearPrimitives();
}

void mac_canvas_set_bounds(MacViewHandle canvas, double min_x, double min_y, double max_x, double max_y) {
    if (auto* c = static_cast<EagleCanvasWidget*>(canvas)) c->setBounds(min_x, min_y, max_x, max_y);
}

void mac_canvas_add_line(MacViewHandle canvas, double x1, double y1, double x2, double y2, double width, const char* hex_color, double alpha) {
    if (auto* c = static_cast<EagleCanvasWidget*>(canvas)) {
        EagleCanvasWidget::Prim pr;
        pr.kind = EagleCanvasWidget::Line;
        pr.x1 = x1; pr.y1 = y1; pr.x2 = x2; pr.y2 = y2;
        pr.strokeW = width;
        pr.color = QColor(hex_color ? QString::fromUtf8(hex_color) : "#ff5555");
        pr.alpha = alpha;
        c->addPrimitive(pr);
    }
}

void mac_canvas_add_rect(MacViewHandle canvas, double x, double y, double w, double h, double stroke_w, const char* hex_color, int filled, double alpha) {
    if (auto* c = static_cast<EagleCanvasWidget*>(canvas)) {
        EagleCanvasWidget::Prim pr;
        pr.kind = EagleCanvasWidget::Rect;
        pr.x1 = x; pr.y1 = y; pr.x2 = w; pr.y2 = h;
        pr.strokeW = stroke_w;
        pr.filled = (filled != 0);
        pr.color = QColor(hex_color ? QString::fromUtf8(hex_color) : "#44aa44");
        pr.alpha = alpha;
        c->addPrimitive(pr);
    }
}

void mac_canvas_add_circle(MacViewHandle canvas, double cx, double cy, double r, double stroke_w, const char* hex_color, int filled, double alpha) {
    if (auto* c = static_cast<EagleCanvasWidget*>(canvas)) {
        EagleCanvasWidget::Prim pr;
        pr.kind = EagleCanvasWidget::Circle;
        pr.x1 = cx; pr.y1 = cy; pr.x2 = r;
        pr.strokeW = stroke_w;
        pr.filled = (filled != 0);
        pr.color = QColor(hex_color ? QString::fromUtf8(hex_color) : "#44cc77");
        pr.alpha = alpha;
        c->addPrimitive(pr);
    }
}

void mac_canvas_add_arc(MacViewHandle canvas, double cx, double cy, double r, double start_deg, double span_deg, double stroke_w, const char* hex_color, double alpha) {
    if (auto* c = static_cast<EagleCanvasWidget*>(canvas)) {
        EagleCanvasWidget::Prim pr;
        pr.kind = EagleCanvasWidget::Arc;
        pr.x1 = cx; pr.y1 = cy; pr.x2 = r; pr.y2 = start_deg;
        pr.strokeW = span_deg; // stored in strokeW; rendered with 1px-2px pen
        pr.color = QColor(hex_color ? QString::fromUtf8(hex_color) : "#cccccc");
        pr.alpha = alpha;
        c->addPrimitive(pr);
    }
}

void mac_canvas_add_text(MacViewHandle canvas, double x, double y, double size, const char* text, const char* hex_color, double alpha) {
    if (auto* c = static_cast<EagleCanvasWidget*>(canvas)) {
        EagleCanvasWidget::Prim pr;
        pr.kind = EagleCanvasWidget::Text;
        pr.x1 = x; pr.y1 = y; pr.x2 = size;
        pr.text = text ? QString::fromUtf8(text) : QString();
        pr.color = QColor(hex_color ? QString::fromUtf8(hex_color) : "#e5e9f0");
        pr.alpha = alpha;
        c->addPrimitive(pr);
    }
}

void mac_canvas_fit(MacViewHandle canvas) {
    if (auto* c = static_cast<EagleCanvasWidget*>(canvas)) c->fitToView();
}

void mac_canvas_zoom(MacViewHandle canvas, double factor) {
    if (auto* c = static_cast<EagleCanvasWidget*>(canvas)) c->zoomBy(factor);
}

int mac_test_click_button(MacWindowHandle win, const char* title) {
    auto* w = validWindow(win);
    if (!w || !title) return 0;
    QString target = QString::fromUtf8(title);
    for (QPushButton* btn : w->findChildren<QPushButton*>()) {
        if (btn->text() == target && btn->isEnabled()) {
            QTest::mouseClick(btn, Qt::LeftButton);
            return 1;
        }
    }
    return 0;
}

int mac_test_set_text(MacWindowHandle win, const char* placeholder, const char* text) {
    auto* w = validWindow(win);
    if (!w || !placeholder || !text) return 0;
    QString ph = QString::fromUtf8(placeholder);
    for (QLineEdit* le : w->findChildren<QLineEdit*>()) {
        if (le->placeholderText() == ph) {
            le->setFocus();
            le->clear();
            QTest::keyClicks(le, QString::fromUtf8(text));
            return 1;
        }
    }
    return 0;
}

int mac_test_find_label(MacWindowHandle win, const char* text) {
    auto* w = validWindow(win);
    if (!w || !text) return 0;
    QString target = QString::fromUtf8(text);
    for (QLabel* lbl : w->findChildren<QLabel*>()) {
        if (lbl->text() == target) {
            return 1;
        }
    }
    return 0;
}

int mac_test_lineedit_has_focus(MacWindowHandle win, const char* placeholder) {
    auto* w = validWindow(win);
    if (!w || !placeholder) return 0;
    QString ph = QString::fromUtf8(placeholder);
    for (QLineEdit* le : w->findChildren<QLineEdit*>()) {
        if (le->placeholderText() == ph) {
            return le->hasFocus() ? 1 : 0;
        }
    }
    return 0;
}

int mac_test_set_colorwell(MacWindowHandle win, const char* hex_color) {
    auto* w = validWindow(win);
    if (!w || !hex_color) return 0;
    QColor c(QString::fromUtf8(hex_color));
    if (!c.isValid()) return 0;
    for (ShimColorWell* cw : w->findChildren<ShimColorWell*>()) {
        cw->setColorFromUI(c, true);
        return 1;
    }
    return 0;
}

void mac_test_wait_ms(int ms) {
    QTest::qWait(ms > 0 ? ms : 10);
}

} // extern "C"

#include "MacOSShim.moc"
