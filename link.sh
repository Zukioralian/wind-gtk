#!/bin/sh
exec gcc -Dmain=wind_main "$@" $(pkg-config --libs gtk+-3.0)
