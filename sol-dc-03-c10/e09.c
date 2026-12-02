/*
 * Esercizio 10.9 - Ribaltare un'immagine
 *
 * Tre comandi su file BMP non compressi a 24 bit:
 *
 *     ./bin/e09 genera prova.bmp            un'immagine di prova, 30 x 20
 *     ./bin/e09 genera prova.bmp 31 7       la stessa, con altre dimensioni
 *     ./bin/e09 info prova.bmp              larghezza, altezza, bit per pixel
 *     ./bin/e09 ribalta prova.bmp su.bmp    le informazioni, e una copia
 *                                           ribaltata dall'alto in basso
 *
 * L'intestazione di un BMP, 54 byte. Tutti gli interi sono little-endian: dal
 * byte meno significativo, qualunque sia la macchina.
 *
 *     0   2  la firma: 'B' 'M'
 *     2   4  la lunghezza del file
 *     6   2  riservati          8   2  riservati
 *    10   4  la posizione a cui cominciano i pixel
 *    14   4  la lunghezza della seconda parte dell'intestazione (40)
 *    18   4  la larghezza       22   4  l'altezza (con il segno)
 *    26   2  i piani (1)        28   2  i bit per pixel
 *    30   4  la compressione (0: nessuna)
 *    34   4  i byte occupati dai pixel
 *    38   4  la risoluzione orizzontale    42   4  quella verticale
 *    46   4  i colori della tavolozza      50   4  quelli importanti
 *
 * I pixel sono memorizzati per righe, tre byte per pixel (blu, verde, rosso),
 * e ogni riga e' riempita con zeri fino a un multiplo di quattro byte: una
 * riga di 30 pixel occupa 90 byte piu' 2 di riempimento. Con l'altezza
 * positiva la prima riga del file e' l'ultima dell'immagine, quella in basso.
 *
 * Scelte: ribaltare e' scrivere le righe nell'ordine inverso, quindi basta
 * una riga in memoria, non l'immagine: per ogni riga dell'uscita si va con
 * fseek alla riga corrispondente dell'ingresso, pixel + (righe - 1 - i) *
 * riga, e la si copia intera, riempimento compreso. L'intestazione si riscrive
 * campo per campo con gli stessi valori; i byte fra la posizione 54 e l'inizio
 * dei pixel, se ci sono, e quelli dopo l'ultima riga si copiano come sono:
 * cosi' ribaltando due volte si riottiene un file identico byte per byte. I
 * numeri dell'intestazione vengono dal file e non ci si fida: larghezza e
 * altezza devono essere ragionevoli, i pixel devono cominciare dopo
 * l'intestazione, e righe * riga deve stare nella lunghezza vera del file,
 * misurata con fseek e ftell, PRIMA di allocare la riga e di cominciare a
 * scrivere. Il conto si fa su 64 bit perche' non trabocchi. Un'altezza
 * negativa (righe dall'alto in basso) e' ammessa: le righe sono il suo valore
 * assoluto e si ribaltano allo stesso modo. Il file di uscita deve essere
 * diverso da quello d'ingresso: aprirlo in scrittura lo azzererebbe prima di
 * averlo letto. L'immagine di prova ha larghezza 30, non multipla di quattro,
 * proprio per avere il riempimento: il rosso cresce da sinistra a destra, il
 * verde dall'alto in basso, ed e' il verde a rovesciarsi nella copia.
 *
 * Errore tipico evitato: leggere l'intestazione con una struct. Dopo i due
 * byte della firma viene un campo di quattro: una struct che la descrive
 * avrebbe due byte di padding in mezzo, e una sola fread la leggerebbe
 * sfasata. Qui la struct Intestazione esiste solo in memoria: ogni campo e'
 * letto e scritto per conto suo con leggi_u16_le e leggi_u32_le (e i loro
 * contrari), che ricompongono il valore dai byte e funzionano anche su una
 * macchina big-endian.
 */
#include <errno.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INTESTAZIONE 54u            /* byte dell'intestazione nel file */
#define DIM_INFO     40u            /* la seconda parte: dalla posizione 14 */
#define LATO_MAX     4096           /* il massimo per l'immagine di prova */

/* l'intestazione in memoria: mai letta ne' scritta in blocco */
typedef struct {
    uint32_t dim_file;
    uint16_t riservato1, riservato2;
    uint32_t inizio_pixel;
    uint32_t dim_info;
    int32_t larghezza, altezza;
    uint16_t piani, bit;
    uint32_t compressione, dim_pixel;
    int32_t ris_x, ris_y;
    uint32_t colori, importanti;
} Intestazione;

typedef enum { BMP_OK, BMP_NON_BMP, BMP_TRONCATO } EsitoBmp;

/* ---- i mattoni: interi little-endian, un byte alla volta ---- */

static bool scrivi_u16_le(FILE *f, uint16_t x) {
    unsigned char b[2] = { (unsigned char)x, (unsigned char)(x >> 8) };
    return fwrite(b, 1, 2, f) == 2;
}

static bool scrivi_u32_le(FILE *f, uint32_t x) {
    unsigned char b[4] = { (unsigned char)x, (unsigned char)(x >> 8),
                           (unsigned char)(x >> 16), (unsigned char)(x >> 24) };
    return fwrite(b, 1, 4, f) == 4;
}

static bool leggi_u16_le(FILE *f, uint16_t *x) {
    unsigned char b[2];
    if (fread(b, 1, 2, f) != 2) return false;
    *x = (uint16_t)(b[0] | b[1] << 8);
    return true;
}

static bool leggi_u32_le(FILE *f, uint32_t *x) {
    unsigned char b[4];
    if (fread(b, 1, 4, f) != 4) return false;
    *x = b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24;
    return true;
}

/* con il segno: gli stessi quattro byte, in complemento a due */
static bool scrivi_i32_le(FILE *f, int32_t x) {
    return scrivi_u32_le(f, (uint32_t)x);
}

static bool leggi_i32_le(FILE *f, int32_t *x) {
    uint32_t u;
    if (!leggi_u32_le(f, &u)) return false;
    *x = u <= INT32_MAX ? (int32_t)u : -(int32_t)(UINT32_MAX - u) - 1;
    return true;
}

/* ---- l'intestazione ---- */

static EsitoBmp leggi_intestazione(FILE *f, Intestazione *t) {
    unsigned char firma[2];
    if (fread(firma, 1, 2, f) != 2 || firma[0] != 'B' || firma[1] != 'M')
        return BMP_NON_BMP;
    bool ok = leggi_u32_le(f, &t->dim_file)
           && leggi_u16_le(f, &t->riservato1) && leggi_u16_le(f, &t->riservato2)
           && leggi_u32_le(f, &t->inizio_pixel) && leggi_u32_le(f, &t->dim_info)
           && leggi_i32_le(f, &t->larghezza) && leggi_i32_le(f, &t->altezza)
           && leggi_u16_le(f, &t->piani) && leggi_u16_le(f, &t->bit)
           && leggi_u32_le(f, &t->compressione) && leggi_u32_le(f, &t->dim_pixel)
           && leggi_i32_le(f, &t->ris_x) && leggi_i32_le(f, &t->ris_y)
           && leggi_u32_le(f, &t->colori) && leggi_u32_le(f, &t->importanti);
    return ok ? BMP_OK : BMP_TRONCATO;
}

static bool scrivi_intestazione(FILE *f, const Intestazione *t) {
    return fputc('B', f) != EOF && fputc('M', f) != EOF
        && scrivi_u32_le(f, t->dim_file)
        && scrivi_u16_le(f, t->riservato1) && scrivi_u16_le(f, t->riservato2)
        && scrivi_u32_le(f, t->inizio_pixel) && scrivi_u32_le(f, t->dim_info)
        && scrivi_i32_le(f, t->larghezza) && scrivi_i32_le(f, t->altezza)
        && scrivi_u16_le(f, t->piani) && scrivi_u16_le(f, t->bit)
        && scrivi_u32_le(f, t->compressione) && scrivi_u32_le(f, t->dim_pixel)
        && scrivi_i32_le(f, t->ris_x) && scrivi_i32_le(f, t->ris_y)
        && scrivi_u32_le(f, t->colori) && scrivi_u32_le(f, t->importanti);
}

/* i byte di una riga di pixel nel file, riempimento compreso */
static uint64_t lunghezza_riga(uint64_t larghezza) {
    return (larghezza * 3 + 3) / 4 * 4;              /* al multiplo di 4 */
}

/* Controlla i numeri dell'intestazione contro cio' che il programma sa fare e
 * contro la lunghezza vera del file. Se va bene, in *riga i byte di una riga
 * e in *righe quante sono. Altrimenti false, con un messaggio. */
static bool controlla(const char *percorso, const Intestazione *t, long lunghezza,
                      size_t *riga, size_t *righe) {
    const char *motivo = NULL;
    if (t->bit != 24) motivo = "non e' a 24 bit per pixel";
    else if (t->compressione != 0) motivo = "e' compresso";
    else if (t->larghezza <= 0 || t->altezza == 0 || t->altezza == INT32_MIN)
        motivo = "ha dimensioni che non hanno senso";
    else if (t->inizio_pixel < INTESTAZIONE || (uint64_t)lunghezza < t->inizio_pixel)
        motivo = "dichiara i pixel in una posizione impossibile";
    if (motivo == NULL) {
        uint64_t r = lunghezza_riga((uint64_t)t->larghezza);
        uint64_t n = (uint64_t)(t->altezza > 0 ? t->altezza : -t->altezza);
        if (r * n > (uint64_t)lunghezza - t->inizio_pixel) {     /* su 64 bit */
            motivo = "e' piu' corto di quanto la sua intestazione dichiara";
        } else {
            *riga = (size_t)r;
            *righe = (size_t)n;
            return true;
        }
    }
    fprintf(stderr, "%s: %s\n", percorso, motivo);
    return false;
}

/* Apre un BMP, ne misura la lunghezza e ne legge l'intestazione. NULL, con un
 * messaggio, se non si apre o non e' un BMP. Il cursore resta alla 54. */
static FILE *bmp_apri(const char *percorso, Intestazione *t, long *lunghezza) {
    FILE *f = fopen(percorso, "rb");
    if (f == NULL) {
        perror(percorso);
        return NULL;
    }
    *lunghezza = -1;
    if (fseek(f, 0, SEEK_END) == 0) *lunghezza = ftell(f);
    if (*lunghezza < 0 || fseek(f, 0, SEEK_SET) != 0) {
        fprintf(stderr, "%s: non se ne puo' sapere la lunghezza\n", percorso);
        fclose(f);
        return NULL;
    }
    EsitoBmp esito = leggi_intestazione(f, t);
    if (esito != BMP_OK) {
        fprintf(stderr, "%s: %s\n", percorso, esito == BMP_NON_BMP
                ? "non e' un file BMP" : "l'intestazione e' troncata");
        fclose(f);
        return NULL;
    }
    return f;
}

static void stampa_informazioni(const char *percorso, const Intestazione *t) {
    printf("%s: larghezza %" PRId32 ", altezza %" PRId32 ", %u bit per pixel\n",
           percorso, t->larghezza, t->altezza, (unsigned)t->bit);
}

/* ---- i comandi ---- */

static int comando_info(const char *percorso) {
    Intestazione t;
    long lunghezza;
    size_t riga, righe;
    FILE *f = bmp_apri(percorso, &t, &lunghezza);
    if (f == NULL) return 1;
    fclose(f);
    stampa_informazioni(percorso, &t);
    if (!controlla(percorso, &t, lunghezza, &riga, &righe)) return 1;
    printf("pixel dalla posizione %" PRIu32 ", %zu righe di %zu byte "
           "(%zu di riempimento)%s\n", t.inizio_pixel, righe, riga,
           riga - (size_t)t.larghezza * 3,
           t.altezza < 0 ? ", dall'alto in basso" : ", dal basso in alto");
    return 0;
}

/* Copia quanti byte da in a out, dalle posizioni correnti; con quanti < 0
 * copia fino alla fine di in. false se mancano byte o la scrittura fallisce. */
static bool copia_byte(FILE *in, FILE *out, long quanti) {
    unsigned char blocco[4096];
    while (quanti != 0) {
        size_t chiesti = sizeof blocco;
        if (quanti > 0 && (size_t)quanti < chiesti) chiesti = (size_t)quanti;
        size_t letti = fread(blocco, 1, chiesti, in);
        if (letti == 0) return quanti < 0 && !ferror(in);        /* finito */
        if (fwrite(blocco, 1, letti, out) != letti) return false;
        if (quanti > 0) quanti -= (long)letti;
    }
    return true;
}

static int comando_ribalta(const char *ingresso, const char *uscita) {
    if (strcmp(ingresso, uscita) == 0) {
        fprintf(stderr, "il file di uscita deve essere diverso da quello d'ingresso\n");
        return 2;
    }
    Intestazione t;
    long lunghezza;
    size_t riga, righe;
    FILE *in = bmp_apri(ingresso, &t, &lunghezza);
    if (in == NULL) return 1;
    stampa_informazioni(ingresso, &t);
    if (!controlla(ingresso, &t, lunghezza, &riga, &righe)) {    /* prima di allocare */
        fclose(in);
        return 1;
    }
    unsigned char *pixel = malloc(riga);                 /* una riga, non l'immagine */
    FILE *out = pixel != NULL ? fopen(uscita, "wb") : NULL;
    if (out == NULL) {
        if (pixel == NULL) fprintf(stderr, "memoria esaurita\n");
        else perror(uscita);
        free(pixel);
        fclose(in);
        return 1;
    }

    long inizio = (long)t.inizio_pixel;
    /* l'intestazione campo per campo, poi cio' che la separa dai pixel */
    bool ok = scrivi_intestazione(out, &t)
           && copia_byte(in, out, inizio - (long)INTESTAZIONE);
    /* le righe, dall'ultima alla prima */
    for (size_t i = 0; ok && i < righe; i++) {
        long da = inizio + (long)((righe - 1 - i) * riga);
        ok = fseek(in, da, SEEK_SET) == 0
          && fread(pixel, 1, riga, in) == riga
          && fwrite(pixel, 1, riga, out) == riga;
    }
    /* e cio' che segue l'ultima riga, se c'e' */
    ok = ok && fseek(in, inizio + (long)(righe * riga), SEEK_SET) == 0
            && copia_byte(in, out, -1);

    free(pixel);
    fclose(in);
    if (fclose(out) != 0) ok = false;
    if (!ok) {
        fprintf(stderr, "%s: copia non riuscita\n", uscita);
        remove(uscita);                                  /* niente file a meta' */
        return 1;
    }
    printf("%s: copia ribaltata dall'alto in basso\n", uscita);
    return 0;
}

/* un gradiente: il rosso cresce verso destra, il verde verso il basso */
static int comando_genera(const char *percorso, int32_t larghezza, int32_t altezza) {
    size_t riga = (size_t)lunghezza_riga((uint64_t)larghezza);
    size_t righe = (size_t)altezza, colonne = (size_t)larghezza;
    unsigned char *pixel = calloc(riga, 1);              /* il riempimento e' a zero */
    if (pixel == NULL) {
        fprintf(stderr, "memoria esaurita\n");
        return 1;
    }
    FILE *f = fopen(percorso, "wb");
    if (f == NULL) {
        perror(percorso);
        free(pixel);
        return 1;
    }
    Intestazione t = {
        .dim_file = (uint32_t)(INTESTAZIONE + riga * righe),
        .inizio_pixel = INTESTAZIONE, .dim_info = DIM_INFO,
        .larghezza = larghezza, .altezza = altezza, .piani = 1, .bit = 24,
        .compressione = 0, .dim_pixel = (uint32_t)(riga * righe),
        .ris_x = 2835, .ris_y = 2835                     /* 72 punti per pollice */
    };
    bool ok = scrivi_intestazione(f, &t);
    for (size_t r = 0; ok && r < righe; r++) {
        size_t y = righe - 1 - r;                        /* nel file si parte dal basso */
        unsigned char verde = righe > 1 ? (unsigned char)(255 * y / (righe - 1)) : 0;
        for (size_t x = 0; x < colonne; x++) {
            unsigned char rosso = colonne > 1 ? (unsigned char)(255 * x / (colonne - 1)) : 0;
            pixel[3 * x] = (unsigned char)(255 - rosso);     /* blu */
            pixel[3 * x + 1] = verde;
            pixel[3 * x + 2] = rosso;
        }
        ok = fwrite(pixel, 1, riga, f) == riga;          /* con il riempimento */
    }
    free(pixel);
    if (fclose(f) != 0) ok = false;
    if (!ok) {
        fprintf(stderr, "%s: scrittura non riuscita\n", percorso);
        remove(percorso);
        return 1;
    }
    printf("%s: %" PRId32 " x %" PRId32 ", righe di %zu byte (%zu di riempimento)\n",
           percorso, larghezza, altezza, riga, riga - colonne * 3);
    return 0;
}

/* un lato dell'immagine di prova: da 1 a LATO_MAX */
static bool leggi_lato(const char *s, int32_t *x) {
    char *fine;
    errno = 0;
    long v = strtol(s, &fine, 10);
    if (fine == s || *fine != '\0' || errno == ERANGE || v < 1 || v > LATO_MAX) {
        fprintf(stderr, "%s: serve un numero fra 1 e %d\n", s, LATO_MAX);
        return false;
    }
    *x = (int32_t)v;
    return true;
}

int main(int argc, char *argv[]) {
    if (argc == 3 && strcmp(argv[1], "info") == 0) return comando_info(argv[2]);
    if (argc == 4 && strcmp(argv[1], "ribalta") == 0) return comando_ribalta(argv[2], argv[3]);
    if ((argc == 3 || argc == 5) && strcmp(argv[1], "genera") == 0) {
        int32_t larghezza = 30, altezza = 20;            /* 30 non e' multiplo di 4 */
        if (argc == 5 && (!leggi_lato(argv[3], &larghezza) || !leggi_lato(argv[4], &altezza)))
            return 2;
        return comando_genera(argv[2], larghezza, altezza);
    }
    fprintf(stderr,
            "uso: %s genera file.bmp [larghezza altezza]\n"
            "     %s info file.bmp\n"
            "     %s ribalta ingresso.bmp uscita.bmp\n", argv[0], argv[0], argv[0]);
    return 2;
}
