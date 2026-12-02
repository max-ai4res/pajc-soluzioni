/*
 * Esercizio 11.7 - deposito, per intero
 *
 * Il programma d'apertura della dispensa, finito: tiene i messaggi per chi e'
 * assente e li consegna quando l'assente torna. Una sola console fa la parte
 * di tutti; un comando per riga:
 *
 *     /entra nome        collega nome (da qui in poi e' lui a scrivere) e gli
 *                        consegna i messaggi che lo aspettavano
 *     /esce nome         lo scollega
 *     /a nome testo...   manda un messaggio: subito se nome e' collegato,
 *                        in attesa se non lo e'
 *     /annulla           ritira l'ultimo messaggio messo in attesa da chi scrive
 *     /storia [autore]   i messaggi consegnati, tutti o di un autore
 *     /da istante        i messaggi consegnati da quell'istante in poi
 *     /taglia istante    butta quelli piu' vecchi dell'istante
 *     /classifica        chi ha scritto di piu'
 *     /esporta file      scrive lo stato in un file di testo
 *     /fine              salva in deposito.dat e chiude (anche a fine ingresso)
 *
 *     make            bin/deposito          make test    le prove di ogni modulo
 *     make asan       tutto con AddressSanitizer, e le prove
 *     make fdump      bin/fdump, per guardare dentro deposito.dat
 *
 * I MODULI. Ciascuno ha il contratto nel suo header (che cosa fa, di chi e'
 * la memoria, quanto costa) e le sue prove in tests/.
 *
 *   messaggio   il tipo che gli altri si passano: istante, da, a, e il testo
 *               sullo heap. messaggio_free ha la firma di una Libera.
 *   lista       la lista generica: nodi con un void *, testa e coda, una
 *               funzione che dice come si libera un dato (la lista POSSIEDE i
 *               dati) e un iteratore. Serve due volte: gli utenti, e i
 *               messaggi in attesa di ciascun utente.
 *   stack       le mosse annullabili di un utente (a chi, con quale istante),
 *               su un array che cresce: /annulla ritira l'ultima.
 *   storia      tipo opaco: i messaggi consegnati in un array di puntatori
 *               tenuto ordinato per istante; trova il posto e risponde a /da
 *               per dimezzamenti.
 *   cerca       la ricerca binaria generica con l'intervallo semiaperto
 *               [lo, hi) (primo_non_minore), usata dalla storia; confronto.h
 *               ha il tipo del comparatore con il contesto.
 *   archivio    lo stato in TESTO: una riga per voce, campi separati da ';',
 *               fprintf per scrivere, fgets e sscanf per leggere. E' il
 *               formato di /esporta, da leggere e da incollare altrove.
 *   binario     lo stato in BYTE: firma, versione, quantita', poi utenti e
 *               messaggi scritti un campo alla volta, gli interi dal byte piu'
 *               significativo. E' il formato di deposito.dat.
 *   main        (questo file) gli utenti, i comandi, il salvataggio e il
 *               caricamento. E' l'unico che sa che cosa c'e' nelle liste.
 *
 * LE SCELTE.
 *   - Un proprietario per ogni cosa. Un messaggio e' di chi lo ha creato
 *     finche' non lo consegna a una lista d'attesa o alla storia; staccato da
 *     una lista (lista_togli_primo, lista_stacca) torna di chi lo ha staccato.
 *     Liberare la lista degli utenti libera a cascata le liste d'attesa, gli
 *     stack e i messaggi.
 *   - La classifica e' una VISTA: un array di puntatori in prestito, ordinato
 *     con qsort; alla fine si libera l'array e gli utenti restano dove sono.
 *   - L'attesa e' una lista e non un anello perche' /annulla toglie dal
 *     mezzo; la storia e' un array perche' la si cerca per dimezzamenti.
 *   - Si salva passando da un file provvisorio: tutto in "deposito.dat.tmp",
 *     fclose controllata, e solo allora rename. Sul disco c'e' sempre un
 *     archivio intero, il vecchio o il nuovo.
 *   - Chi legge non si fida: un file senza la firma, di un'altra versione,
 *     piu' corto di quanto dichiara o con un campo non credibile viene
 *     rifiutato, il programma lo dice e alla chiusura NON lo sovrascrive.
 *   - Nel file non finisce nessun puntatore e nessuna struct intera: per
 *     ogni messaggio la parte fissa, la lunghezza del testo, i suoi byte.
 *   - Un comando rifiutato non lascia tracce: un nome che non sta in sedici
 *     caratteri viene respinto prima di essere spezzato, e /a senza un
 *     /entra non crea il destinatario.
 *
 * Errore tipico evitato: scrivere tutto e provare alla fine. Otto moduli
 * scritti in una volta non funzionano al primo colpo, e non si sa dove
 * cercare. L'ordine seguito e' quello della dispensa: messaggio, lista,
 * stack, storia (con cerca), ciascuno con le sue prove prima di passare al
 * successivo; poi questo main, un comando alla volta; per ultimi i due
 * archivi. A ogni passo il programma compilava e girava, e `make test` e
 * `make asan` non segnalavano nulla. Le prove scritte per prime sono cio' che
 * permette, alla fine, di cambiare una struttura senza paura.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "archivio.h"
#include "binario.h"
#include "lista.h"
#include "messaggio.h"
#include "stack.h"
#include "storia.h"

typedef struct {
    char nome[NOME_MAX];
    bool presente;
    unsigned scritti;            /* quanti messaggi ha scritto */
    Lista *attesa;               /* i Messaggio * che lo aspettano: sono suoi */
    Stack *mosse;                /* i messaggi che ha messo in attesa lui */
} Utente;

static Lista *utenti = NULL;     /* gli Utente *: sono della lista */
static Storia *storia = NULL;    /* i messaggi consegnati, per istante */
static Utente *io = NULL;        /* chi sta scrivendo */
static uint32_t orologio = 0;    /* l'istante dell'ultimo messaggio */

#define FILE_ARCHIVIO "deposito.dat"

/* --- le callback: qui, e solo qui, si sa che cosa c'e' nelle liste --- */
static void utente_free(void *dato) {
    Utente *u = dato;
    lista_free(u->attesa);
    stack_free(u->mosse);
    free(u);
}

static bool ha_nome(const void *dato, void *ctx) {
    const Utente *u = dato;
    return strcmp(u->nome, ctx) == 0;
}

static bool ha_istante(const void *dato, void *ctx) {
    const Messaggio *m = dato;
    return m->istante == *(const uint32_t *)ctx;
}

static void stampa_messaggio(const Messaggio *m) {
    printf("INFO %u %s -> %s: %s\n", m->istante, m->da, m->a, m->testo);
}

/* l'utente con quel nome; se non c'e' lo crea, assente e senza messaggi */
static Utente *utente(const char *nome) {
    Utente *u = lista_trova(utenti, ha_nome, (void *)nome);
    if (u != NULL) return u;
    u = malloc(sizeof *u);
    if (u == NULL) return NULL;
    snprintf(u->nome, sizeof u->nome, "%s", nome);
    u->presente = false;
    u->scritti = 0;
    u->attesa = lista_new(messaggio_free);
    u->mosse = stack_new();
    if (u->attesa == NULL || u->mosse == NULL || !lista_aggiungi(utenti, u)) {
        utente_free(u);
        return NULL;
    }
    return u;
}

/* il messaggio e' stato letto: passa alla storia, al suo posto */
static void consegna(Messaggio *m) {
    printf("PRIV %s %s %s\n", m->da, m->a, m->testo);
    if (!storia_aggiungi(storia, m)) messaggio_free(m);
}

static void cmd_entra(const char *nome) {
    Utente *u = utente(nome);
    if (u == NULL) { printf("ERR memoria finita\n"); return; }
    u->presente = true;
    io = u;
    printf("BENVENUTO %s\n", u->nome);
    Messaggio *m;
    while ((m = lista_togli_primo(u->attesa)) != NULL) consegna(m);
}

static void cmd_a(const char *nome, const char *testo) {
    if (io == NULL) { printf("ERR prima /entra\n"); return; }  /* e nessun utente nuovo */
    Utente *u = utente(nome);
    if (u == NULL) { printf("ERR memoria finita\n"); return; }
    Messaggio *m = messaggio_new(++orologio, io->nome, u->nome, testo);
    if (m == NULL) { printf("ERR memoria finita\n"); return; }
    io->scritti++;
    if (u->presente) { consegna(m); return; }
    if (!lista_aggiungi(u->attesa, m)) {         /* rifiutato: e' ancora nostro */
        messaggio_free(m);
        printf("ERR memoria finita\n");
        return;
    }
    Mossa mossa = { .istante = m->istante };
    snprintf(mossa.a, sizeof mossa.a, "%s", u->nome);
    stack_push(io->mosse, mossa);
    printf("INFO %s non c'e': in attesa (%zu)\n", u->nome, lista_quanti(u->attesa));
}

/* ritira l'ultimo messaggio che chi scrive ha messo in attesa, dovunque sia */
static void cmd_annulla(void) {
    Mossa mossa;
    if (io == NULL || !stack_pop(io->mosse, &mossa)) {
        printf("ERR niente da annullare\n");
        return;
    }
    Utente *u = utente(mossa.a);
    Messaggio *m = lista_stacca(u->attesa, ha_istante, &mossa.istante);
    if (m == NULL) { printf("ERR gia' consegnato\n"); return; }
    printf("INFO ritirato: %s\n", m->testo);
    messaggio_free(m);                           /* staccato: e' nostro */
}

/* chi ha scritto di piu' viene prima; a parita', in ordine di nome */
static int per_scritti(const void *a, const void *b) {
    const Utente *x = *(Utente *const *)a, *y = *(Utente *const *)b;
    if (x->scritti != y->scritti) return (x->scritti < y->scritti) - (x->scritti > y->scritti);
    return strcmp(x->nome, y->nome);
}

static void cmd_classifica(void) {
    size_t n = lista_quanti(utenti);
    Utente **vista = malloc((n > 0 ? n : 1) * sizeof *vista);   /* puntatori in prestito */
    if (vista == NULL) { printf("ERR memoria finita\n"); return; }
    ListaIter it = lista_iter(utenti);
    for (size_t i = 0; i < n; i++) vista[i] = iter_prossimo(&it);
    qsort(vista, n, sizeof vista[0], per_scritti);
    for (size_t i = 0; i < n; i++)
        printf("INFO %zu. %s %u\n", i + 1, vista[i]->nome, vista[i]->scritti);
    free(vista);                                 /* solo l'array: gli utenti restano */
}

/* tutti i messaggi, o solo quelli scritti da qualcuno: si guardano tutti */
static void cmd_storia(const char *autore) {
    size_t trovati = 0;
    for (size_t i = 0; i < storia_quanti(storia); i++) {
        const Messaggio *m = storia_prendi(storia, i);
        if (autore[0] != '\0' && strcmp(m->da, autore) != 0) continue;
        stampa_messaggio(m);
        trovati++;
    }
    printf("INFO %zu messaggi su %zu\n", trovati, storia_quanti(storia));
}

/* i messaggi da un certo istante in poi: si salta al primo, per dimezzamenti */
static void cmd_da(uint32_t istante) {
    long prima = storia_confronti();
    size_t primo = storia_da(storia, istante);
    printf("INFO dal numero %zu (%ld confronti)\n", primo,
           storia_confronti() - prima);
    for (size_t i = primo; i < storia_quanti(storia); i++)
        stampa_messaggio(storia_prendi(storia, i));
}

/* scrive tutto lo stato in f; false al primo errore */
static bool scrivi_stato(FILE *f) {
    if (!archivio_scrivi_intestazione(f) || !archivio_scrivi_orologio(f, orologio))
        return false;
    ListaIter iu = lista_iter(utenti);
    Utente *u;
    while ((u = iter_prossimo(&iu)) != NULL) {
        if (!archivio_scrivi_utente(f, u->nome, u->scritti)) return false;
        ListaIter im = lista_iter(u->attesa);
        Messaggio *m;
        while ((m = iter_prossimo(&im)) != NULL)
            if (!archivio_scrivi_messaggio(f, 'A', m)) return false;
    }
    for (size_t i = 0; i < storia_quanti(storia); i++)
        if (!archivio_scrivi_messaggio(f, 'S', storia_prendi(storia, i))) return false;
    return true;
}

/* lo stesso stato, in byte: prima si conta, perche' l'intestazione dice quanti */
static bool scrivi_stato_binario(FILE *f) {
    Intestazione i = { .orologio = orologio, .utenti = (uint32_t)lista_quanti(utenti),
                       .messaggi = (uint32_t)storia_quanti(storia) };
    ListaIter iu = lista_iter(utenti);
    Utente *u;
    while ((u = iter_prossimo(&iu)) != NULL) i.messaggi += (uint32_t)lista_quanti(u->attesa);
    if (!binario_scrivi_intestazione(f, &i)) return false;

    iu = lista_iter(utenti);
    while ((u = iter_prossimo(&iu)) != NULL)
        if (!binario_scrivi_utente(f, u->nome, u->scritti)) return false;
    iu = lista_iter(utenti);
    while ((u = iter_prossimo(&iu)) != NULL) {
        ListaIter im = lista_iter(u->attesa);
        Messaggio *m;
        while ((m = iter_prossimo(&im)) != NULL)
            if (!binario_scrivi_messaggio(f, 'A', m)) return false;
    }
    for (size_t k = 0; k < storia_quanti(storia); k++)
        if (!binario_scrivi_messaggio(f, 'S', storia_prendi(storia, k))) return false;
    return true;
}

/* salva in un file provvisorio e solo alla fine lo mette al posto di quello vero */
static bool salva(const char *percorso, const char *modo, bool (*scrivi)(FILE *)) {
    char provvisorio[256];
    snprintf(provvisorio, sizeof provvisorio, "%s.tmp", percorso);
    FILE *f = fopen(provvisorio, modo);
    if (f == NULL) { perror(provvisorio); return false; }
    bool ok = scrivi(f);
    if (fclose(f) != 0) ok = false;              /* l'ultima scrittura e' qui */
    if (ok && rename(provvisorio, percorso) != 0) ok = false;
    if (!ok) remove(provvisorio);                /* il file vero e' intatto */
    return ok;
}

/* mette nello stato un messaggio letto dal file */
static bool rimetti(const Voce *v) {
    Messaggio *m = messaggio_new(v->numero, v->da, v->a, v->testo);
    if (m == NULL) return false;
    bool messo;
    if (v->tipo == 'S') messo = storia_aggiungi(storia, m);
    else {
        Utente *u = utente(v->a);
        messo = u != NULL && lista_aggiungi(u->attesa, m);
    }
    if (!messo) messaggio_free(m);
    return messo;
}

/* ricostruisce lo stato dal file in byte. Se il file non c'e' si parte da zero.
 * false se il file c'e' ma non si puo' usare: allora non va sovrascritto */
static bool carica(const char *percorso) {
    FILE *f = fopen(percorso, "rb");
    if (f == NULL) return true;                  /* la prima volta e' normale */
    Intestazione i;
    EsitoBin esito = binario_leggi_intestazione(f, &i);
    bool ok = esito == BIN_OK;
    if (esito == BIN_NON_ARCHIVIO) printf("ERR %s non e' un archivio di deposito\n", percorso);
    if (esito == BIN_VERSIONE) printf("ERR %s e' di una versione che non conosco\n", percorso);
    if (esito == BIN_TRONCATO) printf("ERR %s e' incompleto\n", percorso);

    uint32_t letti = 0;
    for (uint32_t k = 0; ok && k < i.utenti; k++) {
        char nome[NOME_MAX];
        uint32_t scritti;
        ok = binario_leggi_utente(f, nome, &scritti);
        Utente *u = ok ? utente(nome) : NULL;
        if (u != NULL) u->scritti = scritti;
    }
    for (; ok && letti < i.messaggi; letti++) {
        Voce v;
        ok = binario_leggi_messaggio(f, &v) && rimetti(&v);
    }
    if (esito == BIN_OK && !ok) printf("ERR %s e' rovinato dopo %u messaggi\n", percorso, letti);
    if (ok) {
        orologio = i.orologio;
        printf("INFO %u utenti, %u messaggi\n", i.utenti, i.messaggi);
    }
    fclose(f);
    return ok;
}

int main(void) {
    char riga[256], cmd[16], a1[64], a2[200];    /* a1: un nome, un numero o un file */
    utenti = lista_new(utente_free);
    storia = storia_new();
    if (utenti == NULL || storia == NULL) return 1;
    bool archivio_buono = carica(FILE_ARCHIVIO);
    if (!archivio_buono)
        printf("ERR %s non verra' sovrascritto\n", FILE_ARCHIVIO);
    while (fgets(riga, sizeof riga, stdin) != NULL) {
        cmd[0] = a1[0] = a2[0] = '\0';
        int n = sscanf(riga, "%15s %63s %199[^\n]", cmd, a1, a2);
        if (strlen(a1) >= NOME_MAX && strcmp(cmd, "/esporta") != 0)
            printf("ERR troppo lungo: %s\n", a1);            /* non sta in un nome */
        else if (strcmp(cmd, "/entra") == 0 && n == 2) cmd_entra(a1);
        else if (strcmp(cmd, "/a") == 0 && n == 3) cmd_a(a1, a2);
        else if (strcmp(cmd, "/annulla") == 0 && n == 1) cmd_annulla();
        else if (strcmp(cmd, "/storia") == 0 && n <= 2) cmd_storia(a1);
        else if (strcmp(cmd, "/classifica") == 0 && n == 1) cmd_classifica();
        else if (strcmp(cmd, "/esporta") == 0 && n == 2)
            printf(salva(a1, "w", scrivi_stato) ? "INFO esportato in %s\n"
                                                : "ERR non riesco a scrivere %s\n", a1);
        else if (strcmp(cmd, "/da") == 0 && n == 2)
            cmd_da((uint32_t)strtoul(a1, NULL, 10));
        else if (strcmp(cmd, "/taglia") == 0 && n == 2) {
            size_t tolti = storia_taglia(storia, (uint32_t)strtoul(a1, NULL, 10));
            printf("INFO tolti %zu, restano %zu\n", tolti, storia_quanti(storia));
        } else if (strcmp(cmd, "/esce") == 0 && n == 2) {
            Utente *u = lista_trova(utenti, ha_nome, a1);
            if (u != NULL) u->presente = false;
            if (u == io) io = NULL;              /* chi esce non scrive piu' */
            printf("INFO %s esce\n", a1);
        } else if (strcmp(cmd, "/fine") == 0) break;
        else printf("ERR non capisco: %s", riga);
    }
    if (archivio_buono && !salva(FILE_ARCHIVIO, "wb", scrivi_stato_binario))
        printf("ERR non riesco a salvare\n");
    printf("CIAO\n");
    lista_free(utenti);
    storia_free(storia);
    return 0;
}
