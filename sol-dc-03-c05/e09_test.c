/* e09_test.c: le prove della Rubrica, scritte guardando solo e09_rubrica.h.
 * L'ordine si controlla con una callback che raccoglie i nomi incontrati. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "e09_rubrica.h"

/* il contesto della visita: i nomi in fila, separati da uno spazio */
typedef struct {
    char testo[256];
    size_t voci;
} Raccolta;

static void raccogli(const char *nome, const char *numero, void *ctx) {
    Raccolta *r = ctx;
    assert(numero != NULL);
    if (r->voci > 0) strcat(r->testo, " ");
    strcat(r->testo, nome);
    r->voci++;
}

/* true se la visita incontra esattamente quei nomi, in quell'ordine */
static bool elenco_e(const Rubrica *r, const char *atteso) {
    Raccolta c = { .testo = "", .voci = 0 };
    rubrica_per_ognuno(r, raccogli, &c);
    return strcmp(c.testo, atteso) == 0 && c.voci == rubrica_quanti(r);
}

int main(void) {
    Rubrica *r = rubrica_new();
    assert(r != NULL);
    assert(rubrica_quanti(r) == 0);
    assert(rubrica_cerca(r, "Greta") == NULL);       /* vuota: non c'e' nessuno */
    assert(!rubrica_togli(r, "Greta"));
    assert(elenco_e(r, ""));

    /* un solo nodo: aggiunto e tolto */
    assert(rubrica_aggiungi(r, "Max", "030 111"));
    assert(elenco_e(r, "Max"));
    assert(rubrica_togli(r, "Max"));
    assert(rubrica_quanti(r) == 0 && elenco_e(r, ""));

    /* inseriti in disordine: in fondo, in testa, in mezzo */
    assert(rubrica_aggiungi(r, "Loretta", "030 222"));
    assert(rubrica_aggiungi(r, "Nami", "030 333"));
    assert(rubrica_aggiungi(r, "Greta", "030 444"));
    assert(rubrica_aggiungi(r, "Max", "030 111"));
    assert(rubrica_quanti(r) == 4);
    assert(elenco_e(r, "Greta Loretta Max Nami"));
    assert(strcmp(rubrica_cerca(r, "Greta"), "030 444") == 0);   /* il primo */
    assert(strcmp(rubrica_cerca(r, "Max"), "030 111") == 0);     /* uno in mezzo */
    assert(strcmp(rubrica_cerca(r, "Nami"), "030 333") == 0);    /* l'ultimo */
    assert(rubrica_cerca(r, "Casa") == NULL);        /* prima di tutti */
    assert(rubrica_cerca(r, "Lavoro") == NULL);        /* in mezzo */
    assert(rubrica_cerca(r, "Ufficio") == NULL);         /* dopo tutti */

    /* la rubrica tiene copie: il buffer di chi chiama si puo' riusare */
    char nome[16] = "Greta", numero[16] = "030 444";
    assert(rubrica_aggiungi(r, nome, numero));
    strcpy(nome, "xxxxx");
    strcpy(numero, "yyyyyyy");
    assert(strcmp(rubrica_cerca(r, "Greta"), "030 444") == 0);

    /* nome gia' presente: cambia il numero, non il numero delle voci */
    assert(rubrica_aggiungi(r, "Max", "335 999 0000"));
    assert(rubrica_quanti(r) == 4);
    assert(strcmp(rubrica_cerca(r, "Max"), "335 999 0000") == 0);
    assert(rubrica_aggiungi(r, "Greta", "1"));       /* il primo, con un numero piu' corto */
    assert(rubrica_aggiungi(r, "Nami", "2"));        /* l'ultimo */
    assert(strcmp(rubrica_cerca(r, "Greta"), "1") == 0);
    assert(strcmp(rubrica_cerca(r, "Nami"), "2") == 0);
    assert(elenco_e(r, "Greta Loretta Max Nami"));

    /* l'ordine non guarda maiuscole e minuscole, ma i nomi restano distinti */
    assert(rubrica_aggiungi(r, "max", "3"));
    assert(rubrica_aggiungi(r, "greta", "4"));
    assert(rubrica_quanti(r) == 6);
    assert(elenco_e(r, "Greta greta Loretta Max max Nami"));
    assert(strcmp(rubrica_cerca(r, "max"), "3") == 0);
    assert(strcmp(rubrica_cerca(r, "Max"), "335 999 0000") == 0);
    assert(rubrica_cerca(r, "MAX") == NULL);
    assert(rubrica_togli(r, "max") && rubrica_togli(r, "greta"));

    /* un nome che e' l'inizio di un altro */
    assert(rubrica_aggiungi(r, "Lor", "5"));
    assert(elenco_e(r, "Greta Lor Loretta Max Nami"));
    assert(rubrica_cerca(r, "Lore") == NULL);
    assert(rubrica_togli(r, "Lor"));

    /* togliere: il primo, l'ultimo, uno in mezzo, uno che non c'e' */
    assert(rubrica_togli(r, "Greta"));
    assert(elenco_e(r, "Loretta Max Nami"));
    assert(rubrica_togli(r, "Nami"));
    assert(elenco_e(r, "Loretta Max"));
    assert(!rubrica_togli(r, "Nami"));               /* due volte no */
    assert(!rubrica_togli(r, "Lavoro"));
    assert(rubrica_quanti(r) == 2);
    assert(rubrica_aggiungi(r, "Nami", "030 333"));  /* tolto, si puo' rimettere */
    assert(rubrica_togli(r, "Max"));
    assert(elenco_e(r, "Loretta Nami"));
    assert(rubrica_cerca(r, "Max") == NULL);

    rubrica_free(r);                                 /* con due voci dentro */
    rubrica_free(NULL);                              /* promesso: non fa niente */
    printf("test della rubrica: tutto bene\n");
    return 0;
}
