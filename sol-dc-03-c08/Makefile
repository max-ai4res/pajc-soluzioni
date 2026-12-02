# Soluzioni dei problemi del capitolo 8 di DC-03 "Strutture dati e file in C"
#
# `make` costruisce bin/e06..e09:
#   e06   selection, insertion e quicksort su int, confronti e scambi sulle
#         tre forme di dati (la dimensione e' l'argomento, 1000 se manca):
#         ./bin/e06 1000
#   e07   due chiavi: due passate con insertion, due con selection, una qsort
#         con il comparatore a due livelli, e quali risultati coincidono:
#         ./bin/e07
#   e08   insertion sort su una lista generica, le parole dallo standard input:
#         ./bin/e08 < e08_parole.txt
#   e09   quicksort con il perno e la soglia come parametri, le due tabelle
#         (centomila elementi se l'argomento manca; ci mette qualche decina
#         di secondi, perche' il primo come perno sui dati ordinati fa cinque
#         miliardi di confronti):
#         ./bin/e09
#         ./bin/e09 10000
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
