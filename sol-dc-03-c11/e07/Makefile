# deposito: il progetto. Sorgenti in src/, header in include/, prove in tests/;
# oggetti in obj/ ed eseguibili in bin/, che si possono cancellare e rifare.
# `make fdump` compila strumenti/fdump.c in bin/fdump, per guardare dentro
# deposito.dat:   ./bin/fdump deposito.dat

CC       = gcc
CPPFLAGS = -Iinclude -MMD -MP
CFLAGS   = -std=c17 -Wall -Wextra -Werror -g
LDLIBS   =

SORGENTI = $(wildcard src/*.c)
OGGETTI  = $(patsubst src/%.c,obj/%.o,$(SORGENTI))
MODULI   = $(filter-out obj/main.o,$(OGGETTI))
PROVE    = $(patsubst tests/%.c,bin/%,$(wildcard tests/*.c))

all: bin/deposito

bin/deposito: $(OGGETTI) | bin
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

# un oggetto per ogni sorgente, del programma o di una prova
obj/%.o: src/%.c | obj
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

obj/%.o: tests/%.c | obj
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

# una prova e' il suo oggetto piu' tutti i moduli, senza il main del programma
bin/test_%: obj/test_%.o $(MODULI) | bin
	$(CC) $(CFLAGS) $^ -o $@ $(LDLIBS)

test: $(PROVE)
	@for p in $(PROVE); do ./$$p || exit 1; done

# fdump: un sorgente solo, fuori dal programma e dalle sue prove
fdump: bin/fdump

bin/fdump: strumenti/fdump.c | bin
	$(CC) $(CFLAGS) $< -o $@

obj bin:
	mkdir -p $@

# le varianti: si riparte da zero, perche' gli oggetti cambiano
debug:   CFLAGS += -DDEBUG
release: CFLAGS += -O2 -DNDEBUG
asan:    CFLAGS += -fsanitize=address
debug release: clean all
asan: clean all test


clean:
	rm -rf obj bin

# le dipendenze dagli header, scritte dal compilatore accanto a ogni oggetto
-include $(wildcard obj/*.d)

.PHONY: all test fdump debug release asan clean
.SECONDARY:
