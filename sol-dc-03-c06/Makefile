# Soluzioni dei problemi del capitolo 6 di DC-03 "Strutture dati e file in C"
#
# `make` costruisce in bin/ i programmi e le prove:
#   e06        tre tipi, una lista (interi, stringhe letterali, Persona):
#              ./bin/e06
#   e07        lista_ordina senza allocare e lista_mappa:
#              printf 'pera fico banana uva mela\n' | ./bin/e07
#   e08        la lista doppia generica con sentinella (e08_doppia.h/.c), prove in e08_test:
#              printf 'il gatto e la volpe sul tetto\n' | ./bin/e08
#   e09        la cache dei piu' recenti (e09_cache.h/.c), prove in e09_test:
#              printf 'casa mare casa sole luna casa mare\n' | ./bin/e09 3
# `make test` esegue le prove del 6.8 e del 6.9, `make asan` ricompila tutto con
# AddressSanitizer (poi di nuovo `make test`).

CC      = gcc
CFLAGS  = -std=c17 -Wall -Wextra -Werror -g

# i problemi in un file solo
SOLI      = bin/e06 bin/e07
PROGRAMMI = $(SOLI) bin/e08 bin/e09
PROVE     = bin/e08_test bin/e09_test

all: $(PROGRAMMI) $(PROVE)

$(SOLI): bin/%: %.c | bin
	$(CC) $(CFLAGS) -o $@ $<

# 6.8: la lista doppia generica, modulo con tipo opaco
bin/e08: e08.c e08_doppia.c e08_doppia.h | bin
	$(CC) $(CFLAGS) -o $@ e08.c e08_doppia.c

bin/e08_test: e08_test.c e08_doppia.c e08_doppia.h | bin
	$(CC) $(CFLAGS) -o $@ e08_test.c e08_doppia.c

# 6.9: la cache, modulo con tipo opaco
bin/e09: e09.c e09_cache.c e09_cache.h | bin
	$(CC) $(CFLAGS) -o $@ e09.c e09_cache.c

bin/e09_test: e09_test.c e09_cache.c e09_cache.h | bin
	$(CC) $(CFLAGS) -o $@ e09_test.c e09_cache.c

bin:
	mkdir -p bin

test: $(PROVE)
	./bin/e08_test
	./bin/e09_test

asan: CFLAGS += -fsanitize=address
asan: clean all

clean:
	rm -rf bin

.PHONY: all test asan clean
