# Soluzioni dei problemi del capitolo 2 di DC-03 "Strutture dati e file in C"
#
# `make` costruisce in bin/ i programmi e le prove:
#   e06            il contatore di parole (e06_contatore.h/.c), prove in e06_test
#   e07            l'insieme di interi, array non ordinato (e07_insieme.h/.c), prove in e07_test
#   e08_sparso     il conto dei confronti con l'insieme del 2.7 (e07_insieme.c)
#   e08_ordinato   lo stesso programma con l'array ordinato (e08_insieme.c)
#   e08_test       LE STESSE prove del 2.7 (e07_test.c) collegate a e08_insieme.c
#   e09, e09_alta  i due programmi con il mazzo (e09_mazzo.h/.c), prove in e09_test
# `make test` esegue le prove, `make confronta` i due programmi del 2.8 uno dopo l'altro,
# `make asan` ricompila tutto con AddressSanitizer (poi di nuovo `make test`).

CC      = gcc
CFLAGS  = -std=c17 -Wall -Wextra -Werror -g

PROGRAMMI = bin/e06 bin/e07 bin/e08_sparso bin/e08_ordinato bin/e09 bin/e09_alta
PROVE     = bin/e06_test bin/e07_test bin/e08_test bin/e09_test

all: $(PROGRAMMI) $(PROVE)

# 2.6: il contatore di parole
bin/e06: e06.c e06_contatore.c e06_contatore.h | bin
	$(CC) $(CFLAGS) -o $@ e06.c e06_contatore.c

bin/e06_test: e06_test.c e06_contatore.c e06_contatore.h | bin
	$(CC) $(CFLAGS) -o $@ e06_test.c e06_contatore.c

# 2.7: l'insieme, array non ordinato
bin/e07: e07.c e07_insieme.c e07_insieme.h e08_confronti.h | bin
	$(CC) $(CFLAGS) -o $@ e07.c e07_insieme.c

bin/e07_test: e07_test.c e07_insieme.c e07_insieme.h e08_confronti.h | bin
	$(CC) $(CFLAGS) -o $@ e07_test.c e07_insieme.c

# 2.8: stesso header, stesse prove, stesso programma; cambia il sorgente collegato
bin/e08_test: e07_test.c e08_insieme.c e07_insieme.h e08_confronti.h | bin
	$(CC) $(CFLAGS) -o $@ e07_test.c e08_insieme.c

bin/e08_sparso: e08.c e07_insieme.c e07_insieme.h e08_confronti.h | bin
	$(CC) $(CFLAGS) -DFORMA='"array non ordinato"' -o $@ e08.c e07_insieme.c

bin/e08_ordinato: e08.c e08_insieme.c e07_insieme.h e08_confronti.h | bin
	$(CC) $(CFLAGS) -DFORMA='"array ordinato"' -o $@ e08.c e08_insieme.c

# 2.9: il mazzo di carte
bin/e09: e09.c e09_mazzo.c e09_mazzo.h | bin
	$(CC) $(CFLAGS) -o $@ e09.c e09_mazzo.c

bin/e09_alta: e09_alta.c e09_mazzo.c e09_mazzo.h | bin
	$(CC) $(CFLAGS) -o $@ e09_alta.c e09_mazzo.c

bin/e09_test: e09_test.c e09_mazzo.c e09_mazzo.h | bin
	$(CC) $(CFLAGS) -o $@ e09_test.c e09_mazzo.c

bin:
	mkdir -p bin

test: $(PROVE)
	./bin/e06_test
	./bin/e07_test
	./bin/e08_test
	./bin/e09_test

confronta: bin/e08_sparso bin/e08_ordinato
	./bin/e08_sparso
	./bin/e08_ordinato

asan: CFLAGS += -fsanitize=address
asan: clean all

clean:
	rm -rf bin

.PHONY: all test confronta asan clean
