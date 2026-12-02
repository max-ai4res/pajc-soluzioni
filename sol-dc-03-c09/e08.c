/*
 * Esercizio 9.8 - La rubrica su file
 *
 * Una rubrica di contatti (nome, numero di telefono, una nota libera) viene
 * caricata all'avvio dal file nominato sulla riga di comando e salvata alla
 * chiusura. I comandi arrivano dallo standard input, uno per riga:
 *
 *     + nome numero nota    aggiunge il contatto; se il nome c'e' gia', ne
 *                           cambia numero e nota. La nota puo' mancare
 *     - nome                toglie il contatto
 *     elenco                stampa la rubrica
 *
 *     printf 'elenco\n' | ./bin/e08 e08_rubrica.txt
 *     cp e08_rubrica.txt e08_prova.txt
 *     printf '+ Nami 0307654321 a domani\n- Max\nelenco\n' | ./bin/e08 e08_prova.txt
 *
 * Il formato del file: testo, una riga per voce, i campi separati da ';'.
 *
 *     rubrica 1                              la prima riga: nome e versione
 *     Greta;0301234567;collega; ufficio 12   un contatto: nome;numero;nota
 *     Max;3331234567;                        un contatto senza nota
 *
 *   - il nome e il numero non contengono ';' ne' spazi, e non sono vuoti; il
 *     nome ha al piu' 31 caratteri, il numero al piu' 19;
 *   - la nota e' l'ultimo campo e arriva fino alla fine della riga: puo'
 *     contenere ';' e spazi, puo' essere vuota, ha al piu' 199 caratteri;
 *   - il secondo ';' c'e' sempre, anche quando la nota e' vuota;
 *   - se lo stesso nome compare in piu' righe vale l'ultima.
 *
 * Idea: la rubrica in memoria e' un array di Contatto che cresce per
 * raddoppio, con ricerca sequenziale per nome. Si legge con fgets e si smonta
 * con sscanf, guardandone il valore di ritorno e scrivendo le larghezze; si
 * salva con la ricetta del file provvisorio: tutto in "<file>.tmp", fclose
 * controllata, e solo se e' andato tutto bene rename sul file vero, altrimenti
 * remove del provvisorio. In ogni istante sul disco c'e' una rubrica intera.
 *
 * Scelte: chi legge non si fida. Se la prima riga non e' "rubrica 1" il file
 * non e' una rubrica: il programma lo dice e termina senza toccarlo. Una riga
 * che non rispetta il formato (un campo mancante o vuoto, uno spazio nel
 * numero, un nome o una nota troppo lunghi, una riga piu' lunga del buffer)
 * viene scartata tutta e contata: mai dati letti a meta'. Se il file non
 * esiste si parte da una rubrica vuota, e sara' creato al salvataggio. Si
 * salva alla chiusura solo se un comando ha cambiato la rubrica: cosi' il
 * solo "elenco" non riscrive il file, e le righe scartate, che il salvataggio
 * non puo' conservare, spariscono soltanto quando chi usa il programma ha
 * visto il conteggio e ha comunque modificato. I comandi si leggono con
 * buffer larghi quanto la riga e poi si controllano le lunghezze: con %31s un
 * nome di quaranta caratteri verrebbe spezzato, e il suo resto preso per il
 * numero. L'elenco e' nell'ordine di inserimento.
 *
 * Errore tipico evitato: la nota vuota. La riga "Max;3331234567;" finisce con
 * il separatore, e %199[^\n] su una stringa vuota non converte niente: sscanf
 * restituisce 2 e non 3. Qui la nota viene azzerata prima della sscanf e si
 * accettano tutti e due i risultati; poi, perche' "2" non voglia dire anche
 * "manca il secondo separatore", si controlla che dopo il numero ci sia
 * davvero un ';' e che la nota letta arrivi alla fine della riga.
 *
 * Codice d'uscita: 0 se tutto e' andato bene; 1 se il file non e' una rubrica,
 * non si legge o non si salva; 2 per l'uso sbagliato.
 */
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FIRMA      "rubrica 1"
#define NOME_MAX   32
#define NUMERO_MAX 20
#define NOTA_MAX   200
#define RIGA_MAX   256           /* la riga valida piu' lunga: 31 + 1 + 19 + 1 + 199 */

typedef struct {
    char nome[NOME_MAX];
    char numero[NUMERO_MAX];
    char nota[NOTA_MAX];
} Contatto;

typedef struct {
    Contatto *v;
    size_t n, cap;
} Rubrica;

typedef enum { CARICA_OK, CARICA_NUOVA, CARICA_NON_RUBRICA, CARICA_ERRORE } EsitoCarica;

/* ---- la rubrica in memoria ---- */

/* l'indice del contatto con quel nome; r->n se non c'e' */
static size_t rubrica_cerca(const Rubrica *r, const char *nome) {
    size_t i = 0;
    while (i < r->n && strcmp(r->v[i].nome, nome) != 0) i++;
    return i;
}

/* Aggiunge il contatto, o lo sostituisce se il nome c'e' gia' (*nuovo dice
 * quale dei due). false se manca la memoria. */
static bool rubrica_metti(Rubrica *r, const Contatto *c, bool *nuovo) {
    size_t i = rubrica_cerca(r, c->nome);
    *nuovo = i == r->n;
    if (*nuovo && r->n == r->cap) {
        size_t cap = r->cap == 0 ? 8 : r->cap * 2;
        Contatto *v = realloc(r->v, cap * sizeof *v);
        if (v == NULL) return false;
        r->v = v;
        r->cap = cap;
    }
    r->v[i] = *c;
    if (*nuovo) r->n++;
    return true;
}

/* false se il nome non c'e' */
static bool rubrica_togli(Rubrica *r, const char *nome) {
    size_t i = rubrica_cerca(r, nome);
    if (i == r->n) return false;
    memmove(&r->v[i], &r->v[i + 1], (r->n - i - 1) * sizeof r->v[0]);
    r->n--;
    return true;
}

static void rubrica_elenco(const Rubrica *r) {
    if (r->n == 0) printf("la rubrica e' vuota\n");
    for (size_t i = 0; i < r->n; i++)
        printf("  %-12s %-14s %s\n", r->v[i].nome, r->v[i].numero, r->v[i].nota);
}

/* ---- il formato ---- */

/* una riga intera senza l'a capo; se e' piu' lunga del buffer butta il resto.
 * 1: letta; 0: fine del file; -1: troppo lunga */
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

/* Smonta una riga "nome;numero;nota". false se non rispetta il formato: in
 * quel caso *c non va usato. */
static bool smonta(const char *riga, Contatto *c) {
    *c = (Contatto){ .nota = "" };               /* la nota vuota e' gia' pronta */
    int letti = sscanf(riga, "%31[^; ];%19[^; ];%199[^\n]", c->nome, c->numero, c->nota);
    if (letti != 2 && letti != 3) return false;  /* 2: la nota e' vuota, o manca */
    size_t dopo = strlen(c->nome) + 1 + strlen(c->numero);
    if (riga[dopo] != ';') return false;         /* il secondo separatore ci vuole */
    return strlen(c->nota) == strlen(riga + dopo + 1);   /* niente avanzi */
}

/* Carica la rubrica dal file. Le righe non valide vengono scartate e contate
 * in *scartate. */
static EsitoCarica carica(Rubrica *r, const char *percorso, size_t *scartate) {
    FILE *f = fopen(percorso, "r");
    if (f == NULL) {
        if (errno == ENOENT) return CARICA_NUOVA;    /* non c'e' ancora */
        perror(percorso);
        return CARICA_ERRORE;
    }
    EsitoCarica esito = CARICA_OK;
    char riga[RIGA_MAX];
    if (leggi_riga(f, riga, sizeof riga) != 1 || strcmp(riga, FIRMA) != 0) {
        esito = CARICA_NON_RUBRICA;
    } else {
        int letta;
        while (esito == CARICA_OK && (letta = leggi_riga(f, riga, sizeof riga)) != 0) {
            Contatto c;
            bool nuovo;
            if (letta < 0 || !smonta(riga, &c)) {
                (*scartate)++;
            } else if (!rubrica_metti(r, &c, &nuovo)) {
                fprintf(stderr, "memoria esaurita\n");
                esito = CARICA_ERRORE;
            }
        }
        if (ferror(f)) {                         /* dopo la lettura: fine o errore? */
            perror(percorso);
            esito = CARICA_ERRORE;
        }
    }
    fclose(f);                                   /* un'uscita sola, una chiusura */
    return esito;
}

static bool scrivi_rubrica(FILE *f, const Rubrica *r) {
    if (fprintf(f, "%s\n", FIRMA) < 0) return false;
    for (size_t i = 0; i < r->n; i++)
        if (fprintf(f, "%s;%s;%s\n", r->v[i].nome, r->v[i].numero, r->v[i].nota) < 0)
            return false;
    return true;
}

/* salva in un file provvisorio e solo alla fine lo mette al posto del vero */
static bool salva(const Rubrica *r, const char *percorso) {
    char provvisorio[1024];
    int n = snprintf(provvisorio, sizeof provvisorio, "%s.tmp", percorso);
    if (n < 0 || (size_t)n >= sizeof provvisorio) {
        fprintf(stderr, "%s: nome troppo lungo\n", percorso);
        return false;
    }
    FILE *f = fopen(provvisorio, "w");
    if (f == NULL) {
        perror(provvisorio);
        return false;
    }
    bool ok = scrivi_rubrica(f, r);
    if (fclose(f) != 0) ok = false;              /* l'ultima scrittura e' qui */
    if (ok && rename(provvisorio, percorso) != 0) ok = false;
    if (!ok) {
        perror(provvisorio);
        remove(provvisorio);                     /* il file vero e' intatto */
    }
    return ok;
}

/* ---- i comandi ---- */

/* Esegue un comando; *modificata diventa true se la rubrica e' cambiata.
 * false solo se manca la memoria. */
static bool esegui(Rubrica *r, const char *riga, bool *modificata) {
    char comando[8];
    if (sscanf(riga, "%7s", comando) != 1) return true;      /* riga vuota */

    if (strcmp(comando, "elenco") == 0) {
        rubrica_elenco(r);
    } else if (strcmp(comando, "+") == 0) {
        /* buffer larghi quanto la riga: le lunghezze si controllano dopo */
        char nome[RIGA_MAX], numero[RIGA_MAX], nota[RIGA_MAX] = "";
        int letti = sscanf(riga, " + %255s %255s %255[^\n]", nome, numero, nota);
        if (letti != 2 && letti != 3) {          /* 2: senza nota */
            fprintf(stderr, "uso: + nome numero nota\n");
        } else if (strlen(nome) >= NOME_MAX || strlen(numero) >= NUMERO_MAX ||
                   strlen(nota) >= NOTA_MAX) {
            fprintf(stderr, "%s: nome, numero o nota troppo lunghi (%d, %d, %d)\n", nome,
                    NOME_MAX - 1, NUMERO_MAX - 1, NOTA_MAX - 1);
        } else if (strchr(nome, ';') != NULL || strchr(numero, ';') != NULL) {
            fprintf(stderr, "%s: nome e numero non possono contenere ';'\n", nome);
        } else {
            Contatto c;
            bool nuovo;
            strcpy(c.nome, nome);                /* le lunghezze sono controllate */
            strcpy(c.numero, numero);
            strcpy(c.nota, nota);
            if (!rubrica_metti(r, &c, &nuovo)) return false;
            *modificata = true;
            printf("%s %s\n", nuovo ? "aggiunto" : "aggiornato", nome);
        }
    } else if (strcmp(comando, "-") == 0) {
        char nome[RIGA_MAX];
        if (sscanf(riga, " - %255s", nome) != 1) {
            fprintf(stderr, "uso: - nome\n");
        } else if (rubrica_togli(r, nome)) {
            *modificata = true;
            printf("tolto %s\n", nome);
        } else {
            printf("%s: non c'e'\n", nome);
        }
    } else {
        fprintf(stderr, "%s: comando sconosciuto (+ nome numero nota, - nome, elenco)\n",
                comando);
    }
    return true;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "uso: %s rubrica.txt   (i comandi dallo standard input)\n", argv[0]);
        return 2;
    }
    const char *percorso = argv[1];
    Rubrica r = { .v = NULL, .n = 0, .cap = 0 };
    size_t scartate = 0;
    int esito = 0;

    switch (carica(&r, percorso, &scartate)) {
    case CARICA_OK:
        printf("%zu contatti caricati da %s", r.n, percorso);
        if (scartate > 0) printf(", %zu righe scartate", scartate);
        putchar('\n');
        break;
    case CARICA_NUOVA:
        printf("%s non c'e': rubrica nuova\n", percorso);
        break;
    case CARICA_NON_RUBRICA:
        fprintf(stderr, "%s non e' una rubrica: non lo tocco\n", percorso);
        esito = 1;
        break;
    case CARICA_ERRORE:
        esito = 1;
        break;
    }

    if (esito == 0) {
        bool modificata = false, memoria = true;
        char riga[RIGA_MAX];
        int letta;
        while (memoria && (letta = leggi_riga(stdin, riga, sizeof riga)) != 0) {
            if (letta < 0) fprintf(stderr, "comando troppo lungo: ignorato\n");
            else memoria = esegui(&r, riga, &modificata);
        }
        if (!memoria) {
            fprintf(stderr, "memoria esaurita\n");
            esito = 1;
        }
        /* si salva anche se e' mancata la memoria: cio' che c'e' e' coerente */
        if (modificata) {
            if (salva(&r, percorso)) {
                printf("%zu contatti salvati in %s\n", r.n, percorso);
            } else {
                fprintf(stderr, "%s: non salvato, il file e' rimasto com'era\n", percorso);
                esito = 1;
            }
        }
    }
    free(r.v);
    return esito;
}
