# Документация wind-gtk

Подключение в `.wnd`:

```wind
c.import <wind_gtk>
use gtk
```

## Жизненный цикл и события

- `wg_init()` - инициализация GTK3.
- `wg_pump() -> int` - обработка событий GTK, возвращает код события (`GTK_EV_NONE`, `GTK_EV_QUIT`, `GTK_EV_CLICK`, `GTK_EV_KEY`, `GTK_EV_SLIDER`, `GTK_EV_FILE`, `GTK_EV_MOUSE`, `GTK_EV_SCROLL`, `GTK_EV_COMBO`).
- `wg_ev_arg() -> int`, `wg_ev_arg2() -> int` - аргументы последнего события.
- `wg_quit()` - отправка `GTK_EV_QUIT`.

## Окна и контейнеры

- `wg_window(title, w, h) -> int` - создать окно.
- `wg_window_title(win_id, title)` - изменить заголовок.
- `wg_window_fullscreen(win_id, enable)` - полный экран (`1` / `0`).
- `wg_show_all(id)`, `wg_show(id)`, `wg_hide(id)` - управление видимостью.
- `wg_box(horizontal, spacing) -> int` - контейнер (`1` горизонтальный, `0` вертикальный).
- `wg_overlay() -> int`, `wg_overlay_add(overlay_id, child_id, pass_through)` - наложение.
- `wg_scrolled() -> int` - прокручиваемый контейнер.
- `wg_notebook() -> int`, `wg_notebook_add(nb_id, child_id, title)` - вкладки.
- `wg_frame(title) -> int` - рамка с заголовком.
- `wg_expander(title) -> int` - сворачиваемый блок.
- `wg_separator(horizontal) -> int` - разделитель.
- `wg_set_child(parent_id, child_id)`, `wg_box_pack(box_id, child_id, expand, fill, padding)`.
- `wg_set_align(id, halign, valign)`, `wg_set_margin(id, top, bottom, start, right)`, `wg_set_size(id, w, h)`.

## Виджеты и стили

- `wg_label(text) -> int`, `wg_label_set(id, text)`.
- `wg_button(label) -> int`, `wg_icon_button(icon_name) -> int`.
- `wg_entry(placeholder) -> int`, `wg_entry_get(id) -> str`, `wg_entry_set(id, text)`.
- `wg_check(label, active) -> int`, `wg_check_get(id) -> int`.
- `wg_switch(active) -> int`, `wg_switch_get(id) -> int`.
- `wg_slider(min, max, step) -> int`, `wg_slider_set(id, val)`.
- `wg_progress() -> int`, `wg_progress_set(id, frac)`.
- `wg_spinner() -> int`, `wg_spinner_start(id)`, `wg_spinner_stop(id)` - индикатор загрузки.
- `wg_spin(min, max, step) -> int`, `wg_spin_get(id) -> int`, `wg_spin_set(id, val)`.
- `wg_combo() -> int`, `wg_combo_add(id, text)`, `wg_combo_get(id) -> int`.
- `wg_textview() -> int`, `wg_textview_set(id, text)`, `wg_textview_get(id) -> str`.
- `wg_set_sensitive(id, sensitive)`, `wg_set_name(id, name)`, `wg_tooltip(id, text)`, `wg_css(css_text)`.

## Диалоги и буфер обмена

- `wg_open_file_dialog(win_id, title) -> int`, `wg_save_file_dialog(win_id, title) -> int`, `wg_selected_file() -> str`.
- `wg_msg_dialog(win_id, title, body)`.
- `wg_clipboard_set(text)`.
