/*
 * Esercizio 10.8 - L'archivio a record fissi
 *
 * Un archivio di prodotti in un file binario: un'intestazione con firma e
 * versione, poi record tutti lunghi uguali. Il primo argomento e' il file, il
 * secondo il comando:
 *
 *     ./bin/e08 prodotti.dat aggiungi 101 "Penna blu" 40 150
 *     ./bin/e08 prodotti.dat leggi 0
 *     ./bin/e08 prodotti.dat modifica 0 38
 *     ./bin/e08 prodotti.dat elenco
 *
 * aggiungi vuole codice, nome, quantita' e prezzo in centesimi, e crea
 * l'archivio se non c'e'. I record si contano da zero.
 *
 * Il formato del file. Tutti gli interi sono scritti un byte alla volta, dal
 * piu' significativo (big-endian); nessuna struct viene scritta cosi' com'e'.
 *
 *   intestazione, 8 byte
 *     0   4  la firma: 'P' 'R' 'O' 'D'
 *     4   2  la versione del formato (1)
 *     6   2  riservati, a zero
 *   un prodotto, 36 byte
 *     0   4  il codice (uint32_t)
 *     4  24  il nome, riempito di zeri: al piu' 23 caratteri
 *    28   4  la quantita' (int32_t, in complemento a due)
 *    32   4  il prezzo in centesimi (uint32_t)
 *
 * Il record i comincia alla posizione 8 + i * 36.
 *
 * Scelte: quanti record ci sono non e' scritto nell'intestazione, si ricava
 * dalla lunghezza del file, (lunghezza - 8) / 36: cosi' aggiungi non ha un
 * contatore da tenere allineato. Se la divisione da' un resto il file e' stato
 * troncato a meta' di un record, e nessun comando lo tocca. Nessun comando
 * tiene in memoria piu' di un record: leggi va diritto al suo con fseek,
 * elenco li legge e li stampa uno alla volta, aggiungi li scorre uno alla
 * volta per rifiutare un codice gia' presente e poi scrive in fondo, modifica
 * va alla posizione del solo campo quantita' e riscrive quei quattro byte.
 * L'indice si controlla contro il numero dei record PRIMA di spostarsi: in
 * scrittura una fseek oltre la fine riesce, e la fwrite allungherebbe il file
 * lasciando un buco. Ogni funzione fa una fseek prima di leggere o di
 * scrivere, quindi sul flusso aperto con "r+b" fra una lettura e una scrittura
 * c'e' sempre uno spostamento, come lo standard richiede. Un nome troppo lungo
 * per il campo si rifiuta invece di troncarlo; in lettura si controlla che il
 * nome finisca con uno zero entro i suoi 24 byte. L'archivio nuovo si crea con
 * il modo "wbx", che fallisce se il file esiste gia': un file che c'e' non
 * viene mai azzerato.
 *
 * Errore tipico evitato: la dimensione del record non e' sizeof. La struct
 * Prodotto in memoria puo' avere del padding, e comunque non e' lei a decidere
 * il formato: nel file un record occupa 4 + 24 + 4 + 4 = 36 byte perche' cosi'
 * sono scritti i campi. Posizioni e conteggi usano solo le costanti del
 * formato (INTESTAZIONE, RECORD, POS_QUANTITA), mai sizeof(Prodotto).
 */
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- il formato: le costanti vengono dalla mappa, non da sizeof ---- */
#define VERSIONE     1
#define INTESTAZIONE 8L             /* byte dell'intestazione */
#define NOME_CAMPO   24             /* byte del nome nel file */
#define RECORD       36L            /* byte di un prodotto nel file */
#define POS_QUANTITA 28L            /* dove sta la quantita' dentro il record */

static const unsigned char FIRMA[4] = { 'P', 'R', 'O', 'D' };

/* il prodotto in memoria: comodo per il programma, mai scritto in blocco */
typedef struct {
    uint32_t codice;
    char nome[NOME_CAMPO];
    int32_t quantita;
    uint32_t prezzo;                /* in centesimi */
} Prodotto;

/* ---- i mattoni: interi in ordine dichiarato, nome a lunghezza fissa ---- */

static bool scrivi_u16(FILE *f, uint16_t x) {
    unsigned char b[2] = { (unsigned char)(x >> 8), (unsigned char)x };
    return fwrite(b, 1, 2, f) == 2;
}

static bool scrivi_u32(FILE *f, uint32_t x) {
    unsigned char b[4] = { (unsigned char)(x >> 24), (unsigned char)(x >> 16),
                           (unsigned char)(x >> 8), (unsigned char)x };
    return fwrite(b, 1, 4, f) == 4;
}

static bool leggi_u16(FILE *f, uint16_t *x) {
    unsigned char b[2];
    if (fread(b, 1, 2, f) != 2) return false;
    *x = (uint16_t)(b[0] << 8 | b[1]);
    return true;
}

static bool leggi_u32(FILE *f, uint32_t *x) {
    unsigned char b[4];
    if (fread(b, 1, 4, f) != 4) return false;
    *x = (uint32_t)b[0] << 24 | (uint32_t)b[1] << 16 | (uint32_t)b[2] << 8 | b[3];
    return true;
}

/* un intero con il segno viaggia come i suoi quattro byte in complemento a due */
static bool scrivi_i32(FILE *f, int32_t x) {
    return scrivi_u32(f, (uint32_t)x);
}

static bool leggi_i32(FILE *f, int32_t *x) {
    uint32_t u;
    if (!leggi_u32(f, &u)) return false;
    *x = u <= INT32_MAX ? (int32_t)u : -(int32_t)(UINT32_MAX - u) - 1;
    return true;
}

static bool scrivi_nome(FILE *f, const char *nome) {
    char campo[NOME_CAMPO] = { 0 };                  /* zeri dopo il nome */
    strncpy(campo, nome, NOME_CAMPO - 1);
    return fwrite(campo, 1, NOME_CAMPO, f) == NOME_CAMPO;
}

static bool leggi_nome(FILE *f, char nome[NOME_CAMPO]) {
    if (fread(nome, 1, NOME_CAMPO, f) != NOME_CAMPO) return false;
    return nome[NOME_CAMPO - 1] == '\0' && nome[0] != '\0';  /* terminato, non vuoto */
}

/* ---- intestazione e record ---- */

static bool scrivi_intestazione(FILE *f) {
    return fwrite(FIRMA, 1, 4, f) == 4 && scrivi_u16(f, VERSIONE) && scrivi_u16(f, 0);
}

static long posizione_record(long i) {
    return INTESTAZIONE + i * RECORD;                /* come base + i * dim */
}

/* scrive il prodotto alla posizione corrente: i campi in fila */
static bool scrivi_prodotto(FILE *f, const Prodotto *p) {
    return scrivi_u32(f, p->codice) && scrivi_nome(f, p->nome)
        && scrivi_i32(f, p->quantita) && scrivi_u32(f, p->prezzo);
}

/* legge il prodotto alla posizione corrente */
static bool leggi_prodotto(FILE *f, Prodotto *p) {
    return leggi_u32(f, &p->codice) && leggi_nome(f, p->nome)
        && leggi_i32(f, &p->quantita) && leggi_u32(f, &p->prezzo);
}

/* legge il record numero i, senza leggere quelli prima */
static bool leggi_record(FILE *f, long i, Prodotto *p) {
    if (fseek(f, posizione_record(i), SEEK_SET) != 0) return false;
    return leggi_prodotto(f, p);
}

/* Apre un archivio che esiste, ne controlla l'intestazione e conta i record.
 * NULL, con un messaggio, se non si apre o non e' un archivio in ordine. */
static FILE *archivio_apri(const char *percorso, const char *modo, long *quanti) {
    FILE *f = fopen(percorso, modo);
    if (f == NULL) {
        perror(percorso);
        return NULL;
    }
    unsigned char firma[4];
    uint16_t versione, riservati;
    long lunghezza = -1;
    if (fseek(f, 0, SEEK_END) == 0) lunghezza = ftell(f);
    if (lunghezza < 0 || fseek(f, 0, SEEK_SET) != 0) {
        fprintf(stderr, "%s: non se ne puo' sapere la lunghezza\n", percorso);
    } else if (fread(firma, 1, 4, f) != 4 || memcmp(firma, FIRMA, 4) != 0) {
        fprintf(stderr, "%s: non e' un archivio di prodotti\n", percorso);
    } else if (!leggi_u16(f, &versione) || !leggi_u16(f, &riservati)) {
        fprintf(stderr, "%s: l'intestazione e' troncata\n", percorso);
    } else if (versione != VERSIONE) {
        fprintf(stderr, "%s: versione %u del formato, questo programma conosce la %d\n",
                percorso, (unsigned)versione, VERSIONE);
    } else if ((lunghezza - INTESTAZIONE) % RECORD != 0) {
        fprintf(stderr, "%s: troncato a meta' di un record (%ld byte dopo l'ultimo completo)\n",
                percorso, (lunghezza - INTESTAZIONE) % RECORD);
    } else {
        *quanti = (lunghezza - INTESTAZIONE) / RECORD;
        return f;
    }
    fclose(f);
    return NULL;
}

/* Crea l'archivio vuoto se non esiste; se esiste non lo tocca. */
static void archivio_crea_se_manca(const char *percorso) {
    FILE *f = fopen(percorso, "wbx");                /* x: fallisce se c'e' gia' */
    if (f == NULL) return;                           /* c'e', o lo dira' l'apertura */
    bool ok = scrivi_intestazione(f);
    if (fclose(f) != 0) ok = false;
    if (!ok) remove(percorso);
}

/* ---- gli argomenti ---- */

/* un intero decimale fra minimo e massimo, senza niente dopo */
static bool leggi_intero(const char *s, long long minimo, long long massimo, long long *x) {
    char *fine;
    errno = 0;
    long long v = strtoll(s, &fine, 10);
    if (fine == s || *fine != '\0' || errno == ERANGE || v < minimo || v > massimo)
        return false;
    *x = v;
    return true;
}

/* l'indice di un record: un numero fra 0 e quanti - 1 */
static bool leggi_indice(const char *s, long quanti, long *i) {
    long long v;
    if (!leggi_intero(s, 0, INT32_MAX, &v) || v >= quanti) {
        fprintf(stderr, "%s: non e' un record dell'archivio, che ne ha %ld\n", s, quanti);
        return false;
    }
    *i = (long)v;
    return true;
}

static void stampa_prodotto(long i, const Prodotto *p) {
    printf("%4ld  %10" PRIu32 "  %-23s  %8" PRId32 "  %7" PRIu32 ".%02" PRIu32 "\n",
           i, p->codice, p->nome, p->quantita, p->prezzo / 100, p->prezzo % 100);
}

/* ---- i comandi ---- */

static int comando_aggiungi(const char *percorso, char *argomenti[]) {
    Prodotto nuovo = { 0 };
    long long codice, quantita, prezzo;
    if (!leggi_intero(argomenti[0], 0, UINT32_MAX, &codice)
        || !leggi_intero(argomenti[2], INT32_MIN, INT32_MAX, &quantita)
        || !leggi_intero(argomenti[3], 0, UINT32_MAX, &prezzo)) {
        fprintf(stderr, "codice, quantita' e prezzo in centesimi devono essere numeri "
                        "che stanno nei loro campi\n");
        return 2;
    }
    size_t lunga = strlen(argomenti[1]);
    if (lunga == 0 || lunga >= NOME_CAMPO) {
        fprintf(stderr, "il nome deve avere da 1 a %d caratteri\n", NOME_CAMPO - 1);
        return 2;
    }
    nuovo.codice = (uint32_t)codice;
    strcpy(nuovo.nome, argomenti[1]);
    nuovo.quantita = (int32_t)quantita;
    nuovo.prezzo = (uint32_t)prezzo;

    archivio_crea_se_manca(percorso);
    long quanti;
    FILE *f = archivio_apri(percorso, "r+b", &quanti);
    if (f == NULL) return 1;

    /* il codice c'e' gia'? Un record alla volta, dal primo */
    bool letto = fseek(f, posizione_record(0), SEEK_SET) == 0;
    for (long i = 0; letto && i < quanti; i++) {
        Prodotto p;
        letto = leggi_prodotto(f, &p);
        if (letto && p.codice == nuovo.codice) {
            fprintf(stderr, "il codice %" PRIu32 " c'e' gia', al record %ld\n", p.codice, i);
            fclose(f);
            return 1;
        }
    }
    if (!letto) {
        fprintf(stderr, "%s: record illeggibile, non aggiungo niente\n", percorso);
        fclose(f);
        return 1;
    }

    /* in fondo: la fseek separa le letture dalla scrittura */
    bool ok = fseek(f, posizione_record(quanti), SEEK_SET) == 0 && scrivi_prodotto(f, &nuovo);
    if (fclose(f) != 0) ok = false;
    if (!ok) {
        fprintf(stderr, "%s: scrittura non riuscita\n", percorso);
        return 1;
    }
    printf("aggiunto come record %ld\n", quanti);
    return 0;
}

static int comando_leggi(const char *percorso, const char *indice) {
    long quanti, i;
    FILE *f = archivio_apri(percorso, "rb", &quanti);
    if (f == NULL) return 1;
    int esito = 1;
    Prodotto p;
    if (leggi_indice(indice, quanti, &i)) {
        if (leggi_record(f, i, &p)) {
            stampa_prodotto(i, &p);
            esito = 0;
        } else {
            fprintf(stderr, "%s: il record %ld e' illeggibile\n", percorso, i);
        }
    }
    fclose(f);
    return esito;
}

static int comando_modifica(const char *percorso, const char *indice, const char *valore) {
    long long quantita;
    if (!leggi_intero(valore, INT32_MIN, INT32_MAX, &quantita)) {
        fprintf(stderr, "%s: non e' una quantita'\n", valore);
        return 2;
    }
    long quanti, i;
    FILE *f = archivio_apri(percorso, "r+b", &quanti);
    if (f == NULL) return 1;
    if (!leggi_indice(indice, quanti, &i)) {         /* prima di spostarsi */
        fclose(f);
        return 1;
    }
    /* quattro byte sul posto: il resto del record e del file non si tocca */
    bool ok = fseek(f, posizione_record(i) + POS_QUANTITA, SEEK_SET) == 0
           && scrivi_i32(f, (int32_t)quantita);
    Prodotto p;
    bool riletto = ok && leggi_record(f, i, &p);     /* con la sua fseek */
    if (fclose(f) != 0) ok = false;
    if (!ok) {
        fprintf(stderr, "%s: scrittura non riuscita\n", percorso);
        return 1;
    }
    if (riletto) stampa_prodotto(i, &p);
    return 0;
}

static int comando_elenco(const char *percorso) {
    long quanti;
    FILE *f = archivio_apri(percorso, "rb", &quanti);
    if (f == NULL) return 1;
    int esito = 0;
    if (fseek(f, posizione_record(0), SEEK_SET) != 0) quanti = 0;
    for (long i = 0; i < quanti; i++) {              /* uno alla volta */
        Prodotto p;
        if (!leggi_prodotto(f, &p)) {
            fprintf(stderr, "%s: il record %ld e' illeggibile\n", percorso, i);
            esito = 1;
            break;
        }
        stampa_prodotto(i, &p);
    }
    if (esito == 0) printf("%ld prodotti\n", quanti);
    fclose(f);
    return esito;
}

int main(int argc, char *argv[]) {
    if (argc >= 3) {
        const char *percorso = argv[1], *comando = argv[2];
        if (strcmp(comando, "aggiungi") == 0 && argc == 7)
            return comando_aggiungi(percorso, argv + 3);
        if (strcmp(comando, "leggi") == 0 && argc == 4)
            return comando_leggi(percorso, argv[3]);
        if (strcmp(comando, "modifica") == 0 && argc == 5)
            return comando_modifica(percorso, argv[3], argv[4]);
        if (strcmp(comando, "elenco") == 0 && argc == 3)
            return comando_elenco(percorso);
    }
    fprintf(stderr,
            "uso: %s archivio aggiungi codice nome quantita prezzo_in_centesimi\n"
            "     %s archivio leggi i\n"
            "     %s archivio modifica i quantita\n"
            "     %s archivio elenco\n", argv[0], argv[0], argv[0], argv[0]);
    return 2;
}
