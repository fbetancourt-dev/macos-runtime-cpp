#include "MacChrome.hpp"
#include "XcodeConsoleWindow.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMap>
#include <QMouseEvent>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QRadioButton>
#include <QSlider>
#include <QSplitter>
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
        tbLay->addSpacing(56);
        sLay->addWidget(tbar);

        auto* bodyHost = new QWidget();
        auto* bodyLay = new QVBoxLayout(bodyHost);
        bodyLay->setContentsMargins(20, 14, 20, 18);
        bodyLay->setSpacing(10);

        QJsonArray kids = rootNode["children"].toArray();
        for (const QJsonValue& kv : kids) {
            bodyLay->addWidget(buildWidget(kv.toObject()));
        }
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
        if (dark_) {
            shell_->setStyleSheet(
                "QFrame#macRuntimeShell { background: #1c1c1e; border: 1px solid rgba(255,255,255,0.14); border-radius: 12px; }"
                "QFrame#macTitlebar { background: rgba(255,255,255,0.035); border-top-left-radius: 12px; border-top-right-radius: 12px; }"
                "QFrame#macContentCard { background: rgba(255,255,255,0.03); border: 1px solid rgba(255,255,255,0.1); border-radius: 10px; }"
                "QPushButton { background: rgba(255,255,255,0.12); border: 1px solid rgba(255,255,255,0.18); border-radius: 7px; padding: 6px 14px; color: #f5f5f7; }"
                "QPushButton#primaryBtn { background: #0a84ff; border: none; color: #ffffff; font-weight: 600; }"
                "QLineEdit, QTextEdit { background: rgba(255,255,255,0.07); border: 1px solid rgba(255,255,255,0.16); border-radius: 7px; color: #f5f5f7; padding: 4px 8px; }"
                "QLabel { color: #f0f3f8; background: transparent; }");
        } else {
            shell_->setStyleSheet(
                "QFrame#macRuntimeShell { background: #f5f5f7; border: 1px solid rgba(0,0,0,0.14); border-radius: 12px; }"
                "QFrame#macTitlebar { background: rgba(0,0,0,0.03); border-top-left-radius: 12px; border-top-right-radius: 12px; }"
                "QFrame#macContentCard { background: #ffffff; border: 1px solid rgba(0,0,0,0.08); border-radius: 10px; }"
                "QPushButton { background: #ffffff; border: 1px solid rgba(0,0,0,0.14); border-radius: 7px; padding: 6px 14px; color: #1d1d1f; }"
                "QPushButton#primaryBtn { background: #007aff; border: none; color: #ffffff; font-weight: 600; }"
                "QLineEdit, QTextEdit { background: #ffffff; border: 1px solid rgba(0,0,0,0.14); border-radius: 7px; color: #1d1d1f; padding: 4px 8px; }"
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
            auto* box = new QFrame();
            box->setObjectName("macContentCard");
            auto* vl = new QVBoxLayout(box);
            vl->setContentsMargins(12, 10, 12, 10);
            if (!txt.isEmpty()) {
                auto* hdr = new QLabel(txt);
                hdr->setStyleSheet("font-weight: 600; font-size: 12px;");
                vl->addWidget(hdr);
            }
            for (const QJsonValue& kv : kids) vl->addWidget(buildWidget(kv.toObject()));
            return box;
        }
        if (cls == "NSButton") {
            auto* b = new QPushButton(txt.isEmpty() ? "Button" : txt);
            if (node["btn_style"].toString() == "primary") b->setObjectName("primaryBtn");
            connect(b, &QPushButton::clicked, this, [this, b]() {
                emitLog(QString("NSButton action triggered: [%1]").arg(b->text()));
            });
            return b;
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
            return new QRadioButton(txt.isEmpty() ? "Choice" : txt);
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
            return new MacSpinner(24, dark_);
        }
        if (cls == "NSEditableTextField" || cls == "NSSecureTextField" || cls == "NSSearchField") {
            auto* le = new QLineEdit();
            le->setPlaceholderText(txt.isEmpty() ? "Enter text..." : txt);
            if (cls == "NSSecureTextField") le->setEchoMode(QLineEdit::Password);
            return le;
        }
        if (cls == "NSTextView") {
            auto* te = new QTextEdit();
            te->setPlaceholderText(txt.isEmpty() ? "Editor..." : txt);
            return te;
        }
        if (cls == "NSTabView") {
            auto* tw = new QTabWidget();
            int i = 1;
            for (const QJsonValue& kv : kids) {
                QJsonObject ko = kv.toObject();
                tw->addTab(buildWidget(ko), ko["tab_title"].toString(QString("Tab %1").arg(i++)));
            }
            return tw;
        }
        if (cls == "NSZStackView") {
            auto* zb = new QFrame();
            auto* gl = new QGridLayout(zb);
            for (const QJsonValue& kv : kids) gl->addWidget(buildWidget(kv.toObject()), 0, 0, Qt::AlignCenter);
            return zb;
        }
        if (cls.contains("TextField")) {
            auto* lbl = new QLabel(txt);
            lbl->setWordWrap(true);
            lbl->setAlignment(Qt::AlignCenter);
            if (node["is_bold"].toBool(false)) {
                QFont f = lbl->font();
                f.setBold(true);
                lbl->setFont(f);
            }
            return lbl;
        }

        auto* box = new QFrame();
        if (node["stack_orient"].toInt(1) == 0) {
            auto* hl = new QHBoxLayout(box);
            hl->setSpacing(10);
            for (const QJsonValue& kv : kids) hl->addWidget(buildWidget(kv.toObject()));
        } else {
            auto* vl = new QVBoxLayout(box);
            vl->setSpacing(10);
            for (const QJsonValue& kv : kids) vl->addWidget(buildWidget(kv.toObject()));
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
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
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
        bool ok = win->grab().save(outPng);
        win->close();
        win->deleteLater();
        return ok ? 0 : 1;
    }

    if (console) console->show();
    win->show();
    win->raise();
    win->activateWindow();
    return app.exec();
}
