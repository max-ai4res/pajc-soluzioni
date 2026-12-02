# Soluzioni dei problemi del capitolo 7 di DC-03 "Strutture dati e file in C"
#
# `make` costruisce bin/e06..e09:
#   e06   le due ricerche a confronto, con i confronti medi e massimi:
#         ./bin/e06 1000
#   e07   la rubrica ordinata, le richieste dallo standard input:
#         printf 'Max\nLo*\n' | ./bin/e07 e07_rubrica.txt
#   e08   indovina il numero (risposte <, > e = dallo standard input) e la
#         radice intera:
#         printf '> < =\n' | ./bin/e08
#         ./bin/e08 144 18446744073709551615
#         ./bin/e08 prove
#   e09   il correttore: ./bin/e09 e09_dizionario.txt e09_testo.txt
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
