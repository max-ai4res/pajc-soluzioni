/* e03_stampante.h: la coda di una stampante con tre priorita'.
 *
 * La stampante tiene i lavori in attesa e li consegna uno alla volta: sempre
 * il piu' vecchio fra quelli della priorita' piu' alta presente. Un lavoro in
 * attesa si puo' annullare, dovunque sia. La stampante conta anche, per ogni
 * priorita', i lavori stampati e la loro attesa.
 *
 * L'attesa di un lavoro e' il numero di lavori stampati fra il suo invio e la
 * sua stampa (lui escluso): zero se e' uscito per primo dopo essere entrato.
 *
 * Il possesso: la stampante copia cio' che riceve e consegna copie (un Lavoro
 * e' fatto di soli valori). Chi chiama non ha niente da liberare, a parte la
 * stampante stessa.
 *
 * Nei costi n e' il numero di lavori in attesa. */
#ifndef E03_STAMPANTE_H
#define E03_STAMPANTE_H

#include <stdbool.h>
#include <stddef.h>

#define LAVORO_NOME_MAX 32       /* compreso il terminatore */

typedef enum { ALTA, NORMALE, BASSA, PRIORITA_N } Priorita;     /* ALTA esce prima */

typedef struct {
    char nome[LAVORO_NOME_MAX];
    unsigned pagine;
    Priorita priorita;
    size_t attesa;               /* vale solo per un lavoro stampato */
} Lavoro;

typedef enum { INVIO_OK, INVIO_DOPPIO, INVIO_NOME, INVIO_MEMORIA } EsitoInvio;

typedef struct Stampante Stampante;      /* tipo opaco */

typedef void (*VisitaLavoro)(const Lavoro *lavoro, void *ctx);

/* Una stampante senza lavori, o NULL se manca la memoria. E' del chiamante:
 * stampante_free. Costo: costante. */
Stampante *stampante_new(void);

/* Libera la stampante e i lavori in attesa. Accetta NULL. Costo: lineare. */
void stampante_free(Stampante *s);

/* Mette in attesa un lavoro, in fondo a quelli della sua priorita'.
 * INVIO_DOPPIO: c'e' gia' un lavoro in attesa con quel nome (il nome e' cio'
 * che annulla usa per trovarlo: deve indicarne uno solo). INVIO_NOME: il nome
 * e' vuoto o non sta in LAVORO_NOME_MAX. In tutti i casi diversi da INVIO_OK
 * la stampante resta com'era.
 * Costo: lineare (bisogna controllare che il nome non ci sia). */
EsitoInvio stampante_invia(Stampante *s, Priorita p, const char *nome, unsigned pagine);

/* Toglie il prossimo lavoro, lo conta fra gli stampati e lo copia in *fuori,
 * con la sua attesa. false se non c'e' niente in attesa: *fuori non viene
 * toccato. Costo: costante. */
bool stampante_stampa(Stampante *s, Lavoro *fuori);

/* Toglie il lavoro in attesa con quel nome e lo copia in *fuori. Non conta
 * fra gli stampati. false se non c'e'. Costo: lineare. */
bool stampante_annulla(Stampante *s, const char *nome, Lavoro *fuori);

/* Quanti lavori sono in attesa. Costo: costante. */
size_t stampante_in_attesa(const Stampante *s);

/* Chiama f su ogni lavoro in attesa, nell'ordine in cui verranno stampati.
 * Costo: lineare. */
void stampante_per_ognuno(const Stampante *s, VisitaLavoro f, void *ctx);

/* Quanti lavori di priorita' p sono stati stampati. Costo: costante. */
size_t stampante_stampati(const Stampante *s, Priorita p);

/* L'attesa media dei lavori stampati di priorita' p; 0 se non ce ne sono.
 * Costo: costante. */
double stampante_attesa_media(const Stampante *s, Priorita p);

#endif /* E03_STAMPANTE_H */
