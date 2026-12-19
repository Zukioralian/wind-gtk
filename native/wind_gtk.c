#include "wind_gtk.h"
#include <gtk/gtk.h>
#include <string.h>

extern int wind_main(void);

#define MAX_WIDGETS 1024
static GtkWidget *g_widgets[MAX_WIDGETS];
static int g_nwidgets = 1; /* 0 = invalid */

typedef struct { int code, a0, a1; } WgEv;
#define EV_CAP 128
static WgEv g_evq[EV_CAP];
static int g_evh = 0, g_evt = 0;
static int g_a0 = 0, g_a1 = 0;
static char *g_selected = NULL;
static gboolean g_updating_slider = FALSE;

/* List stores live in their own id space (not GtkWidgets). */
static GtkListStore *g_stores[MAX_WIDGETS];
static int g_nstores = 1; /* 0 = invalid */

/* Original pixbufs for images, keyed by widget id; values owned by the table. */
static GHashTable *g_orig_pixbufs = NULL;
/* GtkMenuItem for each menu created by wg_menu()/wg_menu_submenu(), keyed by menu widget id. */
static GHashTable *g_menu_items = NULL;
static char *g_clipboard_text = NULL;

typedef struct { int id, user_data; } WgMenuData;

static void push_ev(int code, int a0, int a1) {
    if ((g_evt + 1) % EV_CAP == g_evh) return;
    g_evq[g_evt].code = code;
    g_evq[g_evt].a0 = a0;
    g_evq[g_evt].a1 = a1;
    g_evt = (g_evt + 1) % EV_CAP;
}

static int reg_widget(GtkWidget *w) {
    if (!w || g_nwidgets >= MAX_WIDGETS) return 0;
    int id = g_nwidgets++;
    g_widgets[id] = w;
    return id;
}

static GtkWidget *get_w(int id) {
    return (id > 0 && id < g_nwidgets) ? g_widgets[id] : NULL;
}

static int reg_store(GtkListStore *s) {
    if (!s || g_nstores >= MAX_WIDGETS) return 0;
    int id = g_nstores++;
    g_stores[id] = s;
    return id;
}

static GtkListStore *get_store(int id) {
    return (id > 0 && id < g_nstores) ? g_stores[id] : NULL;
}

static void ensure_pixbuf_table(void) {
    if (!g_orig_pixbufs)
        g_orig_pixbufs = g_hash_table_new_full(g_direct_hash, g_direct_equal, NULL, g_object_unref);
}

static void ensure_menu_table(void) {
    if (!g_menu_items)
        g_menu_items = g_hash_table_new(g_direct_hash, g_direct_equal);
}

static void on_menu_item_activate(GtkMenuItem *item, gpointer data) {
    (void)item;
    WgMenuData *md = data;
    if (md) push_ev(WG_EV_MENU, md->id, md->user_data);
}

static void free_menu_data(gpointer data, GClosure *closure) {
    (void)closure;
    g_free(data);
}

static void on_destroy(GtkWidget *w, gpointer data) {
    (void)w; (void)data;
    push_ev(WG_EV_QUIT, 0, 0);
}

static void on_clicked(GtkWidget *w, gpointer data) {
    (void)w;
    push_ev(WG_EV_CLICK, GPOINTER_TO_INT(data), 0);
}

static gboolean on_key(GtkWidget *w, GdkEventKey *ev, gpointer data) {
    (void)w; (void)data;
    push_ev(WG_EV_KEY, (int)ev->keyval, 0);
    return FALSE;
}

static gboolean on_scroll(GtkWidget *w, GdkEventScroll *ev, gpointer data) {
    (void)w; (void)data;
    int dir = 0;
    if (ev->direction == GDK_SCROLL_UP) dir = 1;
    else if (ev->direction == GDK_SCROLL_DOWN) dir = -1;
    else if (ev->direction == GDK_SCROLL_SMOOTH) {
        if (ev->delta_y < 0) dir = 1;
        else if (ev->delta_y > 0) dir = -1;
    }
    if (dir != 0) push_ev(WG_EV_SCROLL, dir, 0);
    return FALSE;
}

static void on_slider_changed(GtkRange *r, gpointer data) {
    if (g_updating_slider) return;
    push_ev(WG_EV_SLIDER, GPOINTER_TO_INT(data), (int)gtk_range_get_value(r));
}

static void on_combo_changed(GtkComboBox *c, gpointer data) {
    push_ev(WG_EV_COMBO, GPOINTER_TO_INT(data), gtk_combo_box_get_active(c));
}

static void on_row_selected(GtkListBox *box, GtkListBoxRow *row, gpointer data) {
    (void)box;
    int idx = row ? gtk_list_box_row_get_index(row) : -1;
    push_ev(WG_EV_LIST, GPOINTER_TO_INT(data), idx);
}

static void on_tree_selection_changed(GtkTreeSelection *sel, gpointer data) {
    int idx = -1;
    GtkTreeModel *model = NULL;
    GtkTreeIter iter;
    if (gtk_tree_selection_get_selected(sel, &model, &iter)) {
        GtkTreePath *path = gtk_tree_model_get_path(model, &iter);
        if (path) {
            const int *indices = gtk_tree_path_get_indices(path);
            if (indices) idx = indices[0];
            gtk_tree_path_free(path);
        }
    }
    push_ev(WG_EV_LIST, GPOINTER_TO_INT(data), idx);
}

static gboolean on_context_menu(GtkWidget *w, GdkEventButton *ev, gpointer data) {
    (void)w;
    if (ev->type != GDK_BUTTON_PRESS || ev->button != 3) return FALSE;
    GtkWidget *menu = get_w(GPOINTER_TO_INT(data));
    if (!menu || !GTK_IS_MENU(menu)) return FALSE;
    gtk_widget_show_all(menu);
    gtk_menu_popup_at_pointer(GTK_MENU(menu), (GdkEvent *)ev);
    return TRUE;
}

void wg_init(void) {
    gtk_init(NULL, NULL);
}

int wg_pump(void) {
    while (gtk_events_pending())
        gtk_main_iteration_do(FALSE);
    if (g_evh == g_evt) return WG_EV_NONE;
    WgEv e = g_evq[g_evh];
    g_evh = (g_evh + 1) % EV_CAP;
    g_a0 = e.a0;
    g_a1 = e.a1;
    return e.code;
}

int wg_ev_arg(void) { return g_a0; }
int wg_ev_arg2(void) { return g_a1; }

void wg_quit(void) {
    push_ev(WG_EV_QUIT, 0, 0);
}

int wg_window(const char *title, int w, int h) {
    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), title ? title : "WindApp");
    gtk_window_set_default_size(GTK_WINDOW(win), w > 0 ? w : 800, h > 0 ? h : 600);
    gtk_window_set_position(GTK_WINDOW(win), GTK_WIN_POS_CENTER);
    gtk_widget_add_events(win, GDK_SCROLL_MASK | GDK_SMOOTH_SCROLL_MASK);
    g_signal_connect(win, "destroy", G_CALLBACK(on_destroy), NULL);
    g_signal_connect(win, "key-press-event", G_CALLBACK(on_key), NULL);
    g_signal_connect(win, "scroll-event", G_CALLBACK(on_scroll), NULL);
    return reg_widget(win);
}

void wg_window_title(int win_id, const char *title) {
    GtkWidget *w = get_w(win_id);
    if (w && GTK_IS_WINDOW(w)) gtk_window_set_title(GTK_WINDOW(w), title);
}

void wg_window_fullscreen(int win_id, int on) {
    GtkWidget *w = get_w(win_id);
    if (!w || !GTK_IS_WINDOW(w)) return;
    if (on) gtk_window_fullscreen(GTK_WINDOW(w));
    else gtk_window_unfullscreen(GTK_WINDOW(w));
}

void wg_show_all(int id) { GtkWidget *w = get_w(id); if (w) gtk_widget_show_all(w); }
void wg_show(int id)     { GtkWidget *w = get_w(id); if (w) gtk_widget_show(w); }
void wg_hide(int id)     { GtkWidget *w = get_w(id); if (w) gtk_widget_hide(w); }

int wg_box(int horizontal, int spacing) {
    GtkWidget *b = gtk_box_new(horizontal ? GTK_ORIENTATION_HORIZONTAL : GTK_ORIENTATION_VERTICAL, spacing);
    return reg_widget(b);
}

int wg_overlay(void) {
    return reg_widget(gtk_overlay_new());
}

static gboolean on_switch_state(GtkSwitch *s, gboolean state, gpointer data) {
    (void)s; (void)state;
    push_ev(WG_EV_CLICK, GPOINTER_TO_INT(data), 0);
    return FALSE;
}

int wg_scrolled(void) {
    return reg_widget(gtk_scrolled_window_new(NULL, NULL));
}

int wg_notebook(void) {
    return reg_widget(gtk_notebook_new());
}

void wg_notebook_add(int nb_id, int child_id, const char *title) {
    GtkWidget *nb = get_w(nb_id);
    GtkWidget *c = get_w(child_id);
    if (nb && c && GTK_IS_NOTEBOOK(nb))
        gtk_notebook_append_page(GTK_NOTEBOOK(nb), c, gtk_label_new(title ? title : ""));
}

int wg_separator(int horizontal) {
    return reg_widget(gtk_separator_new(horizontal ? GTK_ORIENTATION_HORIZONTAL : GTK_ORIENTATION_VERTICAL));
}

void wg_set_child(int parent_id, int child_id) {
    GtkWidget *p = get_w(parent_id);
    GtkWidget *c = get_w(child_id);
    if (p && c && GTK_IS_CONTAINER(p)) gtk_container_add(GTK_CONTAINER(p), c);
}

void wg_box_pack(int box_id, int child_id, int expand, int fill, int padding) {
    GtkWidget *b = get_w(box_id);
    GtkWidget *c = get_w(child_id);
    if (b && c && GTK_IS_BOX(b))
        gtk_box_pack_start(GTK_BOX(b), c, expand ? TRUE : FALSE, fill ? TRUE : FALSE, (guint)padding);
}

void wg_overlay_add(int overlay_id, int child_id, int pass_through) {
    GtkWidget *o = get_w(overlay_id);
    GtkWidget *c = get_w(child_id);
    if (o && c && GTK_IS_OVERLAY(o)) {
        gtk_overlay_add_overlay(GTK_OVERLAY(o), c);
        gtk_overlay_set_overlay_pass_through(GTK_OVERLAY(o), c, pass_through ? TRUE : FALSE);
    }
}

void wg_set_align(int id, int halign, int valign) {
    GtkWidget *w = get_w(id);
    if (!w) return;
    gtk_widget_set_halign(w, (GtkAlign)halign);
    gtk_widget_set_valign(w, (GtkAlign)valign);
}

void wg_set_margin(int id, int top, int bottom, int start, int end) {
    GtkWidget *w = get_w(id);
    if (!w) return;
    gtk_widget_set_margin_top(w, top);
    gtk_widget_set_margin_bottom(w, bottom);
    gtk_widget_set_margin_start(w, start);
    gtk_widget_set_margin_end(w, end);
}

void wg_set_size(int id, int w, int h) {
    GtkWidget *wid = get_w(id);
    if (wid) gtk_widget_set_size_request(wid, w, h);
}

int wg_label(const char *text) {
    return reg_widget(gtk_label_new(text ? text : ""));
}

void wg_label_set(int label_id, const char *text) {
    GtkWidget *w = get_w(label_id);
    if (!w || !GTK_IS_LABEL(w) || !text) return;
    const char *cur = gtk_label_get_text(GTK_LABEL(w));
    if (!cur || strcmp(cur, text) != 0)
        gtk_label_set_text(GTK_LABEL(w), text);
}

int wg_button(const char *label) {
    GtkWidget *b = gtk_button_new_with_label(label ? label : "");
    int id = reg_widget(b);
    if (id) g_signal_connect(b, "clicked", G_CALLBACK(on_clicked), GINT_TO_POINTER(id));
    return id;
}

int wg_icon_button(const char *icon_name) {
    GtkWidget *b = gtk_button_new();
    GtkWidget *img = gtk_image_new_from_icon_name(icon_name, GTK_ICON_SIZE_BUTTON);
    gtk_container_add(GTK_CONTAINER(b), img);
    int id = reg_widget(b);
    if (id) g_signal_connect(b, "clicked", G_CALLBACK(on_clicked), GINT_TO_POINTER(id));
    return id;
}

int wg_entry(const char *placeholder) {
    GtkWidget *e = gtk_entry_new();
    if (placeholder) gtk_entry_set_placeholder_text(GTK_ENTRY(e), placeholder);
    return reg_widget(e);
}

const char *wg_entry_get(int entry_id) {
    GtkWidget *w = get_w(entry_id);
    if (!w || !GTK_IS_ENTRY(w)) return "";
    return gtk_entry_get_text(GTK_ENTRY(w));
}

void wg_entry_set(int entry_id, const char *text) {
    GtkWidget *w = get_w(entry_id);
    if (w && GTK_IS_ENTRY(w) && text) gtk_entry_set_text(GTK_ENTRY(w), text);
}

int wg_check(const char *label, int active) {
    GtkWidget *c = gtk_check_button_new_with_label(label ? label : "");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(c), active ? TRUE : FALSE);
    int id = reg_widget(c);
    if (id) g_signal_connect(c, "toggled", G_CALLBACK(on_clicked), GINT_TO_POINTER(id));
    return id;
}

int wg_check_get(int check_id) {
    GtkWidget *w = get_w(check_id);
    if (!w || !GTK_IS_TOGGLE_BUTTON(w)) return 0;
    return gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(w)) ? 1 : 0;
}

int wg_switch(int active) {
    GtkWidget *s = gtk_switch_new();
    gtk_switch_set_active(GTK_SWITCH(s), active ? TRUE : FALSE);
    int id = reg_widget(s);
    if (id) g_signal_connect(s, "state-set", G_CALLBACK(on_switch_state), GINT_TO_POINTER(id));
    return id;
}

int wg_switch_get(int sw_id) {
    GtkWidget *w = get_w(sw_id);
    if (!w || !GTK_IS_SWITCH(w)) return 0;
    return gtk_switch_get_active(GTK_SWITCH(w)) ? 1 : 0;
}

int wg_textview(void) {
    return reg_widget(gtk_text_view_new());
}

void wg_textview_set(int tv_id, const char *text) {
    GtkWidget *w = get_w(tv_id);
    if (!w || !GTK_IS_TEXT_VIEW(w) || !text) return;
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(w));
    gtk_text_buffer_set_text(buf, text, -1);
}

const char *wg_textview_get(int tv_id) {
    static char *tv_buf = NULL;
    GtkWidget *w = get_w(tv_id);
    if (!w || !GTK_IS_TEXT_VIEW(w)) return "";
    GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(w));
    GtkTextIter start, end;
    gtk_text_buffer_get_bounds(buf, &start, &end);
    g_free(tv_buf);
    tv_buf = gtk_text_buffer_get_text(buf, &start, &end, FALSE);
    return tv_buf ? tv_buf : "";
}

void wg_set_sensitive(int widget_id, int sensitive) {
    GtkWidget *w = get_w(widget_id);
    if (w) gtk_widget_set_sensitive(w, sensitive ? TRUE : FALSE);
}

int wg_slider(int min_val, int max_val, int step) {
    GtkWidget *s = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL,
                                            (double)min_val, (double)max_val, (double)(step > 0 ? step : 1));
    int id = reg_widget(s);
    if (id) g_signal_connect(s, "value-changed", G_CALLBACK(on_slider_changed), GINT_TO_POINTER(id));
    return id;
}

void wg_slider_set(int slider_id, int val) {
    GtkWidget *w = get_w(slider_id);
    if (!w || !GTK_IS_RANGE(w)) return;
    g_updating_slider = TRUE;
    gtk_range_set_value(GTK_RANGE(w), (double)val);
    g_updating_slider = FALSE;
}

int wg_progress(void) {
    return reg_widget(gtk_progress_bar_new());
}

void wg_progress_set(int prog_id, double frac) {
    GtkWidget *w = get_w(prog_id);
    if (!w || !GTK_IS_PROGRESS_BAR(w)) return;
    if (frac < 0.0) frac = 0.0;
    if (frac > 1.0) frac = 1.0;
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(w), frac);
}

int wg_frame(const char *title) {
    return reg_widget(gtk_frame_new(title && title[0] ? title : NULL));
}

int wg_expander(const char *title) {
    return reg_widget(gtk_expander_new(title ? title : ""));
}

int wg_spinner(void) {
    return reg_widget(gtk_spinner_new());
}

void wg_spinner_start(int id) {
    GtkWidget *w = get_w(id);
    if (w && GTK_IS_SPINNER(w)) gtk_spinner_start(GTK_SPINNER(w));
}

void wg_spinner_stop(int id) {
    GtkWidget *w = get_w(id);
    if (w && GTK_IS_SPINNER(w)) gtk_spinner_stop(GTK_SPINNER(w));
}

void wg_tooltip(int id, const char *text) {
    GtkWidget *w = get_w(id);
    if (w) gtk_widget_set_tooltip_text(w, text ? text : "");
}

int wg_combo(void) {
    GtkWidget *c = gtk_combo_box_text_new();
    int id = reg_widget(c);
    if (id) g_signal_connect(c, "changed", G_CALLBACK(on_combo_changed), GINT_TO_POINTER(id));
    return id;
}

void wg_combo_add(int combo_id, const char *text) {
    GtkWidget *w = get_w(combo_id);
    if (w && GTK_IS_COMBO_BOX_TEXT(w) && text)
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(w), text);
}

int wg_combo_get(int combo_id) {
    GtkWidget *w = get_w(combo_id);
    if (!w || !GTK_IS_COMBO_BOX(w)) return -1;
    return gtk_combo_box_get_active(GTK_COMBO_BOX(w));
}

int wg_spin(int min_val, int max_val, int step) {
    GtkWidget *s = gtk_spin_button_new_with_range((double)min_val, (double)max_val, (double)(step > 0 ? step : 1));
    return reg_widget(s);
}

int wg_spin_get(int spin_id) {
    GtkWidget *w = get_w(spin_id);
    if (!w || !GTK_IS_SPIN_BUTTON(w)) return 0;
    return gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(w));
}

void wg_spin_set(int spin_id, int val) {
    GtkWidget *w = get_w(spin_id);
    if (w && GTK_IS_SPIN_BUTTON(w)) gtk_spin_button_set_value(GTK_SPIN_BUTTON(w), (double)val);
}

void wg_set_name(int id, const char *name) {
    GtkWidget *w = get_w(id);
    if (w && name) gtk_widget_set_name(w, name);
}

void wg_css(const char *css_text) {
    if (!css_text) return;
    GtkCssProvider *css = gtk_css_provider_new();
    GError *err = NULL;
    gtk_css_provider_load_from_data(css, css_text, -1, &err);
    if (err) {
        g_warning("wind-gtk CSS error: %s", err->message);
        g_clear_error(&err);
    }
    gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(css);
}

int wg_open_file_dialog(int parent_win_id, const char *title) {
    GtkWidget *p = get_w(parent_win_id);
    GtkFileChooserNative *d = gtk_file_chooser_native_new(
        title ? title : "Open", p && GTK_IS_WINDOW(p) ? GTK_WINDOW(p) : NULL,
        GTK_FILE_CHOOSER_ACTION_OPEN, "_Open", "_Cancel");
    if (gtk_native_dialog_run(GTK_NATIVE_DIALOG(d)) == GTK_RESPONSE_ACCEPT) {
        gchar *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d));
        if (path) {
            g_free(g_selected);
            g_selected = path;
            push_ev(WG_EV_FILE, 1, 0);
            g_object_unref(d);
            return 1;
        }
    }
    g_object_unref(d);
    return 0;
}

int wg_save_file_dialog(int parent_win_id, const char *title) {
    GtkWidget *p = get_w(parent_win_id);
    GtkFileChooserNative *d = gtk_file_chooser_native_new(
        title ? title : "Save", p && GTK_IS_WINDOW(p) ? GTK_WINDOW(p) : NULL,
        GTK_FILE_CHOOSER_ACTION_SAVE, "_Save", "_Cancel");
    gtk_file_chooser_set_do_overwrite_confirmation(GTK_FILE_CHOOSER(d), TRUE);
    if (gtk_native_dialog_run(GTK_NATIVE_DIALOG(d)) == GTK_RESPONSE_ACCEPT) {
        gchar *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(d));
        if (path) {
            g_free(g_selected);
            g_selected = path;
            push_ev(WG_EV_FILE, 1, 0);
            g_object_unref(d);
            return 1;
        }
    }
    g_object_unref(d);
    return 0;
}

void wg_msg_dialog(int parent_win_id, const char *title, const char *body) {
    GtkWidget *p = get_w(parent_win_id);
    GtkWidget *d = gtk_message_dialog_new(
        p && GTK_IS_WINDOW(p) ? GTK_WINDOW(p) : NULL,
        GTK_DIALOG_MODAL, GTK_MESSAGE_INFO, GTK_BUTTONS_OK,
        "%s", body ? body : "");
    if (title) gtk_window_set_title(GTK_WINDOW(d), title);
    gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
}

void wg_clipboard_set(const char *text) {
    if (!text) return;
    GtkClipboard *cb = gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
    gtk_clipboard_set_text(cb, text, -1);
}

const char *wg_selected_file(void) {
    return g_selected ? g_selected : "";
}

/* ---- ListBox ---- */

int wg_listbox(void) {
    GtkWidget *lb = gtk_list_box_new();
    int id = reg_widget(lb);
    if (id) g_signal_connect(lb, "row-selected", G_CALLBACK(on_row_selected), GINT_TO_POINTER(id));
    return id;
}

void wg_listbox_add(int list_id, const char *text) {
    GtkWidget *w = get_w(list_id);
    if (!w || !GTK_IS_LIST_BOX(w) || !text) return;
    gtk_list_box_insert(GTK_LIST_BOX(w), gtk_label_new(text), -1);
}

void wg_listbox_clear(int list_id) {
    GtkWidget *w = get_w(list_id);
    if (!w || !GTK_IS_LIST_BOX(w)) return;
    GList *children = gtk_container_get_children(GTK_CONTAINER(w));
    for (GList *it = children; it; it = it->next)
        gtk_widget_destroy(GTK_WIDGET(it->data));
    g_list_free(children);
}

int wg_listbox_selected(int list_id) {
    GtkWidget *w = get_w(list_id);
    if (!w || !GTK_IS_LIST_BOX(w)) return -1;
    GtkListBoxRow *row = gtk_list_box_get_selected_row(GTK_LIST_BOX(w));
    return row ? gtk_list_box_row_get_index(row) : -1;
}

void wg_listbox_select(int list_id, int index) {
    GtkWidget *w = get_w(list_id);
    if (!w || !GTK_IS_LIST_BOX(w)) return;
    if (index < 0) {
        gtk_list_box_unselect_all(GTK_LIST_BOX(w));
        return;
    }
    GtkListBoxRow *row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(w), index);
    if (row) gtk_list_box_select_row(GTK_LIST_BOX(w), row);
}

/* ---- TreeView + list store ---- */

int wg_liststore(int columns) {
    if (columns != 1 && columns != 2) return 0;
    GtkListStore *s = gtk_list_store_new(columns, G_TYPE_STRING, G_TYPE_STRING);
    return reg_store(s);
}

void wg_liststore_add(int store_id, const char *c1, const char *c2) {
    GtkListStore *s = get_store(store_id);
    if (!s) return;
    int n = gtk_tree_model_get_n_columns(GTK_TREE_MODEL(s));
    GtkTreeIter iter;
    gtk_list_store_append(s, &iter);
    if (n >= 1)
        gtk_list_store_set(s, &iter, 0, c1 ? c1 : "", -1);
    if (n >= 2)
        gtk_list_store_set(s, &iter, 1, c2 ? c2 : "", -1);
}

void wg_liststore_clear(int store_id) {
    GtkListStore *s = get_store(store_id);
    if (s) gtk_list_store_clear(s);
}

static int tree_selected_index(GtkTreeSelection *sel) {
    GtkTreeModel *model = NULL;
    GtkTreeIter iter;
    int idx = -1;
    if (gtk_tree_selection_get_selected(sel, &model, &iter)) {
        GtkTreePath *path = gtk_tree_model_get_path(model, &iter);
        if (path) {
            const int *indices = gtk_tree_path_get_indices(path);
            if (indices) idx = indices[0];
            gtk_tree_path_free(path);
        }
    }
    return idx;
}

int wg_treeview(int store_id) {
    GtkListStore *s = get_store(store_id);
    if (!s) return 0;
    GtkWidget *tv = gtk_tree_view_new_with_model(GTK_TREE_MODEL(s));
    if (!tv) return 0;
    int n = gtk_tree_model_get_n_columns(GTK_TREE_MODEL(s));
    for (int i = 0; i < n; i++) {
        GtkCellRenderer *r = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *col = gtk_tree_view_column_new();
        gtk_tree_view_column_set_title(col, i == 0 ? "1" : "2");
        gtk_tree_view_column_pack_start(col, r, TRUE);
        gtk_tree_view_column_add_attribute(col, r, "text", i);
        gtk_tree_view_append_column(GTK_TREE_VIEW(tv), col);
    }
    int id = reg_widget(tv);
    if (id) {
        GtkTreeSelection *sel = gtk_tree_view_get_selection(GTK_TREE_VIEW(tv));
        gtk_tree_selection_set_mode(sel, GTK_SELECTION_SINGLE);
        g_signal_connect(sel, "changed", G_CALLBACK(on_tree_selection_changed), GINT_TO_POINTER(id));
    }
    return id;
}

int wg_treeview_selected(int tree_id) {
    GtkWidget *w = get_w(tree_id);
    if (!w || !GTK_IS_TREE_VIEW(w)) return -1;
    return tree_selected_index(gtk_tree_view_get_selection(GTK_TREE_VIEW(w)));
}

/* ---- Image ---- */

static int register_pixbuf_image(GdkPixbuf *pb) {
    if (!pb) return 0;
    GtkWidget *img = gtk_image_new_from_pixbuf(pb);
    int id = reg_widget(img);
    if (id) {
        ensure_pixbuf_table();
        g_hash_table_insert(g_orig_pixbufs, GINT_TO_POINTER(id), pb);
    } else {
        g_object_unref(pb);
    }
    return id;
}

int wg_image_file(const char *path) {
    if (!path) return 0;
    GError *err = NULL;
    GdkPixbuf *pb = gdk_pixbuf_new_from_file(path, &err);
    if (!pb) {
        if (err) {
            g_warning("wind-gtk image error: %s", err->message);
            g_error_free(err);
        }
        return 0;
    }
    return register_pixbuf_image(pb);
}

int wg_image_icon(const char *icon_name, int icon_size) {
    if (!icon_name) return 0;
    GtkIconSize sz = icon_size > 0 ? (GtkIconSize)icon_size : GTK_ICON_SIZE_BUTTON;
    gint px = 16;
    if (!gtk_icon_size_lookup(sz, &px, NULL)) px = 16;
    GError *err = NULL;
    GdkPixbuf *pb = gtk_icon_theme_load_icon(gtk_icon_theme_get_default(),
                                             icon_name, px, GTK_ICON_LOOKUP_FORCE_SIZE, &err);
    if (!pb) {
        if (err) g_error_free(err);
        return 0;
    }
    return register_pixbuf_image(pb);
}

void wg_image_scale(int image_id, int max_w, int max_h) {
    GtkWidget *w = get_w(image_id);
    if (!w || !GTK_IS_IMAGE(w) || max_w <= 0 || max_h <= 0) return;
    ensure_pixbuf_table();
    GdkPixbuf *orig = g_hash_table_lookup(g_orig_pixbufs, GINT_TO_POINTER(image_id));
    if (!orig) orig = gtk_image_get_pixbuf(GTK_IMAGE(w));
    if (!orig) return;
    int pw = gdk_pixbuf_get_width(orig);
    int ph = gdk_pixbuf_get_height(orig);
    if (pw <= 0 || ph <= 0) return;
    if (pw <= max_w && ph <= max_h) {
        gtk_image_set_from_pixbuf(GTK_IMAGE(w), orig);
        return;
    }
    double sx = (double)max_w / (double)pw;
    double sy = (double)max_h / (double)ph;
    double scale = sx < sy ? sx : sy;
    int nw = (int)(pw * scale + 0.5);
    int nh = (int)(ph * scale + 0.5);
    if (nw < 1) nw = 1;
    if (nh < 1) nh = 1;
    GdkPixbuf *scaled = gdk_pixbuf_scale_simple(orig, nw, nh, GDK_INTERP_BILINEAR);
    if (!scaled) return;
    gtk_image_set_from_pixbuf(GTK_IMAGE(w), scaled);
    g_object_unref(scaled);
}

/* ---- Clipboard ---- */

const char *wg_clipboard_get(void) {
    GtkClipboard *cb = gtk_clipboard_get(GDK_SELECTION_CLIPBOARD);
    gchar *text = gtk_clipboard_wait_for_text(cb);
    g_free(g_clipboard_text);
    g_clipboard_text = text;
    return g_clipboard_text ? g_clipboard_text : "";
}

/* ---- Menus ---- */

int wg_menubar(void) {
    return reg_widget(gtk_menu_bar_new());
}

static int make_menu_with_item(const char *title, GtkWidget **out_item) {
    GtkWidget *menu = gtk_menu_new();
    GtkWidget *item = gtk_menu_item_new_with_label(title ? title : "");
    gtk_menu_item_set_submenu(GTK_MENU_ITEM(item), menu);
    int id = reg_widget(menu);
    if (!id) {
        gtk_widget_destroy(item);
        return 0;
    }
    ensure_menu_table();
    g_hash_table_insert(g_menu_items, GINT_TO_POINTER(id), item);
    if (out_item) *out_item = item;
    return id;
}

int wg_menu(const char *title) {
    return make_menu_with_item(title, NULL);
}

int wg_menu_submenu(int menu_id, const char *title) {
    GtkWidget *parent = get_w(menu_id);
    if (!parent || !GTK_IS_MENU_SHELL(parent)) return 0;
    GtkWidget *item = NULL;
    int id = make_menu_with_item(title, &item);
    if (!id) return 0;
    gtk_menu_shell_append(GTK_MENU_SHELL(parent), item);
    return id;
}

void wg_menubar_add(int menubar_id, int menu_id) {
    GtkWidget *bar = get_w(menubar_id);
    if (!bar || !GTK_IS_MENU_BAR(bar) || !g_menu_items) return;
    gpointer key = GINT_TO_POINTER(menu_id);
    GtkWidget *item = g_hash_table_lookup(g_menu_items, key);
    if (!item) return;
    g_hash_table_remove(g_menu_items, key);
    gtk_menu_shell_append(GTK_MENU_SHELL(bar), item);
}

int wg_menu_item(int menu_id, const char *label, int user_data) {
    GtkWidget *menu = get_w(menu_id);
    if (!menu || !GTK_IS_MENU_SHELL(menu)) return 0;
    GtkWidget *item = gtk_menu_item_new_with_label(label ? label : "");
    int id = reg_widget(item);
    if (!id) {
        gtk_widget_destroy(item);
        return 0;
    }
    WgMenuData *md = g_new0(WgMenuData, 1);
    md->id = id;
    md->user_data = user_data;
    g_signal_connect_data(item, "activate", G_CALLBACK(on_menu_item_activate), md, free_menu_data, 0);
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), item);
    return id;
}

int wg_menu_separator(int menu_id) {
    GtkWidget *menu = get_w(menu_id);
    if (!menu || !GTK_IS_MENU_SHELL(menu)) return 0;
    GtkWidget *sep = gtk_separator_menu_item_new();
    int id = reg_widget(sep);
    if (!id) {
        gtk_widget_destroy(sep);
        return 0;
    }
    gtk_menu_shell_append(GTK_MENU_SHELL(menu), sep);
    return id;
}

int wg_context_menu(void) {
    return reg_widget(gtk_menu_new());
}

void wg_context_menu_attach(int widget_id, int menu_id) {
    GtkWidget *w = get_w(widget_id);
    GtkWidget *menu = get_w(menu_id);
    if (!w || !menu || !GTK_IS_MENU(menu)) return;
    gtk_widget_add_events(w, GDK_BUTTON_PRESS_MASK);
    g_signal_connect(w, "button-press-event", G_CALLBACK(on_context_menu), GINT_TO_POINTER(menu_id));
}

void wg_menu_popup(int menu_id, int widget_id) {
    GtkWidget *menu = get_w(menu_id);
    if (!menu || !GTK_IS_MENU(menu)) return;
    GtkWidget *w = get_w(widget_id);
    gtk_widget_show_all(menu);
    if (w) gtk_menu_popup_at_widget(GTK_MENU(menu), w, GDK_GRAVITY_SOUTH_WEST, GDK_GRAVITY_NORTH_WEST, NULL);
    else gtk_menu_popup_at_pointer(GTK_MENU(menu), NULL);
}

int main(void) {
    return wind_main();
}
