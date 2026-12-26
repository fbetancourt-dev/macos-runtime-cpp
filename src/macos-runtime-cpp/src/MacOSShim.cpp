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
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSlider>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextEdit>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <QWindow>
#include <algorithm>
#include <memory>
#include <vector>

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
            "QListWidget::item { padding: 7px 10px; border-radius: 8px; }"
            "QListWidget::item:selected { background: %3; color: %4; font-weight: 600; }"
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
        "QListWidget::item { padding: 7px 10px; border-radius: 8px; }"
        "QListWidget::item:selected { background: %3; color: %4; font-weight: 600; }"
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
        shell_->setMouseTracking(true);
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

    void setShimMenu(ShimMenu* rootMenu) {
        if (!rootMenu) return;
        winMenu_ = rootMenu;
        if (menuBar_) {
            shellLayout_->removeWidget(menuBar_);
            menuBar_->deleteLater();
            menuBar_ = nullptr;
        }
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
        bool active = isActiveWindow() || movingBySystem_;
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
            bool active = isActiveWindow();
            if (active) {
                endSystemMoveSync(false);
                if (traffic_) traffic_->setWindowActive(true);
                applyFocusAndMaximizeStyle();
                if (ShimMenu* mm = winMenu_ ? winMenu_ : getActiveMainMenu()) {
                    publishGlobalMenuDBus(title_, mm);
                }
            } else {
                if (!movingBySystem_) {
                    if (traffic_) traffic_->setWindowActive(false);
                    applyFocusAndMaximizeStyle();
                    QTimer::singleShot(120, this, []() {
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
    ShimMenu* windowMenu() const { return winMenu_; }

private:
    QString title_;
    bool dark_ = false;
    bool dragging_ = false;
    bool tbarPressed_ = false;
    bool movingBySystem_ = false;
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

MacWindowHandle mac_window_create(const char* title, int width, int height, int dark) {
    auto* w = new ShimWindow(title ? QString::fromUtf8(title) : QString("Window"),
                             width > 0 ? width : 800,
                             height > 0 ? height : 520,
                             dark != 0);
    if (g_activeShimApp) {
        g_activeShimApp->windows.push_back(w);
        QObject::connect(w, &QObject::destroyed, [w]() {
            if (!g_activeShimApp) return;
            auto& ws = g_activeShimApp->windows;
            ws.erase(std::remove(ws.begin(), ws.end(), w), ws.end());
        });
        if (g_activeShimApp->mainMenu && !publishGlobalMenuDBus(w->windowTitle(), g_activeShimApp->mainMenu)) {
            w->setShimMenu(g_activeShimApp->mainMenu);
        }
    }
    return static_cast<MacWindowHandle>(w);
}

void mac_window_set_title(MacWindowHandle win, const char* title) {
    auto* w = static_cast<ShimWindow*>(win);
    if (w && title) w->setShimTitle(QString::fromUtf8(title));
}

void mac_window_set_content(MacWindowHandle win, MacViewHandle root) {
    auto* w = static_cast<ShimWindow*>(win);
    auto* v = static_cast<QWidget*>(root);
    if (w && v) w->setShimContent(v);
}

void mac_window_set_menu(MacWindowHandle win, MacMenuHandle menu) {
    auto* w = static_cast<ShimWindow*>(win);
    auto* sm = static_cast<ShimMenu*>(menu);
    if (w && sm) w->setShimMenu(sm);
}

void mac_window_show(MacWindowHandle win) {
    auto* w = static_cast<ShimWindow*>(win);
    if (w) w->show();
}

void mac_window_activate(MacWindowHandle win) {
    auto* w = static_cast<ShimWindow*>(win);
    if (w) {
        w->show();
        w->raise();
        w->activateWindow();
        if (ShimMenu* mm = w->windowMenu() ? w->windowMenu() : getActiveMainMenu()) {
            publishGlobalMenuDBus(w->windowTitle(), mm);
        }
    }
}

void mac_window_close(MacWindowHandle win) {
    auto* w = static_cast<ShimWindow*>(win);
    if (w) w->close();
}

int mac_window_save_png(MacWindowHandle win, const char* png_path) {
    auto* w = static_cast<ShimWindow*>(win);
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
    auto* pw = static_cast<ShimWindow*>(parent);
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
        auto conn = QObject::connect(existing.data(), &QDialog::finished, pw, [pw, dlgPtr = existing.data(), on_dismiss, user_data](int) {
            g_activeSheets.remove(pw);
            g_sheetDismissConns.remove(dlgPtr);
            if (on_dismiss) on_dismiss(user_data);
            if (dlgPtr) dlgPtr->deleteLater();
        });
        g_sheetDismissConns.insert(existing.data(), conn);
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

    auto conn = QObject::connect(dlg, &QDialog::finished, pw, [pw, dlg, on_dismiss, user_data](int) {
        g_activeSheets.remove(pw);
        g_sheetDismissConns.remove(dlg);
        if (on_dismiss) on_dismiss(user_data);
        dlg->deleteLater();
    });
    g_sheetDismissConns.insert(dlg, conn);

    g_activeSheets.insert(pw, dlg);
    dlg->open();
}

void mac_window_dismiss_sheet(MacWindowHandle parent) {
    auto* pw = static_cast<ShimWindow*>(parent);
    if (!pw) return;
    if (auto dlg = g_activeSheets.take(pw); !dlg.isNull()) {
        dlg->close();
    }
}

int mac_open_panel_run(MacWindowHandle parent, const char* title, int can_choose_files, int can_choose_dirs, int allow_multiple, char* out_buf, int buf_len) {
    auto* pw = static_cast<ShimWindow*>(parent);
    QString t = title ? QString::fromUtf8(title) : QString("Open");
    QString chosen;
    if (can_choose_dirs && !can_choose_files) {
        chosen = QFileDialog::getExistingDirectory(pw, t);
    } else if (allow_multiple) {
        QStringList list = QFileDialog::getOpenFileNames(pw, t);
        chosen = list.join("\n");
    } else {
        chosen = QFileDialog::getOpenFileName(pw, t);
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

int mac_save_panel_run(MacWindowHandle parent, const char* title, const char* default_name, char* out_buf, int buf_len) {
    auto* pw = static_cast<ShimWindow*>(parent);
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
    auto* pw = static_cast<ShimWindow*>(parent);
    QMessageBox box(pw);
    box.setWindowTitle(title ? QString::fromUtf8(title) : QString("Alert"));
    box.setText(title ? QString::fromUtf8(title) : QString());
    if (info) box.setInformativeText(QString::fromUtf8(info));
    if (style == 2) box.setIcon(QMessageBox::Critical);
    else if (style == 1) box.setIcon(QMessageBox::Information);
    else box.setIcon(QMessageBox::Warning);

    QPushButton* b1 = box.addButton(btn1 && btn1[0] ? QString::fromUtf8(btn1) : QString("OK"), QMessageBox::AcceptRole);
    QPushButton* b2 = (btn2 && btn2[0]) ? box.addButton(QString::fromUtf8(btn2), QMessageBox::RejectRole) : nullptr;
    QPushButton* b3 = (btn3 && btn3[0]) ? box.addButton(QString::fromUtf8(btn3), QMessageBox::DestructiveRole) : nullptr;
    box.setDefaultButton(b1);
    box.exec();
    QAbstractButton* clicked = box.clickedButton();
    if (clicked == b2) return 1001; // NSAlertSecondButtonReturn
    if (clicked == b3) return 1002; // NSAlertThirdButtonReturn
    return 1000; // NSAlertFirstButtonReturn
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

MacViewHandle mac_colorwell_create(const char* hex_color, MacTextCallback cb, void* user_data) {
    QString hex = hex_color ? QString::fromUtf8(hex_color) : QString("#007aff");
    auto* btn = new QPushButton();
    btn->setFixedSize(46, 26);
    btn->setStyleSheet(QString("background: %1; border: 2px solid #ffffff; border-radius: 6px;").arg(hex));
    QObject::connect(btn, &QPushButton::clicked, btn, [btn, hex, cb, user_data]() {
        QColor c = QColorDialog::getColor(QColor(hex), btn);
        if (c.isValid()) {
            QString name = c.name();
            btn->setStyleSheet(QString("background: %1; border: 2px solid #ffffff; border-radius: 6px;").arg(name));
            if (cb) {
                QByteArray utf8 = name.toUtf8();
                cb(utf8.constData(), user_data);
            }
        }
    });
    return static_cast<MacViewHandle>(btn);
}

MacViewHandle mac_outline_create(const char** items, int count, MacIndexCallback cb, void* user_data) {
    auto* lw = new QListWidget();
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
    auto* w = static_cast<ShimWindow*>(win);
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
    auto* w = static_cast<ShimWindow*>(win);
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
    auto* w = static_cast<ShimWindow*>(win);
    if (!w || !text) return 0;
    QString target = QString::fromUtf8(text);
    for (QLabel* lbl : w->findChildren<QLabel*>()) {
        if (lbl->text() == target || lbl->text().contains(target)) {
            return 1;
        }
    }
    return 0;
}

int mac_test_lineedit_has_focus(MacWindowHandle win, const char* placeholder) {
    auto* w = static_cast<ShimWindow*>(win);
    if (!w || !placeholder) return 0;
    QString ph = QString::fromUtf8(placeholder);
    for (QLineEdit* le : w->findChildren<QLineEdit*>()) {
        if (le->placeholderText() == ph) {
            return le->hasFocus() ? 1 : 0;
        }
    }
    return 0;
}

void mac_test_wait_ms(int ms) {
    QTest::qWait(ms > 0 ? ms : 10);
}

} // extern "C"

#include "MacOSShim.moc"
