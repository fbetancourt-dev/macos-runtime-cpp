#ifndef MACOS_SHIM_H
#define MACOS_SHIM_H

#ifdef __cplusplus
extern "C" {
#endif

typedef void* MacAppHandle;
typedef void* MacWindowHandle;
typedef void* MacViewHandle;
typedef void* MacMenuHandle;
typedef void* MacToolbarHandle;
typedef void* MacBezierPathHandle;

typedef void (*MacCallback)(void* user_data);
typedef void (*MacIndexCallback)(int index, void* user_data);
typedef void (*MacBoolCallback)(int checked, void* user_data);
typedef void (*MacDoubleCallback)(double value, void* user_data);
typedef void (*MacTextCallback)(const char* text, void* user_data);
typedef void (*MacPanCallback)(double dx, double dy, void* user_data);
typedef void (*MacZoomAtCallback)(double cx, double cy, double factor, void* user_data);
typedef void (*MacResetCallback)(void* user_data);

/* Application lifecycle & Global/Window Menu */
MacAppHandle mac_app_init(int argc, char** argv);
int mac_app_run(MacAppHandle app);
void mac_app_quit(MacAppHandle app);
void mac_app_set_main_menu(MacAppHandle app, MacMenuHandle menu);
void mac_app_set_idle_tick(MacAppHandle app, MacCallback cb, void* user_data);

/* Menu construction (AppKit NSMenu -> Global Top Bar via DBus / QMenuBar fallback) */
MacMenuHandle mac_menu_create(const char* title);
void mac_menu_add_item(MacMenuHandle menu, const char* title, const char* key_equiv, MacCallback cb, void* user_data);
void mac_menu_add_item_ex(MacMenuHandle menu, const char* title, const char* key_equiv, int enabled, int toggle_type, int toggle_state, MacCallback cb, void* user_data);
void mac_menu_add_separator(MacMenuHandle menu);
void mac_menu_add_submenu(MacMenuHandle parent, MacMenuHandle child);

/* Window */
MacWindowHandle mac_window_create(const char* title, int width, int height, int dark);
void mac_window_set_title(MacWindowHandle win, const char* title);
void mac_window_set_content(MacWindowHandle win, MacViewHandle root);
void mac_window_set_menu(MacWindowHandle win, MacMenuHandle menu);
void mac_window_show(MacWindowHandle win);
void mac_window_activate(MacWindowHandle win);
void mac_window_close(MacWindowHandle win);
int mac_window_is_alive(MacWindowHandle win);
int mac_window_save_png(MacWindowHandle win, const char* png_path);
void mac_window_present_sheet(MacWindowHandle parent, MacViewHandle content, int width, int height, MacCallback on_dismiss, void* user_data);
void mac_window_dismiss_sheet(MacWindowHandle parent);
void mac_window_present_popover(MacWindowHandle parent, MacViewHandle content, int width, int height, MacCallback on_dismiss, void* user_data);
void mac_window_dismiss_popover(MacWindowHandle parent);

/* Native Modal Panels & Alerts (QFileDialog / QMessageBox) */
int mac_open_panel_run(MacWindowHandle parent, const char* title, int can_choose_files, int can_choose_dirs, int allow_multiple, char* out_buf, int buf_len);
int mac_open_panel_run_filtered(MacWindowHandle parent, const char* title, const char* filter_spec, int can_choose_files, int can_choose_dirs, int allow_multiple, char* out_buf, int buf_len);
int mac_save_panel_run(MacWindowHandle parent, const char* title, const char* default_name, char* out_buf, int buf_len);
/* style: 0=warning, 1=informational, 2=critical; returns 1000/1001/1002 */
int mac_alert_run(MacWindowHandle parent, const char* title, const char* info, int style, const char* btn1, const char* btn2, const char* btn3);

/* Containers & Layout */
MacViewHandle mac_view_create(void);
void mac_view_bind_release(MacViewHandle view, MacCallback on_release, void* user_data);
void mac_view_add_subview(MacViewHandle parent, MacViewHandle child);
void mac_view_set_frame(MacViewHandle view, int x, int y, int width, int height, int parent_height);
void mac_view_set_frame_size(MacViewHandle view, int width, int height);
void mac_view_set_enabled(MacViewHandle view, int enabled);
void mac_view_set_full_width(MacViewHandle view, int full_width);

MacViewHandle mac_splitview_create(int vertical);
void mac_splitview_add_pane(MacViewHandle split, MacViewHandle pane, int stretch);

MacViewHandle mac_glass_sidebar_create(int dark);
void mac_glass_sidebar_add_view(MacViewHandle sidebar, MacViewHandle child, int stretch);

/* align: 0=left, 1=center, 2=right */
MacViewHandle mac_stack_create(int vertical, int spacing);
void mac_stack_add_view(MacViewHandle stack, MacViewHandle child, int stretch, int align);
void mac_stack_add_spacer(MacViewHandle stack);
void mac_stack_clear(MacViewHandle stack);

MacViewHandle mac_box_create(const char* title, int dark);
void mac_box_add_view(MacViewHandle box, MacViewHandle child);

MacViewHandle mac_scrollview_create(MacViewHandle content);
MacViewHandle mac_tabview_create(void);
void mac_tabview_add_tab(MacViewHandle tabview, const char* title, MacViewHandle page);

/* Controls */
/* style: 0=body, 1=title, 2=header, 3=caption */
MacViewHandle mac_label_create(const char* text, int style, int dark);
MacViewHandle mac_label_set_font(MacViewHandle lbl, int size_pt, int bold, int dark);
void mac_label_set_text(MacViewHandle lbl, const char* text);
/* btn_style: 0=normal, 1=primary, 2=destructive, 3=borderless */
MacViewHandle mac_button_create(const char* title, int primary, MacCallback cb, void* user_data);
MacViewHandle mac_button_create_styled(const char* title, int btn_style, int enabled, MacCallback cb, void* user_data);
MacViewHandle mac_checkbox_create(const char* title, int checked, MacBoolCallback cb, void* user_data);
MacViewHandle mac_radio_create(const char* title, int checked, MacBoolCallback cb, void* user_data);
MacViewHandle mac_segmented_create(const char** items, int count, int selected, int dark, MacIndexCallback cb, void* user_data);
MacViewHandle mac_popup_create(const char** items, int count, int selected, MacIndexCallback cb, void* user_data);
MacViewHandle mac_slider_create(double min_val, double max_val, double value, MacDoubleCallback cb, void* user_data);
MacViewHandle mac_stepper_create(double min_val, double max_val, double value, MacDoubleCallback cb, void* user_data);
MacViewHandle mac_stepper_create_step(double min_val, double max_val, double value, double step, MacDoubleCallback cb, void* user_data);
MacViewHandle mac_progress_create(double value, int indeterminate);
MacViewHandle mac_datepicker_create(void);
void mac_datepicker_set_epoch(MacViewHandle view, double epoch_sec);
void mac_datepicker_set_callback(MacViewHandle view, MacDoubleCallback cb, void* user_data);
MacViewHandle mac_colorwell_create(const char* hex_color, MacTextCallback cb, void* user_data);
MacViewHandle mac_colorwell_create_ex(const char* hex_color, int supports_opacity, int expanded_style, MacTextCallback cb, void* user_data);
void mac_colorwell_set_key(MacViewHandle well, int key);
void mac_colorwell_set_key_str(MacViewHandle well, const char* key);
void mac_colorwell_trigger_from_ui(MacViewHandle well, const char* hex_color);
MacViewHandle mac_color_view_create(const char* hex_color);

MacViewHandle mac_outline_create(const char** items, int count, MacIndexCallback cb, void* user_data);
MacViewHandle mac_outline_add_item(MacViewHandle outline, const char* text);
void mac_outline_update_rows(MacViewHandle outline, const char** items, const char** row_ids, int count, const char* selected_id, MacIndexCallback cb, void* user_data);

MacViewHandle mac_table_create(const char** cols, int col_count);
void mac_table_add_column(MacViewHandle tbl, const char* title);
void mac_table_add_row(MacViewHandle tbl, const char** cells, int cell_count);
void mac_table_clear(MacViewHandle tbl);
void mac_table_set_selection_callback(MacViewHandle tbl, MacIndexCallback cb, void* user_data);
void mac_table_sync_rows(MacViewHandle tbl, const char** row_ids, const char** cells_flat, int row_count, int col_count, const char* selected_id);

MacViewHandle mac_image_sf_create(const char* symbol_name, int width, int height, int dark);
MacViewHandle mac_textfield_create(const char* placeholder, MacTextCallback cb, void* user_data);
void mac_textfield_set_placeholder(MacViewHandle view, const char* placeholder);
void mac_textfield_set_text(MacViewHandle view, const char* text);
void mac_textfield_set_masked(MacViewHandle view, int masked);
void mac_popup_set_items(MacViewHandle view, const char** items, int count);
void mac_slider_set_value(MacViewHandle view, double min_val, double max_val, double value);
void mac_progress_set_value(MacViewHandle view, double value);
MacViewHandle mac_textview_create(const char* initial_text, const char* placeholder);
void mac_textview_set_text(MacViewHandle view, const char* text);
void mac_textview_set_callback(MacViewHandle view, MacTextCallback cb, void* user_data);
MacViewHandle mac_pathcontrol_create(const char* path, int dark);
MacViewHandle mac_levelindicator_create(int value, int max_val, int dark);
MacViewHandle mac_chart_create(const char** labels, const double* values, int count, int dark);
MacViewHandle mac_markdown_create(const char* md, int dark);
MacViewHandle mac_lottie_create(const char* anim_name, int dark);

/* NSToolbar (backed by QToolBar) */
MacToolbarHandle mac_toolbar_create(const char* identifier);
void mac_toolbar_add_item(MacToolbarHandle tb, const char* identifier, const char* label, const char* sf_symbol, MacCallback cb, void* user_data);
void mac_toolbar_add_view_item(MacToolbarHandle tb, const char* identifier, MacViewHandle view);
void mac_toolbar_set_item_enabled(MacToolbarHandle tb, const char* identifier, int enabled);
void mac_toolbar_set_item_tooltip(MacToolbarHandle tb, const char* identifier, const char* tooltip);
void mac_toolbar_add_separator(MacToolbarHandle tb);
void mac_toolbar_add_flexible_space(MacToolbarHandle tb);
void mac_toolbar_set_display_mode(MacToolbarHandle tb, int mode);
void mac_window_set_toolbar(MacWindowHandle win, MacToolbarHandle tb);
void mac_window_set_toolbar_style(MacWindowHandle win, MacToolbarHandle tb, int expanded);

/* NSBezierPath (backed by QPainterPath) */
MacBezierPathHandle mac_bezier_create(void);
void mac_bezier_destroy(MacBezierPathHandle path);
void mac_bezier_remove_all_points(MacBezierPathHandle path);
void mac_bezier_move_to(MacBezierPathHandle path, double x, double y);
void mac_bezier_line_to(MacBezierPathHandle path, double x, double y);
void mac_bezier_curve_to(MacBezierPathHandle path, double cp1x, double cp1y, double cp2x, double cp2y, double x, double y);
void mac_bezier_quad_to(MacBezierPathHandle path, double cpx, double cpy, double x, double y);
void mac_bezier_append_rect(MacBezierPathHandle path, double x, double y, double w, double h);
void mac_bezier_append_rounded_rect(MacBezierPathHandle path, double x, double y, double w, double h, double rx, double ry);
void mac_bezier_append_oval(MacBezierPathHandle path, double x, double y, double w, double h);
void mac_bezier_append_arc(MacBezierPathHandle path, double cx, double cy, double r, double start_deg, double end_deg, int clockwise);
void mac_bezier_append_path(MacBezierPathHandle dst, MacBezierPathHandle src);
void mac_bezier_close(MacBezierPathHandle path);
void mac_bezier_set_winding_rule(MacBezierPathHandle path, int even_odd);
int mac_bezier_is_empty(MacBezierPathHandle path);
void mac_bezier_current_point(MacBezierPathHandle path, double* x, double* y);
int mac_bezier_contains(MacBezierPathHandle path, double x, double y);
void mac_bezier_bounds(MacBezierPathHandle path, double* x, double* y, double* w, double* h);
int mac_bezier_element_count(MacBezierPathHandle path);
int mac_bezier_element_at(MacBezierPathHandle path, int index, int* type, double* x, double* y);

/* Standard macOS/iOS Pan & Zoom Gesture Recognizer (Trackpad + Physical Mouse) */
void mac_gesture_attach_pan_zoom(MacViewHandle view, MacPanCallback on_pan, MacZoomAtCallback on_zoom_at, MacResetCallback on_reset, void* user_data);

/* Incremental view reconciliation helpers */
void mac_view_destroy(MacViewHandle view);
void mac_stack_detach_all(MacViewHandle stack);
void mac_button_update(MacViewHandle btn, const char* title, int btn_style, int enabled, MacCallback cb, void* user_data);
void mac_checkbox_update(MacViewHandle chk, const char* title, int checked, MacBoolCallback cb, void* user_data);
void mac_textfield_update(MacViewHandle tf, const char* placeholder, const char* text, MacTextCallback cb, void* user_data);
void mac_slider_update(MacViewHandle sl, double min_val, double max_val, double value, MacDoubleCallback cb, void* user_data);
void mac_segmented_set_selected(MacViewHandle seg, int selected);
void mac_color_view_set_color(MacViewHandle view, const char* hex_color);
void mac_colorwell_update(MacViewHandle well, const char* hex_color, int supports_opacity, int style_mode, MacTextCallback cb, void* user_data);

#ifdef __cplusplus
}
#endif

#endif /* MACOS_SHIM_H */
