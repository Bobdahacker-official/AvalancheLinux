CC ?= cc
PREFIX ?= /usr/local
CFLAGS ?= -O2
override CFLAGS += -std=c11 -Wall -Wextra -Werror -Wpedantic
override LDFLAGS += -static

.PHONY: all install clean
all: avalanche-unlock ridge-history

avalanche-unlock: unlock.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

install: all
	install -D -m 0755 ridge-history "$(DESTDIR)$(PREFIX)/libexec/ridge-history"
	install -D -m 0755 avalanche-unlock "$(DESTDIR)$(PREFIX)/libexec/avalanche-boot/avalanche-unlock"

clean:
	rm -f avalanche-unlock ridge-history

ridge-history: history.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)
