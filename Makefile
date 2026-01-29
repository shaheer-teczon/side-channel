CSRC = $(wildcard *.c)
CBIN = $(CSRC:.c=)

.PHONY: all

all: $(CBIN)

attacker: attacker.c libmd.so
	$(CC) -Os -g $(CFLAGS) $< libmd.so -o $@ -Wl,-rpath,.

attacker-nosim: attacker.c
	$(CC) -Os -g $(CFLAGS) $< -o $@

victim: victim.c
	$(CC) -Os -g $(CFLAGS) $< -o $@

libmd.so:
	curl -O "https://scad.attacking.systems/libmd.so"

clean:
	rm -f $(CBIN) attacker-nosim

distclean: clean
	rm -f libmd.so
