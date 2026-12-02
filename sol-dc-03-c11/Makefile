# Soluzioni dei problemi del capitolo 11 (palestra) di DC-03 "Strutture dati e file in C"
#
# `make` costruisce in bin/ i programmi e le prove, e il progetto e07/:
#   e01            carta e matita: le otto situazioni, eseguite
#                  ./bin/e01
#   e02            il navigatore (stack di stringhe in e02_stack.h/.c), prove in e02_test
#                  printf 'vai unibs.it\nvai pajc.it\nindietro\nstoria\n' | ./bin/e02
#   e03            la coda di stampa (e03_stampante.h/.c), prove in e03_test
#                  printf 'invia bassa tesi 120\ninvia alta foglio 1\nstato\nstampa\n' | ./bin/e03
#   e04            l'indice analitico (e04_indice.h/.c), prove in e04_test
#                  ./bin/e04 e04_testo.txt e04_indice.txt
#   e05            la gara degli ordinamenti
#                  ./bin/e05 genera 1000 caso caso.dat
#                  ./bin/e05 gara caso.dat        (scrive gara.txt)
#                  ./bin/e05 leggi
#   e06            la segreteria, corretta, con il diario dei cinque difetti
#   e06_bug        la stessa con i cinque difetti: compila senza avvisi
#                  printf 'metti uno\nmetti due\nmetti tre\nconsegna\nfine\n' | ./bin/e06_bug
#   e07/           deposito, per intero: un progetto con il suo Makefile
#                  (make -C e07 test, make -C e07 asan, make -C e07 fdump)
# `make test` esegue le prove (e02, e03, e04, e06 e quelle di e07).
# `make asan` ricompila tutto con AddressSanitizer, e07 compreso (poi di nuovo
#   `make test`); `make asan-bug` solo bin/e06_bug, per cercare i difetti.
# `make clean` toglie bin/, pulisce e07 e cancella i file prodotti dalle prove.

CC      = gcc
CFLAGS  = -std=c17 -Wall -Wextra -Werror -g

PROGRAMMI = bin/e01 bin/e02 bin/e03 bin/e04 bin/e05 bin/e06 bin/e06_bug
PROVE     = bin/e02_test bin/e03_test bin/e04_test

all: $(PROGRAMMI) $(PROVE) e07

# 11.1, 11.5, 11.6: un sorgente solo
bin/%: %.c | bin
	$(CC) $(CFLAGS) -o $@ $<

# 11.2: il navigatore
bin/e02: e02.c e02_stack.c e02_stack.h | bin
	$(CC) $(CFLAGS) -o $@ e02.c e02_stack.c

bin/e02_test: e02_test.c e02_stack.c e02_stack.h | bin
	$(CC) $(CFLAGS) -o $@ e02_test.c e02_stack.c

# 11.3: la coda di stampa
bin/e03: e03.c e03_stampante.c e03_stampante.h | bin
	$(CC) $(CFLAGS) -o $@ e03.c e03_stampante.c

bin/e03_test: e03_test.c e03_stampante.c e03_stampante.h | bin
	$(CC) $(CFLAGS) -o $@ e03_test.c e03_stampante.c

# 11.4: l'indice analitico
bin/e04: e04.c e04_indice.c e04_indice.h | bin
	$(CC) $(CFLAGS) -o $@ e04.c e04_indice.c

bin/e04_test: e04_test.c e04_indice.c e04_indice.h | bin
	$(CC) $(CFLAGS) -o $@ e04_test.c e04_indice.c

# 11.6: la versione con i difetti, da sola e con AddressSanitizer
bug: bin/e06_bug

asan-bug: | bin
	$(CC) $(CFLAGS) -fsanitize=address -o bin/e06_bug e06_bug.c

# 11.7: il progetto ha il suo Makefile
e07:
	$(MAKE) -C e07 all

bin:
	mkdir -p bin

test: $(PROVE) bin/e06
	./bin/e02_test
	./bin/e03_test
	./bin/e04_test
	./bin/e06 prova
	$(MAKE) -C e07 test

# e07 si ricompila con il suo bersaglio asan, che esegue anche le sue prove
asan: CFLAGS += -fsanitize=address
asan: clean $(PROGRAMMI) $(PROVE)
	$(MAKE) -C e07 asan

clean:
	rm -rf bin *.dSYM *.dat *.tmp gara.txt e04_indice.txt
	$(MAKE) -C e07 clean
	rm -f e07/deposito.dat e07/*.tmp e07/*.txt

.PHONY: all bug asan-bug e07 test asan clean
