/*
 * Esercizio 11.3 - La coda di stampa
 *
 * Una stampante riceve lavori con tre priorita' (alta, normale, bassa) e
 * stampa sempre il piu' vecchio fra quelli della priorita' piu' alta
 * presente. I comandi arrivano dallo standard input, uno per riga:
 *
 *     invia priorita nome pagine   mette un lavoro in attesa
 *     stampa                       esegue il prossimo lavoro e dice quale
 *     annulla nome                 toglie un lavoro in attesa, dovunque sia
 *     stato                        i lavori in attesa, nell'ordine di stampa
 *
 * Alla fine dell'ingresso il programma riporta, per ogni priorita', quanti
 * lavori sono stati stampati e la loro attesa media, misurata in lavori
 * stampati nel frattempo.
 *
 *     printf 'invia bassa tesi 120\ninvia alta foglio 1\nstato\nstampa\n' | ./bin/e03
 *
 * La struttura, e perche'. Il contratto (e03_stampante.h) e' stato scritto
 * prima della forma, e contiene quattro operazioni: entrare in fondo, uscire
 * dalla testa, elencare, e TOGLIERE DAL MEZZO. Le prime tre sono quelle di
 * una coda, e tre anelli le farebbero in poche righe; la quarta una coda non
 * ce l'ha. La forma scelta e' una lista concatenata per priorita', con testa
 * e coda:
 *
 *     invia     costante per l'inserimento, in coda alla sua fila (piu' una
 *               passata lineare per rifiutare un nome gia' in attesa)
 *     stampa    costante: la testa della prima fila non vuota, e le file
 *               sono tre
 *     annulla   lineare per TROVARE il lavoro, costante per toglierlo: si
 *               scavalca un nodo, non si sposta nessun elemento
 *
 * Con gli anelli annulla avrebbe dovuto spostare di un posto tutti gli
 * elementi dopo quello tolto (lineare anche quello, ma di copie), con i
 * moduli sugli indici a cavallo del bordo. E gli anelli hanno una capacita':
 * una coda di stampa non ha un massimo naturale. Tre file invece di una sola
 * lista ordinata per priorita' perche' cosi' l'inserimento non cerca il
 * posto: ogni fila e' gia' in ordine d'arrivo.
 *
 * Scelte:
 *   - il nome identifica il lavoro in attesa: un secondo invio con lo stesso
 *     nome viene rifiutato, altrimenti "annulla nome" non saprebbe quale
 *     togliere. Stampato o annullato il lavoro, il nome torna libero;
 *   - un lavoro annullato non conta fra gli stampati e non entra nelle medie;
 *   - l'attesa di un lavoro e' il numero di lavori stampati fra il suo invio
 *     e la sua stampa: la stampante tiene un contatore dei lavori stampati,
 *     ogni lavoro ricorda quanto valeva all'invio, e all'uscita si fa la
 *     differenza;
 *   - il nome e' una parola sola, di al piu' 31 caratteri; le pagine sono
 *     almeno 1. I comandi si leggono con fgets e si smontano con sscanf in
 *     buffer larghi quanto la riga, poi si controllano le lunghezze.
 *
 * Errore tipico evitato: annulla su un anello, risolto lasciando il lavoro
 * dov'e' con un segno "annullato". Funziona finche' nessuno conta: poi
 * "stato" e il numero dei lavori in attesa comprendono i fantasmi, l'anello
 * risulta pieno di lavori che non esistono, e stampa deve saltarli. Qui il
 * lavoro annullato viene tolto davvero (il suo nodo e' liberato) e il
 * conteggio dei lavori in attesa e' un campo aggiornato da ogni operazione:
 * le prove di e03_test.c lo controllano dopo ogni annulla, in testa, in
 * mezzo e in coda.
 *
 * Codice d'uscita: 0; 1 se manca la memoria.
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "e03_stampante.h"

#define RIGA_MAX 256

static const char *const NOMI_PRIORITA[PRIORITA_N] = { "alta", "normale", "bassa" };

/* una riga intera senza l'a capo; se e' piu' lunga del buffer butta il resto.
 * 1: letta; 0: fine dell'ingresso; -1: troppo lunga */
static int leggi_riga(FILE *f, char *riga, size_t dim) {
    if (fgets(riga, (int)dim, f) == NULL) return 0;
    size_t lung = strlen(riga);
    if (lung > 0 && riga[lung - 1] == '\n') {
        riga[lung - 1] = '\0';
        return 1;
    }
    if (feof(f)) return 1;                       /* l'ultima riga, senza a capo */
    int c;
    while ((c = fgetc(f)) != EOF && c != '\n') { }   /* il resto della riga */
    return -1;
}

static bool leggi_priorita(const char *parola, Priorita *p) {
    for (int i = 0; i < PRIORITA_N; i++)
        if (strcmp(parola, NOMI_PRIORITA[i]) == 0) {
            *p = (Priorita)i;
            return true;
        }
    return false;
}

/* la visita di "stato": ctx e' il contatore delle righe */
static void stampa_in_attesa(const Lavoro *lavoro, void *ctx) {
    size_t *posto = ctx;
    printf("  %zu. %-8s %s (%u pag.)\n", ++*posto, NOMI_PRIORITA[lavoro->priorita],
           lavoro->nome, lavoro->pagine);
}

/* false solo se manca la memoria */
static bool cmd_invia(Stampante *s, const char *riga) {
    char priorita[RIGA_MAX], nome[RIGA_MAX], avanzo;
    int pagine;
    Priorita p;
    if (sscanf(riga, " invia %255s %255s %d %c", priorita, nome, &pagine, &avanzo) != 3) {
        fprintf(stderr, "uso: invia priorita nome pagine\n");
        return true;
    }
    if (!leggi_priorita(priorita, &p)) {
        fprintf(stderr, "%s: la priorita' e' alta, normale o bassa\n", priorita);
        return true;
    }
    if (pagine < 1) {
        fprintf(stderr, "%s: le pagine sono almeno 1\n", nome);
        return true;
    }
    switch (stampante_invia(s, p, nome, (unsigned)pagine)) {
    case INVIO_OK:
        printf("in attesa: %s (%s, %d pag.)\n", nome, priorita, pagine);
        break;
    case INVIO_DOPPIO:
        printf("%s: c'e' gia' un lavoro in attesa con questo nome\n", nome);
        break;
    case INVIO_NOME:
        fprintf(stderr, "%s: il nome ha al piu' %d caratteri\n", nome, LAVORO_NOME_MAX - 1);
        break;
    case INVIO_MEMORIA:
        return false;
    }
    return true;
}

/* Esegue un comando. false solo se manca la memoria. */
static bool esegui(Stampante *s, const char *riga) {
    char comando[RIGA_MAX], nome[RIGA_MAX], avanzo;
    Lavoro l;
    int parole = sscanf(riga, "%255s %255s %c", comando, nome, &avanzo);
    if (parole < 1) return true;                 /* riga vuota */

    if (strcmp(comando, "invia") == 0) {
        return cmd_invia(s, riga);
    } else if (strcmp(comando, "stampa") == 0 && parole == 1) {
        if (!stampante_stampa(s, &l)) printf("niente da stampare\n");
        else printf("stampato: %s (%s, %u pag.), attesa %zu\n", l.nome,
                    NOMI_PRIORITA[l.priorita], l.pagine, l.attesa);
    } else if (strcmp(comando, "annulla") == 0 && parole == 2) {
        if (!stampante_annulla(s, nome, &l)) printf("%s: non e' in attesa\n", nome);
        else printf("annullato: %s (%s, %u pag.)\n", l.nome, NOMI_PRIORITA[l.priorita],
                    l.pagine);
    } else if (strcmp(comando, "stato") == 0 && parole == 1) {
        size_t posto = 0;
        printf("in attesa: %zu\n", stampante_in_attesa(s));
        stampante_per_ognuno(s, stampa_in_attesa, &posto);
    } else {
        fprintf(stderr, "non capisco: %s\n"
                "  (invia priorita nome pagine, stampa, annulla nome, stato)\n", riga);
    }
    return true;
}

int main(void) {
    Stampante *s = stampante_new();
    bool memoria = s != NULL;

    char riga[RIGA_MAX];
    int letta;
    while (memoria && (letta = leggi_riga(stdin, riga, sizeof riga)) != 0) {
        if (letta < 0) fprintf(stderr, "comando troppo lungo: ignorato\n");
        else memoria = esegui(s, riga);
    }
    if (!memoria) {
        fprintf(stderr, "memoria esaurita\n");
        stampante_free(s);
        return 1;
    }

    printf("--- riepilogo ---\n");
    for (int p = 0; p < PRIORITA_N; p++) {
        size_t stampati = stampante_stampati(s, (Priorita)p);
        if (stampati == 0) printf("%-8s nessun lavoro stampato\n", NOMI_PRIORITA[p]);
        else printf("%-8s %zu stampati, attesa media %.2f lavori\n", NOMI_PRIORITA[p],
                    stampati, stampante_attesa_media(s, (Priorita)p));
    }
    if (stampante_in_attesa(s) > 0)
        printf("rimasti in attesa: %zu\n", stampante_in_attesa(s));
    stampante_free(s);               /* libera anche i lavori mai stampati */
    return 0;
}
