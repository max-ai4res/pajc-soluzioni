# Soluzioni dei problemi del capitolo 9 di DC-03 "Strutture dati e file in C"
#
# `make` costruisce bin/e06..e09:
#   e06   righe, parole e caratteri, come wc:
#         ./bin/e06 e06_testo.txt e06_senza_a_capo.txt
#         ./bin/e06 < e06_testo.txt
#   e07   le righe che contengono una parola, come grep -n (-i: senza
#         distinguere maiuscole e minuscole):
#         ./bin/e07 lista e07_testo.txt e07_altro.txt
#         ./bin/e07 -i greta e07_testo.txt
#   e08   la rubrica su file, i comandi dallo standard input. L'elenco non
#         modifica il file; per provare le modifiche si lavora su una copia:
#         printf 'elenco\n' | ./bin/e08 e08_rubrica.txt
#         cp e08_rubrica.txt e08_prova.txt
#         printf '+ Nami 0307654321 a domani\n- Max\nelenco\n' | ./bin/e08 e08_prova.txt
#   e09   le statistiche dei punteggi, sullo schermo e in un secondo file:
#         ./bin/e09 e09_punteggi.txt e09_classifica.txt
# `make asan` ricompila tutto con AddressSanitizer.
# `make clean` toglie bin/, i file provvisori e i file prodotti dalle prove.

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
	rm -rf bin *.tmp e08_prova.txt e09_classifica.txt

.PHONY: all asan clean
