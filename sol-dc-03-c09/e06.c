/*
 * Esercizio 9.6 - Contare
 *
 * Per ogni file nominato sulla riga di comando stampa righe, parole e
 * caratteri, e alla fine i totali, come il comando wc; senza argomenti conta
 * lo standard input.
 *
 *     ./bin/e06 e06_testo.txt e06_senza_a_capo.txt
 *     ./bin/e06 < e06_testo.txt
 *
 * Idea: un solo passaggio a caratteri con fgetc. Una parola comincia quando,
 * dopo uno spazio, arriva un carattere che non lo e': una variabile ricorda
 * se siamo dentro una parola. La variabile che riceve fgetc e' int, perche'
 * EOF resti distinto dal byte 0xFF.
 *
 * Scelte: "spazio" e' cio' che dice isspace (spazio, tabulazione, a capo e
 * gli altri), come per wc; i "caratteri" sono i byte. La funzione che conta
 * riceve un FILE * e non sa da dove arriva: per questo lo standard input e un
 * file si contano con lo stesso codice. Le colonne sono larghe come quelle di
 * wc, e la riga dei totali si chiama "total" come la sua, cosi' le due uscite
 * si confrontano con diff. La riga dei totali compare solo con piu' di un
 * file, e comprende i soli file che si sono aperti. Un file che non si apre
 * viene segnalato con perror e non ferma gli altri; il programma esce con 1
 * se almeno un file non si e' aperto (o non si e' letto fino in fondo: una
 * cartella si apre, ma la prima lettura fallisce).
 *
 * Errore tipico evitato: l'ultima riga senza a capo. Le righe sono gli a capo
 * contati: un file il cui ultimo carattere non e' '\n' risulta avere una riga
 * in meno di quelle che si vedono in un editor (e06_senza_a_capo.txt ne
 * mostra tre e ne conta due). E' la stessa scelta di wc, presa sapendolo: il
 * numero risponde a "quanti a capo ci sono", non a "quante righe vedo".
 */
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>

typedef struct {
    long righe, parole, caratteri;
} Conto;

/* Conta cio' che resta da leggere in f. false se la lettura si e' interrotta
 * per un errore e non per la fine dei dati. Non chiude f. */
static bool conta(FILE *f, Conto *k) {
    *k = (Conto){ .righe = 0, .parole = 0, .caratteri = 0 };
    bool in_parola = false;
    int c;                                       /* int, non char */
    while ((c = fgetc(f)) != EOF) {
        k->caratteri++;
        if (c == '\n') k->righe++;
        if (isspace(c)) in_parola = false;
        else if (!in_parola) {
            in_parola = true;
            k->parole++;
        }
    }
    return ferror(f) == 0;                       /* dopo la lettura: fine o errore? */
}

/* nome NULL: lo standard input, che non ha nome */
static void stampa(const Conto *k, const char *nome) {
    printf(" %7ld %7ld %7ld", k->righe, k->parole, k->caratteri);
    if (nome != NULL) printf(" %s", nome);
    putchar('\n');
}

int main(int argc, char *argv[]) {
    Conto k;
    if (argc == 1) {
        if (!conta(stdin, &k)) {
            perror("standard input");
            return 1;
        }
        stampa(&k, NULL);
        return 0;
    }

    Conto totale = { .righe = 0, .parole = 0, .caratteri = 0 };
    int esito = 0;
    for (int i = 1; i < argc; i++) {
        FILE *f = fopen(argv[i], "r");
        if (f == NULL) {
            perror(argv[i]);                     /* e si prosegue con gli altri */
            esito = 1;
            continue;
        }
        bool letto = conta(f, &k);
        if (!letto) perror(argv[i]);
        fclose(f);
        if (!letto) {
            esito = 1;
            continue;
        }
        stampa(&k, argv[i]);
        totale.righe += k.righe;
        totale.parole += k.parole;
        totale.caratteri += k.caratteri;
    }
    if (argc > 2) stampa(&totale, "total");
    return esito;
}
