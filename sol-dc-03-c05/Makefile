# Soluzioni dei problemi del capitolo 5 di DC-03 "Strutture dati e file in C"
#
# `make` costruisce in bin/ i programmi e le prove:
#   e06        le prime funzioni (somma, massimo, contiene, ennesimo, uguali):
#              printf '3 5 7 5\n' | ./bin/e06 7
#   e07        fondere due liste ordinate senza allocare, inversione ricorsiva:
#              printf '1 4 9\n2 3 10\n' | ./bin/e07
#   e08        senza doppioni, e rimuovi_se con callback e contesto:
#              printf '4 4 4 1 9 7 7 2\n' | ./bin/e08 7
#   e09        la rubrica in ordine alfabetico (e09_rubrica.h/.c), prove in e09_test
#   e10        i polinomi: ./bin/e10
# `make test` esegue le prove del 5.9, `make asan` ricompila tutto con
# AddressSanitizer (poi di nuovo `make test`).

CC      = gcc
CFLAGS  = -std=c17 -Wall -Wextra -Werror -g

# i problemi in un file solo (i numeri arrivano a 10: e0?.c non basterebbe)
SOLI      = bin/e06 bin/e07 bin/e08 bin/e10
PROGRAMMI = $(SOLI) bin/e09
PROVE     = bin/e09_test

all: $(PROGRAMMI) $(PROVE)

$(SOLI): bin/%: %.c | bin
	$(CC) $(CFLAGS) -o $@ $<

# 5.9: la rubrica, modulo con tipo opaco
bin/e09: e09.c e09_rubrica.c e09_rubrica.h | bin
	$(CC) $(CFLAGS) -o $@ e09.c e09_rubrica.c

bin/e09_test: e09_test.c e09_rubrica.c e09_rubrica.h | bin
	$(CC) $(CFLAGS) -o $@ e09_test.c e09_rubrica.c

bin:
	mkdir -p bin

test: $(PROVE)
	./bin/e09_test

asan: CFLAGS += -fsanitize=address
asan: clean all

clean:
	rm -rf bin

.PHONY: all test asan clean
