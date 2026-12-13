CC ?= cc
PREFIX ?= /usr/local
CFLAGS ?= -O2
override CFLAGS += -std=c11 -Wall -Wextra -Werror -Wpedantic
override LDFLAGS += -static

.PHONY: all install clean
all: avalanche-unlock ridge-history ridge-identify

avalanche-unlock: unlock.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

install: all
	install -D -m 0755 ridge-identify "$(DESTDIR)$(PREFIX)/libexec/ridge-identify"
	install -D -m 0755 ridge-history "$(DESTDIR)$(PREFIX)/libexec/ridge-history"
	install -D -m 0755 avalanche-unlock "$(DESTDIR)$(PREFIX)/libexec/avalanche-boot/avalanche-unlock"

clean:
	rm -f avalanche-unlock ridge-history ridge-identify

ridge-history: history.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)

ridge-identify: identify.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $< $(LDLIBS)
