#ifndef MACOS_SHIM_TEST_H
#define MACOS_SHIM_TEST_H

#include "MacOSShim.h"

#ifdef __cplusplus
extern "C" {
#endif

int mac_test_click_button(MacWindowHandle win, const char* title);
int mac_test_set_text(MacWindowHandle win, const char* placeholder, const char* text);
int mac_test_find_label(MacWindowHandle win, const char* text);
int mac_test_lineedit_has_focus(MacWindowHandle win, const char* placeholder);
int mac_test_set_colorwell(MacWindowHandle win, const char* hex_color);
void mac_test_wait_ms(int ms);
int mac_test_view_has_focus(MacViewHandle view);
void mac_test_view_set_focus(MacViewHandle view);
int mac_test_outline_select_row(MacWindowHandle win, int row);
int mac_test_outline_selected_row(MacWindowHandle win);
int mac_test_table_select_row(MacWindowHandle win, int row);
int mac_test_table_selected_row(MacWindowHandle win);
int mac_test_table_row_count(MacWindowHandle win);
int mac_test_click_toolbar_item(MacWindowHandle win, const char* label);

#ifdef __cplusplus
}
#endif

#endif /* MACOS_SHIM_TEST_H */
