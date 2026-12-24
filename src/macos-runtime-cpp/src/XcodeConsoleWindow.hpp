#pragma once

#include <QApplication>
#include <QDateTime>
#include <QFile>
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPlainTextEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>
#include <cstdio>
#include <ctime>

class XcodeConsoleWindow : public QWidget {
    Q_OBJECT
public:
    XcodeConsoleWindow(const QString& procName, const QString& srcFile,
                       const QString& logTag, bool dark, QWidget* parent = nullptr)
        : QWidget(parent), procName_(procName), logTag_(logTag), dark_(dark) {
        setWindowTitle(QString("Xcode Debug Console (C++) — %1 (%2)").arg(procName, logTag));
        resize(580, 300);

        auto* lay = new QVBoxLayout(this);
        lay->setContentsMargins(10, 10, 10, 10);
        lay->setSpacing(8);

        auto* hdr = new QHBoxLayout();
        auto* lbl = new QLabel(QString("Target: %1  |  Logger: %2  |  Engine: Qt6 C++20").arg(srcFile, logTag));
        appNapBadge_ = new QLabel("Active");
        auto* clearBtn = new QPushButton("Clear");
        hdr->addWidget(lbl, 1);
        hdr->addWidget(appNapBadge_);
        hdr->addWidget(clearBtn);
        lay->addLayout(hdr);

        auto* gaugeBox = new QFrame();
        gaugeBox->setStyleSheet(QString(
            "QFrame { background: %1; border: 1px solid %2; border-radius: 8px; }")
            .arg(dark ? "rgba(255,255,255,0.04)" : "rgba(0,0,0,0.035)",
                 dark ? "rgba(255,255,255,0.1)" : "rgba(0,0,0,0.08)"));
        auto* gl = new QVBoxLayout(gaugeBox);
        gl->setContentsMargins(8, 6, 8, 6);
        gl->setSpacing(4);
        gaugeLbl_ = new QLabel("Memory: -- MB  |  CPU: 0.0%  |  Widgets: 0");
        gaugeLbl_->setStyleSheet("border: none; background: transparent; font-size: 11px; font-weight: 600;");
        memBar_ = new QProgressBar();
        memBar_->setTextVisible(false);
        memBar_->setFixedHeight(6);
        memBar_->setRange(0, 256);
        gl->addWidget(gaugeLbl_);
        gl->addWidget(memBar_);
        lay->addWidget(gaugeBox);

        view_ = new QPlainTextEdit();
        view_->setReadOnly(true);
        view_->setFont(QFont("JetBrains Mono, Menlo, Consolas, monospace", 10));
        connect(clearBtn, &QPushButton::clicked, view_, &QPlainTextEdit::clear);
        lay->addWidget(view_, 1);

        if (dark) {
            setStyleSheet(
                "QWidget { background: #14161b; color: #dce2ee; }"
                "QPlainTextEdit { background: #0e1014; color: #cfd8ea; border: 1px solid #2b303c; border-radius: 8px; padding: 6px; }"
                "QPushButton { background: #232733; border: 1px solid #353b4a; border-radius: 6px; padding: 4px 12px; color: #e5e9f0; }");
        } else {
            setStyleSheet(
                "QWidget { background: #f2f3f5; color: #1d1d1f; }"
                "QPlainTextEdit { background: #ffffff; color: #1d1d1f; border: 1px solid #d2d4da; border-radius: 8px; padding: 6px; }"
                "QPushButton { background: #ffffff; border: 1px solid #c9ccd4; border-radius: 6px; padding: 4px 12px; color: #1d1d1f; }");
        }

        gaugeTimer_ = new QTimer(this);
        connect(gaugeTimer_, &QTimer::timeout, this, &XcodeConsoleWindow::refreshMetrics);
        gaugeTimer_->start(1000);
        setAppNapState(false, false);
        refreshMetrics();
    }

    void setAppNapState(bool nap, bool deep) {
        if (nap) {
            QString fg = dark_ ? "#ff9f0a" : "#9a5b00";
            appNapBadge_->setText(deep ? "App Nap (Suspended)" : "App Nap (Low Power)");
            appNapBadge_->setStyleSheet(QString(
                "background: rgba(255,159,10,0.20); color: %1; font-size: 10px; font-weight: 700;"
                "border-radius: 6px; padding: 2px 8px;").arg(fg));
            if (deep) gaugeTimer_->stop();
            else if (!gaugeTimer_->isActive()) gaugeTimer_->start(3000);
            else gaugeTimer_->setInterval(3000);
        } else {
            QString fg = dark_ ? "#30d158" : "#1b7f37";
            appNapBadge_->setText("Active");
            appNapBadge_->setStyleSheet(QString(
                "background: rgba(48,209,88,0.18); color: %1; font-size: 10px; font-weight: 700;"
                "border-radius: 6px; padding: 2px 8px;").arg(fg));
            if (!gaugeTimer_->isActive()) gaugeTimer_->start(1000);
            else gaugeTimer_->setInterval(1000);
            refreshMetrics();
        }
    }

    void appendLog(const QString& msg) {
        QString ts = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");
        QString line = QString("%1 %2[%3] [%4] %5")
                           .arg(ts, procName_)
                           .arg(QApplication::applicationPid())
                           .arg(logTag_, msg);
        view_->appendPlainText(line);
        std::fprintf(stdout, "%s\n", line.toUtf8().constData());
        std::fflush(stdout);
    }

    double lastRssMb() const { return lastRssMb_; }
    bool isGaugeTimerActive() const { return gaugeTimer_->isActive(); }

public slots:
    void refreshMetrics() {
        double rssMb = 0.0, peakMb = 0.0;
        QFile f("/proc/self/status");
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            while (!f.atEnd()) {
                QByteArray ln = f.readLine();
                if (ln.startsWith("VmRSS:")) {
                    rssMb = ln.mid(6).trimmed().split(' ').first().toDouble() / 1024.0;
                } else if (ln.startsWith("VmHWM:")) {
                    peakMb = ln.mid(6).trimmed().split(' ').first().toDouble() / 1024.0;
                }
            }
        }
        lastRssMb_ = rssMb;
        int wCount = QApplication::allWidgets().size();
        gaugeLbl_->setText(QString("Memory: %1 MB (Peak %2 MB)  |  Widgets: %3")
                               .arg(rssMb, 0, 'f', 1)
                               .arg(peakMb, 0, 'f', 1)
                               .arg(wCount));
        memBar_->setValue(qBound(0, int(rssMb + 0.5), 256));
        QString col = rssMb > 180 ? "#ff3b30" : (rssMb > 90 ? "#ff9f0a" : "#30d158");
        if (col != lastChunkCol_) {
            lastChunkCol_ = col;
            memBar_->setStyleSheet(QString(
                "QProgressBar { border: none; border-radius: 3px; background: %1; }"
                "QProgressBar::chunk { border-radius: 3px; background: %2; }")
                .arg(dark_ ? "rgba(255,255,255,0.1)" : "rgba(0,0,0,0.09)", col));
        }
    }

protected:
    void closeEvent(QCloseEvent* e) override {
        gaugeTimer_->stop();
        QWidget::closeEvent(e);
    }

private:
    QString procName_, logTag_, lastChunkCol_;
    bool dark_ = false;
    double lastRssMb_ = 0.0;
    QLabel *appNapBadge_, *gaugeLbl_;
    QProgressBar* memBar_;
    QPlainTextEdit* view_;
    QTimer* gaugeTimer_;
};
