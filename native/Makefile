CC ?= cc
PREFIX ?= /usr/local
CFLAGS ?= -O2
override CFLAGS += -std=c11 -Wall -Wextra -Werror -Wpedantic
override LDFLAGS += -static

.PHONY: all install clean
all: avalanche-unlock

avalanche-unlock: unlock.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

install: avalanche-unlock
	install -D -m 0755 avalanche-unlock "$(DESTDIR)$(PREFIX)/libexec/avalanche-boot/avalanche-unlock"

clean:
	rm -f avalanche-unlock
