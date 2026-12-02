# Soluzioni dei problemi del capitolo 3 di DC-03 "Strutture dati e file in C"
#
# `make` costruisce bin/e06..e09:
#   e06   le parole al contrario (stack di stringhe che possiede le copie)
#   e07   parentesi di tre tipi in un sorgente C: ./bin/e07 e07_buono.txt
#         (e07_buono.txt ed e07_rotto.txt sono i due file di prova)
#   e08   la calcolatrice polacca su double, con la tabella degli operatori
#   e09   da infissa a postfissa, con il risultato
# `make asan` ricompila tutto con AddressSanitizer.

CC      = gcc
CFLAGS  = -std=c17 -Wall -Wextra -Werror -g
LDLIBS  = -lm
SRC     = $(wildcard e0?.c)
BIN     = $(patsubst %.c,bin/%,$(SRC))

all: $(BIN)

bin/%: %.c | bin
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

bin:
	mkdir -p bin

asan: CFLAGS += -fsanitize=address
asan: clean all

clean:
	rm -rf bin

.PHONY: all asan clean
