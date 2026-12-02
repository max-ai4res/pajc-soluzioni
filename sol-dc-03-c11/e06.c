/*
 * Esercizio 11.6 - Cinque difetti
 *
 * Questa e' la versione CORRETTA della segreteria; quella con i cinque
 * difetti e' e06_bug.c (make la compila in bin/e06_bug, senza avvisi). Il
 * programma riceve messaggi dallo standard input, li tiene in un buffer
 * circolare di capacita' fissa, li consegna a richiesta e alla chiusura salva
 * quelli rimasti in un file binario. Un comando per riga:
 *
 *     metti testo...   mette un messaggio in attesa
 *     consegna         consegna il messaggio piu' vecchio
 *     stato            dice quanti messaggi aspettano
 *     fine             salva e termina (anche alla fine dell'ingresso)
 *
 *     printf 'metti uno\nmetti due\nmetti tre\nconsegna\nconsegna\nfine\n' | ./bin/e06
 *     ./bin/e06 prova        esegue le prove del buffer e del file (make test)
 *
 * Il file (e06_segreteria.dat): la firma "SEGR", quanti messaggi (4 byte,
 * big-endian), poi per ogni messaggio il numero (4 byte), la lunghezza del
 * testo (2 byte) e il testo senza terminatore.
 *
 * Con l'ingresso qui sopra (tre messaggi, due consegne) e06_bug stampa le
 * stesse righe di e06: "sembra funzionare".
 *
 * IL DIARIO, nell'ordine in cui i difetti si incontrano. Per ciascuno: lo
 * strumento, l'ingresso che lo fa vedere, la riga indicata e la riga
 * sbagliata (che non sempre coincidono), la correzione.
 *
 * 1. L'USO DOPO LA LIBERAZIONE. Strumento: AddressSanitizer.
 *        make asan-bug      (bin/e06_bug con -fsanitize=address)
 *        printf 'metti uno\nconsegna\n' | ./bin/e06_bug
 *        ERROR: AddressSanitizer: heap-use-after-free ... READ of size 4
 *            in cmd_consegna         freed by ... in messaggio_free
 *    Si manifesta quando una consegna VUOTA il buffer: cmd_consegna libera
 *    il messaggio e poi, per dire "consegnati tutti, fino al numero N",
 *    legge m->numero. Senza ASan stampa un numero qualunque (qui 0 o 2 invece
 *    di 1), e solo in quel caso: per questo con tre messaggi e due consegne
 *    non si vede. Correzione: l'ultima riga si stampa PRIMA di liberare.
 *
 * 2. L'ALLOCAZIONE DELLA DIMENSIONE SBAGLIATA. Strumento: AddressSanitizer.
 *        printf 'metti a\nmetti b\nmetti c\nmetti d\nmetti e\n' | ./bin/e06_bug
 *        ERROR: AddressSanitizer: heap-buffer-overflow ... WRITE of size 8
 *            in buffer_metti
 *        0 bytes after 32-byte region ... allocated by ... in buffer_init
 *    Si manifesta al QUINTO messaggio. buffer_init chiede malloc(cap): 32
 *    byte, cioe' il posto per 4 puntatori da 8 byte, non per 32. I primi
 *    quattro messaggi ci stanno, e per questo tre "funzionano". ASan indica
 *    la riga di buffer_metti che scrive nella cella, ed e' una riga giusta:
 *    quella sbagliata e' dove nasce l'array, e il rapporto la nomina in
 *    fondo ("allocated by"). Correzione: malloc(cap * sizeof *b->celle).
 *    Mettere un limite a quattro messaggi in buffer_metti avrebbe fatto
 *    tacere ASan e lasciato il difetto: e' "correggere il sintomo".
 *
 * 3. IL BUFFER PIENO CHE SEMBRA VUOTO. Strumento: una prova con assert (la
 *    funzione prove() qui sotto, incollata in e06_bug.c dopo aver corretto
 *    il difetto 2): fallisce
 *        assert(buffer_quanti(&b) == 4)   dopo quattro buffer_metti riuscite
 *    Dal programma si vede con 32 messaggi di fila, a partire dal buffer
 *    appena creato (testa a 0):
 *        (for i in $(seq 32); do echo "metti m$i"; done; echo stato; echo consegna)
 *            | ./bin/e06_bug
 *        ... in attesa il numero 32 (0 in tutto)
 *        0 in attesa
 *        niente da consegnare
 *    Il buffer aveva due indici, testa e fine, e nessun conteggio: con
 *    testa == fine non si distingue il vuoto dal pieno. Il controllo "pieno"
 *    era fine + 1 == testa, senza il modulo: con la testa a 0 non scatta mai,
 *    la trentaduesima scrittura riporta fine a 0 e i 32 messaggi diventano
 *    irraggiungibili: non vengono ne' salvati ne' liberati (leaks ne conta
 *    64 blocchi: 32 messaggi e 32 testi). Con il difetto 2 ancora presente lo
 *    stesso ingresso scrive fuori dall'array: prima si corregge quello.
 *    Correzione: testa e CONTEGGIO, come nell'anello della dispensa: vuoto
 *    e' n == 0, pieno e' n == cap, e la capacita' si usa tutta.
 *
 * 4. IL CARATTERE IN UN char. Strumento: un avviso del compilatore, con
 *    un'opzione in piu':
 *        gcc -std=c17 -Wall -Wextra -Wconversion -c e06_bug.c
 *        warning: implicit conversion loses integer precision: 'int' to 'char'
 *            while ((c = getchar()) != EOF ...
 *    getchar restituisce un int proprio per poter dire EOF, che non e' un
 *    carattere. In un char il byte 0xFF e EOF diventano lo stesso valore
 *    (dove char ha il segno, come qui): la riga viene spezzata in quel punto.
 *        printf 'metti citt\xff di mare\nstato\n' | ./bin/e06_bug
 *        in attesa il numero 1 (1 in tutto)        <- il testo e' solo "citt"
 *        non capisco:  di mare
 *    (0xFF e' la y con la dieresi in Latin-1, e compare in ogni file che non
 *    sia testo.) Dove char NON ha il segno, per esempio Linux su ARM, il
 *    difetto cambia faccia: nessun char vale EOF, il confronto e' sempre
 *    vero e il ciclo non finisce mai. Correzione: int c.
 *
 * 5. IL PUNTATORE NEL FILE. Strumento: fdump (make -C e07 fdump; oppure
 *    xxd, o hexdump -C).
 *        printf 'metti ciao a tutti\nfine\n' | ./bin/e06_bug
 *        ./e07/bin/fdump e06_segreteria.dat
 *        00000000  53 45 47 52  00 00 00 01  01 00 00 00  00 00 00 00  |SEGR............|
 *        00000010  50 9b f8 00  01 00 00 00                            |P.......|
 *    Il testo non c'e'. salva scriveva ogni messaggio con una sola fwrite
 *    della struct: 16 byte, cioe' il numero nell'ordine della macchina,
 *    quattro byte di riempimento e l'INDIRIZZO del testo, che cambia a ogni
 *    esecuzione (la seconda riga) e non vuol dire niente per chi rilegge. Il
 *    programma non rilegge il suo file: senza guardarci dentro non se ne
 *    accorge nessuno. Correzione: un campo alla volta, come dice il formato:
 *    numero, lunghezza, e i byte del testo.
 *
 * Che cosa ha trovato chi: ASan il primo e il secondo (e solo con l'ingresso
 * giusto: con tre messaggi e due consegne tace anche lui); una prova scritta
 * guardando il contratto il terzo; il compilatore, a chiederglielo, il
 * quarto; gli occhi sui byte il quinto. Con -Wall -Wextra -Werror i cinque
 * difetti compilano puliti.
 *
 * Errore tipico evitato: correggere il sintomo. Prima di cambiare la riga
 * indicata da ASan ci si chiede da dove viene l'indirizzo, o l'indice, che
 * li' risulta sbagliato: nel difetto 2 la riga indicata scrive in una cella
 * che esiste per il programma e non per malloc, e la correzione sta in
 * buffer_init; nel difetto 1 la riga indicata legge un campo, e la
 * correzione e' l'ordine fra la stampa e la liberazione.
 */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CAP       32             /* quanti messaggi tiene il buffer */
#define RIGA_MAX  256
#define FILE_DATI "e06_segreteria.dat"

typedef struct {
    uint32_t numero;             /* il numero d'ordine: 1, 2, 3... */
    char *testo;                 /* sullo heap: e' del messaggio */
} Messaggio;

typedef struct {
    Messaggio **celle;           /* i messaggi in attesa: sono del buffer */
    size_t cap;
    size_t testa;                /* la cella del piu' vecchio */
    size_t n;                    /* quanti sono: 0 e' vuoto, cap e' pieno */
} Buffer;

/* ---- il messaggio ---- */
static Messaggio *messaggio_new(uint32_t numero, const char *testo) {
    Messaggio *m = malloc(sizeof *m);
    char *copia = malloc(strlen(testo) + 1);
    if (m == NULL || copia == NULL) {
        free(m);
        free(copia);
        return NULL;
    }
    strcpy(copia, testo);
    m->numero = numero;
    m->testo = copia;
    return m;
}

static void messaggio_free(Messaggio *m) {
    free(m->testo);
    free(m);
}

/* ---- il buffer circolare ---- */
static bool buffer_init(Buffer *b, size_t cap) {
    b->celle = malloc(cap * sizeof *b->celle);   /* cap puntatori, non cap byte */
    if (b->celle == NULL) return false;
    b->cap = cap;
    b->testa = 0;
    b->n = 0;
    return true;
}

static bool buffer_vuoto(const Buffer *b) {
    return b->n == 0;
}

static size_t buffer_quanti(const Buffer *b) {
    return b->n;
}

/* false se il buffer e' pieno: il messaggio resta di chi chiama */
static bool buffer_metti(Buffer *b, Messaggio *m) {
    if (b->n == b->cap) return false;                /* pieno davvero */
    b->celle[(b->testa + b->n) % b->cap] = m;        /* la prima libera, girando */
    b->n++;
    return true;
}

/* il piu' vecchio, che passa a chi chiama; NULL se il buffer e' vuoto */
static Messaggio *buffer_togli(Buffer *b) {
    if (buffer_vuoto(b)) return NULL;
    Messaggio *m = b->celle[b->testa];
    b->testa = (b->testa + 1) % b->cap;
    b->n--;
    return m;
}

static void buffer_free(Buffer *b) {
    Messaggio *m;
    while ((m = buffer_togli(b)) != NULL) messaggio_free(m);
    free(b->celle);
}

/* ---- l'ingresso ---- */

/* una riga senza l'a capo, troncata se non sta nel buffer; false alla fine
 * dell'ingresso */
static bool leggi_riga(char *riga, size_t dim) {
    size_t n = 0;
    int c;                                       /* int: deve contenere anche EOF */
    while ((c = getchar()) != EOF && c != '\n')
        if (n + 1 < dim) riga[n++] = (char)c;
    riga[n] = '\0';
    return c != EOF || n > 0;
}

/* ---- il file ---- */
static bool scrivi_u16(FILE *f, uint16_t x) {
    unsigned char b[2] = { (unsigned char)(x >> 8), (unsigned char)x };
    return fwrite(b, 1, 2, f) == 2;
}

static bool scrivi_u32(FILE *f, uint32_t x) {
    unsigned char b[4] = { (unsigned char)(x >> 24), (unsigned char)(x >> 16),
                           (unsigned char)(x >> 8), (unsigned char)x };
    return fwrite(b, 1, 4, f) == 4;
}

static bool salva(const Buffer *b, const char *percorso) {
    FILE *f = fopen(percorso, "wb");
    if (f == NULL) return false;
    bool ok = fwrite("SEGR", 1, 4, f) == 4 && scrivi_u32(f, (uint32_t)buffer_quanti(b));
    for (size_t i = 0; ok && i < b->n; i++) {
        const Messaggio *m = b->celle[(b->testa + i) % b->cap];
        size_t lung = strlen(m->testo);          /* meno di RIGA_MAX: sta in 16 bit */
        ok = scrivi_u32(f, m->numero) && scrivi_u16(f, (uint16_t)lung)
            && fwrite(m->testo, 1, lung, f) == lung;     /* i byte, non l'indirizzo */
    }
    if (fclose(f) != 0) ok = false;              /* l'ultima scrittura e' qui */
    return ok;
}

/* ---- i comandi ---- */
static void cmd_metti(Buffer *b, const char *testo, uint32_t *prossimo) {
    Messaggio *m = messaggio_new(*prossimo, testo);
    if (m == NULL) {
        printf("memoria esaurita\n");
        return;
    }
    if (!buffer_metti(b, m)) {
        printf("buffer pieno: messaggio rifiutato\n");
        messaggio_free(m);                       /* rifiutato: e' ancora nostro */
        return;
    }
    printf("in attesa il numero %u (%zu in tutto)\n", m->numero, buffer_quanti(b));
    (*prossimo)++;
}

static void cmd_consegna(Buffer *b) {
    Messaggio *m = buffer_togli(b);
    if (m == NULL) {
        printf("niente da consegnare\n");
        return;
    }
    printf("%u: %s\n", m->numero, m->testo);
    if (buffer_vuoto(b)) printf("consegnati tutti, fino al numero %u\n", m->numero);
    messaggio_free(m);                           /* per ultima: dopo, m non si usa */
}

/* ---- le prove ---- */

/* Scritte guardando il contratto delle funzioni, senza toccare i campi: si
 * possono incollare cosi' come sono in e06_bug.c. Le chiamate stanno fuori
 * dagli assert, che con NDEBUG spariscono. */
static void prove(void) {
    const char *percorso = "e06_prova.tmp";
    Buffer b;
    bool ok = buffer_init(&b, 4);
    assert(ok);
    assert(buffer_vuoto(&b) && buffer_quanti(&b) == 0);
    assert(buffer_togli(&b) == NULL);

    /* pieno, partendo dalla testa a 0: quattro entrano, il quinto no */
    for (uint32_t i = 1; i <= 4; i++) {
        Messaggio *m = messaggio_new(i, "prova");
        assert(m != NULL);
        ok = buffer_metti(&b, m);
        assert(ok);
    }
    assert(buffer_quanti(&b) == 4);              /* pieno non e' vuoto */
    assert(!buffer_vuoto(&b));
    Messaggio *quinto = messaggio_new(5, "di troppo");
    assert(quinto != NULL);
    ok = buffer_metti(&b, quinto);
    assert(!ok);
    assert(buffer_quanti(&b) == 4);
    messaggio_free(quinto);                      /* rifiutato: e' rimasto nostro */

    /* a cavallo del bordo: escono nell'ordine in cui sono entrati */
    for (uint32_t i = 1; i <= 2; i++) {
        Messaggio *m = buffer_togli(&b);
        assert(m != NULL && m->numero == i);
        messaggio_free(m);
    }
    for (uint32_t i = 5; i <= 6; i++) {
        Messaggio *m = messaggio_new(i, i == 5 ? "ciao" : "");
        assert(m != NULL);
        ok = buffer_metti(&b, m);
        assert(ok);
    }
    assert(buffer_quanti(&b) == 4);
    for (uint32_t i = 3; i <= 4; i++) {
        Messaggio *m = buffer_togli(&b);
        assert(m != NULL && m->numero == i);
        messaggio_free(m);
    }

    /* il file: restano il 5 ("ciao") e il 6 (vuoto); i byte sono questi */
    const unsigned char atteso[] = { 'S', 'E', 'G', 'R', 0, 0, 0, 2,
                                     0, 0, 0, 5, 0, 4, 'c', 'i', 'a', 'o',
                                     0, 0, 0, 6, 0, 0 };
    unsigned char letto[64];
    ok = salva(&b, percorso);
    assert(ok);
    FILE *f = fopen(percorso, "rb");
    assert(f != NULL);
    size_t n = fread(letto, 1, sizeof letto, f);
    fclose(f);
    remove(percorso);
    assert(n == sizeof atteso);
    assert(memcmp(letto, atteso, sizeof atteso) == 0);

    /* svuotato fino in fondo, e' di nuovo vuoto e si puo' riempire */
    for (uint32_t i = 5; i <= 6; i++) {
        Messaggio *m = buffer_togli(&b);
        assert(m != NULL && m->numero == i);
        messaggio_free(m);
    }
    assert(buffer_vuoto(&b) && buffer_togli(&b) == NULL);
    Messaggio *m = messaggio_new(7, "resta dentro");
    assert(m != NULL);
    ok = buffer_metti(&b, m);
    assert(ok);
    buffer_free(&b);                             /* con un messaggio dentro */
    (void)n;
    (void)atteso;
    printf("test della segreteria: tutto bene\n");
}

int main(int argc, char *argv[]) {
    if (argc > 1 && strcmp(argv[1], "prova") == 0) {
        prove();
        return 0;
    }
    Buffer b;
    if (!buffer_init(&b, CAP)) return 1;
    uint32_t prossimo = 1;
    char riga[RIGA_MAX];
    while (leggi_riga(riga, sizeof riga)) {
        if (strncmp(riga, "metti ", 6) == 0 && riga[6] != '\0') cmd_metti(&b, riga + 6, &prossimo);
        else if (strcmp(riga, "consegna") == 0) cmd_consegna(&b);
        else if (strcmp(riga, "stato") == 0) printf("%zu in attesa\n", buffer_quanti(&b));
        else if (strcmp(riga, "fine") == 0) break;
        else if (riga[0] != '\0') printf("non capisco: %s\n", riga);
    }
    int esito = 0;
    if (salva(&b, FILE_DATI)) {
        printf("salvati %zu messaggi in %s\n", buffer_quanti(&b), FILE_DATI);
    } else {
        printf("non riesco a salvare in %s\n", FILE_DATI);
        esito = 1;
    }
    buffer_free(&b);
    return esito;
}
