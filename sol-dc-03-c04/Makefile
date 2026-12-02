# Soluzioni dei problemi del capitolo 4 di DC-03 "Strutture dati e file in C"
#
# `make` costruisce bin/e06..e09:
#   e06   la coda di interi su anello a capacita' fissa: il main sono le prove
#   e07   le ultime N righe dello standard input: ./bin/e07 3 < file
#   e08   la deque su anello che cresce e le righe palindrome
#   e09   lo sportello: ./bin/e09 [p] [seme]   (0.5 e 2026 se mancano)
# `make asan` ricompila tutto con AddressSanitizer.

CC      = gcc
CFLAGS  = -std=c17 -Wall -Wextra -Werror -g
SRC     = $(wildcard e0?.c)
BIN     = $(patsubst %.c,bin/%,$(SRC))

all: $(BIN)

bin/%: %.c | bin
	$(CC) $(CFLAGS) -o $@ $<

bin:
	mkdir -p bin

asan: CFLAGS += -fsanitize=address
asan: clean all

clean:
	rm -rf bin

.PHONY: all asan clean
