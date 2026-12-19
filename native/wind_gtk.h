#ifndef WIND_GTK_H
#define WIND_GTK_H

/* Event codes */
enum {
    WG_EV_NONE    = 0,
    WG_EV_QUIT    = 1,
    WG_EV_CLICK   = 2,   /* a0 = widget id */
    WG_EV_KEY     = 3,   /* a0 = keyval */
    WG_EV_SLIDER  = 4,   /* a0 = widget id, a1 = value (int) */
    WG_EV_FILE    = 5,   /* a0 = 1 if accepted */
    WG_EV_MOUSE   = 6,   /* a0 = button, a1 = x */
    WG_EV_SCROLL  = 7,   /* a0 = dir (+1 / -1) */
    WG_EV_COMBO   = 8,   /* a0 = widget id, a1 = active index */
    WG_EV_LIST    = 9,   /* a0 = widget id (listbox/treeview), a1 = selected index (-1 if none) */
    WG_EV_MENU    = 10   /* a0 = menu item id, a1 = user data passed on creation */
};

/* Lifecycle & event loop */
void wg_init(void);
int  wg_pump(void);
int  wg_ev_arg(void);
int  wg_ev_arg2(void);
void wg_quit(void);

/* Window */
int  wg_window(const char *title, int w, int h);
void wg_window_title(int win_id, const char *title);
void wg_window_fullscreen(int win_id, int on);
void wg_show_all(int widget_id);
void wg_show(int widget_id);
void wg_hide(int widget_id);

/* Containers & layout */
int  wg_box(int horizontal, int spacing);
int  wg_overlay(void);
int  wg_scrolled(void);
int  wg_notebook(void);
void wg_notebook_add(int nb_id, int child_id, const char *title);
int  wg_separator(int horizontal);
void wg_set_child(int parent_id, int child_id);
void wg_box_pack(int box_id, int child_id, int expand, int fill, int padding);
void wg_overlay_add(int overlay_id, int child_id, int pass_through);
void wg_set_align(int widget_id, int halign, int valign);
void wg_set_margin(int widget_id, int top, int bottom, int start, int end);
void wg_set_size(int widget_id, int w, int h);

/* Widgets */
int  wg_label(const char *text);
void wg_label_set(int label_id, const char *text);
int  wg_button(const char *label);
int  wg_icon_button(const char *icon_name);
int  wg_entry(const char *placeholder);
const char *wg_entry_get(int entry_id);
void wg_entry_set(int entry_id, const char *text);
int  wg_check(const char *label, int active);
int  wg_check_get(int check_id);
int  wg_switch(int active);
int  wg_switch_get(int sw_id);
int  wg_textview(void);
void wg_textview_set(int tv_id, const char *text);
const char *wg_textview_get(int tv_id);
int  wg_slider(int min_val, int max_val, int step);
void wg_slider_set(int slider_id, int val);
int  wg_progress(void);
void wg_progress_set(int prog_id, double frac);
int  wg_combo(void);
void wg_combo_add(int combo_id, const char *text);
int  wg_combo_get(int combo_id);
int  wg_spin(int min_val, int max_val, int step);
int  wg_spin_get(int spin_id);
void wg_spin_set(int spin_id, int val);
void wg_set_sensitive(int widget_id, int sensitive);

/* Styling */
void wg_set_name(int widget_id, const char *name);
void wg_css(const char *css_text);

/* Dialogs */
int         wg_open_file_dialog(int parent_win_id, const char *title);
int         wg_save_file_dialog(int parent_win_id, const char *title);
void        wg_msg_dialog(int parent_win_id, const char *title, const char *body);
void        wg_clipboard_set(const char *text);
const char *wg_selected_file(void);

int         wg_frame(const char *title);
int         wg_expander(const char *title);
int         wg_spinner(void);
void        wg_spinner_start(int id);
void        wg_spinner_stop(int id);
void        wg_tooltip(int id, const char *text);

/* ListBox */
int  wg_listbox(void);
void wg_listbox_add(int list_id, const char *text);
void wg_listbox_clear(int list_id);
int  wg_listbox_selected(int list_id);              /* -1 if none */
void wg_listbox_select(int list_id, int index);     /* -1 clears selection */

/* TreeView + list store (1 or 2 string columns) */
int  wg_liststore(int columns);                     /* columns: 1 or 2, 0 on error */
void wg_liststore_add(int store_id, const char *c1, const char *c2); /* c2 may be NULL for 1 column */
void wg_liststore_clear(int store_id);
int  wg_treeview(int store_id);                     /* returns widget id, 0 on error */
int  wg_treeview_selected(int tree_id);             /* -1 if none */
/* Use wg_scrolled() + wg_set_child(scrolled_id, tree_id) to attach. */

/* Image */
int  wg_image_file(const char *path);               /* 0 if file could not be loaded */
int  wg_image_icon(const char *icon_name, int icon_size); /* GtkIconSize enum, 0 = GTK_ICON_SIZE_BUTTON; 0 on error */
void wg_image_scale(int image_id, int max_w, int max_h);  /* fit inside box, keeps aspect ratio, never upscales */

/* Clipboard */
const char *wg_clipboard_get(void);                 /* static buffer, valid until next call */

/* Menus */
int  wg_menubar(void);
int  wg_menu(const char *title);                    /* menu/submenu; attach with wg_menubar_add or wg_menu_submenu */
int  wg_menu_submenu(int menu_id, const char *title); /* append nested submenu, returns its menu id */
void wg_menubar_add(int menubar_id, int menu_id);
int  wg_menu_item(int menu_id, const char *label, int user_data); /* click -> WG_EV_MENU */
int  wg_menu_separator(int menu_id);
int  wg_context_menu(void);                         /* standalone popup menu */
void wg_context_menu_attach(int widget_id, int menu_id); /* right click on widget opens menu */
void wg_menu_popup(int menu_id, int widget_id);     /* show menu at widget */

#endif
