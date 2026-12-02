/* e09_test.c: le prove della Cache, scritte guardando solo e09_cache.h.
 * L'ordine (dalla piu' recente) si controlla con una callback che raccoglie
 * le parole incontrate. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "e09_cache.h"

/* il contesto della visita: le parole in fila, separate da uno spazio */
typedef struct {
    char testo[256];
    size_t voci;
} Raccolta;

static void raccogli(const char *parola, const char *significato, void *ctx) {
    Raccolta *r = ctx;
    assert(significato != NULL);
    if (r->voci > 0) strcat(r->testo, " ");
    strcat(r->testo, parola);
    r->voci++;
}

/* true se la cache contiene esattamente quelle parole, dalla piu' recente */
static bool ordine_e(const Cache *c, const char *atteso) {
    Raccolta r = { .testo = "", .voci = 0 };
    cache_per_ognuno(c, raccogli, &r);
    return strcmp(r.testo, atteso) == 0 && r.voci == cache_quanti(c);
}

/* true se la parola c'e' con quel significato (e diventa la piu' recente) */
static bool vale(Cache *c, const char *parola, const char *atteso) {
    const char *s = cache_cerca(c, parola);
    return s != NULL && strcmp(s, atteso) == 0;
}

int main(void) {
    assert(cache_new(0) == NULL);                    /* una cache senza posti non esiste */

    /* ---- vuota ---- */
    Cache *c = cache_new(3);
    assert(c != NULL);
    assert(cache_quanti(c) == 0 && cache_capacita(c) == 3);
    assert(cache_cerca(c, "casa") == NULL);
    assert(ordine_e(c, ""));

    /* ---- si riempie: l'ultima messa e' la piu' recente ---- */
    assert(cache_metti(c, "casa", "asac"));
    assert(ordine_e(c, "casa"));
    assert(vale(c, "casa", "asac"));                 /* con una voce sola: staccata e rimessa */
    assert(ordine_e(c, "casa"));
    assert(cache_metti(c, "mare", "eram"));
    assert(cache_metti(c, "sole", "elos"));
    assert(cache_quanti(c) == 3);
    assert(ordine_e(c, "sole mare casa"));

    /* ---- cercare e trovare rende recente: l'ultima, una in mezzo, la prima ---- */
    assert(vale(c, "casa", "asac"));
    assert(ordine_e(c, "casa sole mare"));
    assert(vale(c, "sole", "elos"));
    assert(ordine_e(c, "sole casa mare"));
    assert(vale(c, "sole", "elos"));                 /* gia' in testa: non cambia niente */
    assert(ordine_e(c, "sole casa mare"));
    assert(cache_cerca(c, "luna") == NULL);          /* non trovare non cambia niente */
    assert(ordine_e(c, "sole casa mare"));

    /* ---- piena: esce la meno recente, che non e' la prima inserita ---- */
    assert(cache_metti(c, "luna", "anul"));
    assert(cache_quanti(c) == 3);
    assert(ordine_e(c, "luna sole casa"));
    assert(cache_cerca(c, "mare") == NULL);          /* buttata */
    assert(vale(c, "casa", "asac"));                 /* salvata dall'essere stata cercata */
    assert(cache_metti(c, "vento", "otnev"));
    assert(ordine_e(c, "vento casa luna"));
    assert(cache_cerca(c, "sole") == NULL);

    /* ---- una parola buttata puo' rientrare ---- */
    assert(cache_metti(c, "mare", "eram"));
    assert(ordine_e(c, "mare vento casa"));
    assert(vale(c, "mare", "eram"));

    /* ---- parola gia' presente: cambia il significato, non il numero ---- */
    assert(cache_metti(c, "casa", "home"));          /* era l'ultima: torna in testa */
    assert(cache_quanti(c) == 3);
    assert(ordine_e(c, "casa mare vento"));          /* e nessuno e' stato buttato */
    assert(vale(c, "casa", "home"));
    assert(cache_metti(c, "casa", "un significato piu' lungo di prima"));
    assert(vale(c, "casa", "un significato piu' lungo di prima"));
    assert(ordine_e(c, "casa mare vento"));

    /* ---- la cache tiene copie: il buffer di chi chiama si puo' riusare ---- */
    char parola[16] = "neve", significato[16] = "even";
    assert(cache_metti(c, parola, significato));
    strcpy(parola, "xxxx");
    strcpy(significato, "yyyy");
    assert(vale(c, "neve", "even"));
    assert(cache_cerca(c, "xxxx") == NULL);

    /* ---- il prestito vale fra una cache_cerca e l'altra ---- */
    const char *prestito = cache_cerca(c, "mare");
    assert(prestito != NULL);
    assert(cache_cerca(c, "casa") != NULL);          /* altre ricerche non lo toccano */
    assert(cache_cerca(c, "luna") == NULL);
    assert(strcmp(prestito, "eram") == 0);
    cache_free(c);                                   /* con tre voci dentro */

    /* ---- capacita' 1: ogni parola nuova butta l'unica che c'e' ---- */
    c = cache_new(1);
    assert(c != NULL && cache_capacita(c) == 1);
    assert(cache_metti(c, "casa", "asac"));
    assert(vale(c, "casa", "asac"));
    assert(vale(c, "casa", "asac"));
    assert(cache_metti(c, "mare", "eram"));
    assert(cache_quanti(c) == 1 && ordine_e(c, "mare"));
    assert(cache_cerca(c, "casa") == NULL);
    assert(cache_metti(c, "mare", "sea"));           /* la stessa: sostituita, non buttata */
    assert(cache_quanti(c) == 1 && vale(c, "mare", "sea"));
    assert(cache_metti(c, "casa", "asac"));
    assert(ordine_e(c, "casa"));
    cache_free(c);

    /* ---- mai piena, e vuota ---- */
    c = cache_new(100);
    assert(c != NULL);
    assert(cache_metti(c, "a", "1") && cache_metti(c, "b", "2"));
    assert(ordine_e(c, "b a") && cache_quanti(c) == 2);
    cache_free(c);
    cache_free(cache_new(5));                        /* mai usata */
    cache_free(NULL);                                /* promesso: non fa niente */

    printf("test della cache: tutto bene\n");
    return 0;
}
