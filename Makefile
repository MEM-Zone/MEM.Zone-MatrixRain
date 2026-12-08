PREFIX  ?= $(HOME)/.local
BINDIR  ?= $(PREFIX)/bin
DATADIR ?= $(PREFIX)/share/matrix-rain

CFLAGS  ?= -O2
# gnu11 rather than c11: strict ISO mode hides sigaction/SIGWINCH on glibc.
STDFLAGS = -std=gnu11 -Wall -Wextra -Wpedantic

all: matrix-rain

matrix-rain: src/matrix-rain.c
	$(CC) $(STDFLAGS) $(CFLAGS) $(CPPFLAGS) $(LDFLAGS) -o $@ src/matrix-rain.c

install: matrix-rain
	install -d $(DESTDIR)$(BINDIR) $(DESTDIR)$(DATADIR)
	install -m 755 matrix-rain $(DESTDIR)$(BINDIR)/matrix-rain
	install -m 644 shell/matrix-rain.zsh $(DESTDIR)$(DATADIR)/matrix-rain.zsh

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/matrix-rain
	rm -rf $(DESTDIR)$(DATADIR)

clean:
	rm -f matrix-rain

.PHONY: all install uninstall clean
