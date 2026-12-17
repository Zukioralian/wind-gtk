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

int main(void) {
    return wind_main();
}
