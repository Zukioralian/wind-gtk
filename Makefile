CFLAGS ?= -O2 -Wall -Wextra

.PHONY: all clean
all: .build/libwind_gtk.a

.build/libwind_gtk.a: .build/wind_gtk.o
	$(AR) rcs $@ $^

.build/wind_gtk.o: native/wind_gtk.c native/wind_gtk.h
	@mkdir -p .build
	$(CC) $(CFLAGS) $$(pkg-config --cflags gtk+-3.0) -c $< -o $@

clean:
	rm -rf .build
