# Soluzioni dei problemi del capitolo 10 di DC-03 "Strutture dati e file in C"
#
# `make` costruisce bin/e06..e09:
#   e06   misure double su file, con il numero davanti:
#         ./bin/e06                       (genera, salva, ricarica, confronta)
#         ./bin/e06 salva misure.dat 50
#         ./bin/e06 carica misure.dat
#   e07   fdump con le opzioni -s inizio e -n quanti (decimale o 0x):
#         ./bin/e07 -s 0x10 -n 20 bin/e07
#   e08   l'archivio di prodotti a record fissi:
#         ./bin/e08 prodotti.dat aggiungi 101 "Penna blu" 40 150
#         ./bin/e08 prodotti.dat leggi 0
#         ./bin/e08 prodotti.dat modifica 0 38
#         ./bin/e08 prodotti.dat elenco
#   e09   BMP a 24 bit: generare, guardare, ribaltare dall'alto in basso:
#         ./bin/e09 genera prova.bmp
#         ./bin/e09 info prova.bmp
#         ./bin/e09 ribalta prova.bmp ribaltata.bmp
# `make asan` ricompila tutto con AddressSanitizer.
# `make clean` toglie anche i file prodotti dalle prove (*.dat, *.bmp, *.tmp).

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
	rm -f *.dat *.bmp *.tmp

.PHONY: all asan clean
