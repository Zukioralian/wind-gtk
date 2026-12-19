# Документация wind-gtk

Подключение в `.wnd`:

```wind
c.import <wind_gtk>
use gtk
```

## Жизненный цикл и события

- `wg_init()` - инициализация GTK3.
- `wg_pump() -> int` - обработка событий GTK, возвращает код события (`GTK_EV_NONE`, `GTK_EV_QUIT`, `GTK_EV_CLICK`, `GTK_EV_KEY`, `GTK_EV_SLIDER`, `GTK_EV_FILE`, `GTK_EV_MOUSE`, `GTK_EV_SCROLL`, `GTK_EV_COMBO`, `GTK_EV_LIST`, `GTK_EV_MENU`).
- `wg_ev_arg() -> int`, `wg_ev_arg2() -> int` - аргументы последнего события. Для `GTK_EV_LIST` это id виджета и индекс выбранной строки (`-1` если выбор снят). Для `GTK_EV_MENU` это id пункта меню и `user_data`, переданный при создании пункта.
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
- `wg_clipboard_set(text)` - записать текст в системный буфер обмена.
- `wg_clipboard_get() -> str` - прочитать текст из буфера обмена (пустая строка, если текста нет). Возвращает строку, которую Wind копирует (`copy_cstr`).

## ListBox

- `wg_listbox() -> int` - список строк.
- `wg_listbox_add(list_id, text)` - добавить строку с подписью.
- `wg_listbox_clear(list_id)` - удалить все строки.
- `wg_listbox_selected(list_id) -> int` - индекс выбранной строки или `-1`.
- `wg_listbox_select(list_id, index)` - выбрать строку по индексу (`-1` снимает выбор).
- При выборе строки приходит событие `GTK_EV_LIST`: `wg_ev_arg()` - id списка, `wg_ev_arg2()` - индекс строки или `-1`.

## TreeView и список

- `wg_liststore(columns) -> int` - создать хранилище строк (`columns`: `1` или `2`, только строковые ячейки). Id хранилища живёт в отдельном пространстве от id виджетов.
- `wg_liststore_add(store_id, c1, c2)` - добавить строку. Для одноколоночного хранилища второй аргумент игнорируется, передавай `""`.
- `wg_liststore_clear(store_id)` - очистить хранилище.
- `wg_treeview(store_id) -> int` - создать таблицу по хранилищу.
- `wg_treeview_selected(tree_id) -> int` - индекс выбранной строки или `-1`.
- Прокрутка: `var sc = wg_scrolled(); var tv = wg_treeview(store_id); wg_set_child(sc, tv)`.
- При смене выбранной строки приходит событие `GTK_EV_LIST`: `wg_ev_arg()` - id таблицы, `wg_ev_arg2()` - индекс строки или `-1`.

## Картинки

- `wg_image_file(path) -> int` - загрузить картинку из файла. Возвращает `0`, если файл не открылся.
- `wg_image_icon(icon_name, icon_size) -> int` - загрузить именованную иконку темы. `icon_size` - размер `GTK_ICON_SIZE_*` (`GTK_ICON_SIZE_BUTTON` и другие константы есть в `gtk.wnd`), `0` - размер кнопки. Возвращает `0`, если иконка не найдена.
- `wg_image_scale(image_id, max_w, max_h)` - вписать картинку в прямоугольник `max_w` x `max_h` с сохранением пропорций. Уменьшает большие картинки, маленькие не растягивает. Исходный размер запоминается, поэтому повторный вызов масштабирует от оригинала.

## Меню

- `wg_menubar() -> int` - строка меню.
- `wg_menu(title) -> int` - создать меню с заголовком `title` (id меню, не пункта). Прикрепить его к строке меню можно через `wg_menubar_add`.
- `wg_menubar_add(menubar_id, menu_id)` - добавить меню верхнего уровня в строку меню.
- `wg_menu_submenu(menu_id, title) -> int` - добавить вложенное подменю и вернуть его id.
- `wg_menu_item(menu_id, label, user_data) -> int` - добавить пункт. При клике приходит событие `GTK_EV_MENU`: `wg_ev_arg()` - id пункта, `wg_ev_arg2()` - `user_data`, переданный при создании. Для `user_data` можно использовать любое целое, например id виджета или код команды.
- `wg_menu_separator(menu_id) -> int` - разделитель в меню.
- `wg_context_menu() -> int` - отдельное контекстное меню (наполняется через `wg_menu_item`).
- `wg_context_menu_attach(widget_id, menu_id)` - открывать контекстное меню по правому клику на виджете.
- `wg_menu_popup(menu_id, widget_id)` - показать меню у виджета (например, по клику на кнопку).

Пример:

```wind
var bar = wg_menubar()
var file = wg_menu("Файл")
wg_menu_item(file, "Открыть", 101)
wg_menu_item(file, "Выход", 102)
wg_menubar_add(bar, file)
var root = wg_box(0, 0)
wg_box_pack(root, bar, 0, 1, 0)
```
