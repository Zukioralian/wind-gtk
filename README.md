# wind-gtk

Обертка над GTK3 для языка Wind через C-FFI (`.windbind`).

## Зависимости

- `wind`, `gcc`, `make`
- `gtk+-3.0`

## Сборка

```sh
make
```

## Что внутри

- `native/wind_gtk.h`, `native/wind_gtk.c` - окна, контейнеры (`box`, `overlay`, `scrolled`, `notebook`), виджеты (`label`, `button`, `entry`, `check`, `switch`, `slider`, `progress`, `spin`, `combo`, `textview`, `listbox`, `treeview`), картинки, меню и контекстные меню, буфер обмена, CSS, диалоги файлов и сообщений.
- `bindings/wind_gtk.windbind` - привязки для `c.import <wind_gtk>`.
- `gtk.wnd` - константы событий, выравнивания и размеров иконок.

Подробное описание функций: [DOCS.md](DOCS.md).

> [!NOTE]
> Экспериментальный проект, может работать не стабильно.
> created by gemini
