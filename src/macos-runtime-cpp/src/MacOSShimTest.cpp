#include "MacOSShimTest.h"

#include <QAction>
#include <QColor>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTableWidget>
#include <QTest>
#include <QToolBar>
#include <QWidget>

static QWidget* asWindowWidget(MacWindowHandle win) {
    return static_cast<QWidget*>(win);
}

extern "C" {

int mac_test_click_button(MacWindowHandle win, const char* title) {
    auto* w = asWindowWidget(win);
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
    auto* w = asWindowWidget(win);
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
    auto* w = asWindowWidget(win);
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
    auto* w = asWindowWidget(win);
    if (!w || !placeholder) return 0;
    QString ph = QString::fromUtf8(placeholder);
    for (QLineEdit* le : w->findChildren<QLineEdit*>()) {
        if (le->placeholderText() == ph) {
            return (le->hasFocus() || w->focusWidget() == le) ? 1 : 0;
        }
    }
    return 0;
}

int mac_test_set_colorwell(MacWindowHandle win, const char* hex_color) {
    auto* w = asWindowWidget(win);
    if (!w || !hex_color) return 0;
    QColor c(QString::fromUtf8(hex_color));
    if (!c.isValid()) return 0;
    for (QWidget* child : w->findChildren<QWidget*>()) {
        if (child->inherits("ShimColorWell")) {
            QByteArray utf8 = c.name(QColor::HexArgb).toUtf8();
            mac_colorwell_trigger_from_ui(static_cast<MacViewHandle>(child), utf8.constData());
            return 1;
        }
    }
    return 0;
}

void mac_test_wait_ms(int ms) {
    QTest::qWait(ms > 0 ? ms : 10);
}

int mac_test_view_has_focus(MacViewHandle view) {
    auto* w = static_cast<QWidget*>(view);
    return (w && w->hasFocus()) ? 1 : 0;
}

void mac_test_view_set_focus(MacViewHandle view) {
    if (auto* w = static_cast<QWidget*>(view)) {
        w->setFocus(Qt::OtherFocusReason);
    }
}

int mac_test_outline_select_row(MacWindowHandle win, int row) {
    auto* w = asWindowWidget(win);
    if (!w) return 0;
    for (QListWidget* lw : w->findChildren<QListWidget*>()) {
        if (row >= 0 && row < lw->count()) {
            lw->setCurrentRow(row);
            return 1;
        }
    }
    return 0;
}

int mac_test_outline_selected_row(MacWindowHandle win) {
    auto* w = asWindowWidget(win);
    if (!w) return -1;
    for (QListWidget* lw : w->findChildren<QListWidget*>()) {
        return lw->currentRow();
    }
    return -1;
}

int mac_test_table_select_row(MacWindowHandle win, int row) {
    auto* w = asWindowWidget(win);
    if (!w) return 0;
    for (QTableWidget* tw : w->findChildren<QTableWidget*>()) {
        if (row >= 0 && row < tw->rowCount()) {
            tw->selectRow(row);
            tw->setCurrentCell(row, 0);
            return 1;
        }
    }
    return 0;
}

int mac_test_table_selected_row(MacWindowHandle win) {
    auto* w = asWindowWidget(win);
    if (!w) return -1;
    for (QTableWidget* tw : w->findChildren<QTableWidget*>()) {
        return tw->currentRow();
    }
    return -1;
}

int mac_test_table_row_count(MacWindowHandle win) {
    auto* w = asWindowWidget(win);
    if (!w) return -1;
    for (QTableWidget* tw : w->findChildren<QTableWidget*>()) {
        return tw->rowCount();
    }
    return -1;
}

int mac_test_click_toolbar_item(MacWindowHandle win, const char* label) {
    auto* w = asWindowWidget(win);
    if (!w || !label) return 0;
    QString target = QString::fromUtf8(label);
    for (QToolBar* tb : w->findChildren<QToolBar*>()) {
        for (QAction* act : tb->actions()) {
            if (act->text() == target && act->isEnabled()) {
                act->trigger();
                return 1;
            }
        }
    }
    return 0;
}

} // extern "C"
