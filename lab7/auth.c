#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define ROWS     3000
#define SETSIZE  500
#define NSETS    6

/* One keystroke sample: the five columns of a data row. */
typedef struct {
    int key1, key2;      /* first + second key codes      */
    int fly;             /* fly time (ns)                 */
    int dwell1, dwell2;  /* first + second key dwell (ns) */
} Keystroke;

/* Load a user's file into data[]. Returns the number of rows read. */
int load_user(const char *filename, Keystroke data[]) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("Error: cannot open %s\n", filename);
        return 0;
    }

    char header[256];
    fgets(header, sizeof(header), fp);   /* skip the header row */

    int n = 0;
    while (n < ROWS &&
           fscanf(fp, "%d %d %d %d %d",
                  &data[n].key1, &data[n].key2, &data[n].fly,
                  &data[n].dwell1, &data[n].dwell2) == 5)
        n++;

    fclose(fp);
    return n;
}

double deviation(Keystroke *ref, Keystroke *mon) {
    int n = SETSIZE;   /* 500 */

    /* Digraph sum: fly times, 499 of them. */
    double digraph_sum = 0.0;
    for (int i = 0; i < n - 1; i++) {
        if (mon[i].fly == 0) continue;            /* skip divide-by-zero */
        digraph_sum += (double)abs(ref[i].fly - mon[i].fly) / mon[i].fly;
    }

    /* Monograph sum: 1st-key dwell times, 500 of them. */
    double monograph_sum = 0.0;
    for (int i = 0; i < n; i++)
        monograph_sum += (double)abs(ref[i].dwell1 - mon[i].dwell1) / mon[i].dwell1;

    double D = (digraph_sum / (n - 1) + monograph_sum / n) * 50.0;
    return D;
}

/*
 * Compute FAR and FRR at a given threshold, across all 5 users.
 *   FR (false reject): a user's own verification set scores D >= Thr.
 *      25 trials total (5 users x 5 sets).
 *   FA (false accept): another user's verification set scores D <= Thr.
 *      100 trials total (5 users x 4 others x 5 sets).
 */
void rates(Keystroke users[][ROWS], double thr, double *far, double *frr) {
    int fa = 0, fa_total = 0;
    int fr = 0, fr_total = 0;

    for (int u = 0; u < 5; u++) {
        Keystroke *enrol = &users[u][0];          /* this user's enrolment set */

        /* FR: this user's own 5 verification sets against their enrolment. */
        for (int s = 1; s < NSETS; s++) {
            double D = deviation(enrol, &users[u][s * SETSIZE]);
            fr_total++;
            if (D >= thr) fr++;
        }

        /* FA: the other 4 users' verification sets against this enrolment. */
        for (int v = 0; v < 5; v++) {
            if (v == u) continue;
            for (int s = 1; s < NSETS; s++) {
                double D = deviation(enrol, &users[v][s * SETSIZE]);
                fa_total++;
                if (D <= thr) fa++;
            }
        }
    }

    *far = (double)fa / fa_total;
    *frr = (double)fr / fr_total;
}

int main(void) {
    static Keystroke users[5][ROWS];   /* static: too big for the stack */
    char fname[32];

    for (int u = 0; u < 5; u++) {
        sprintf(fname, "user%d.txt", u + 1);
        int n = load_user(fname, users[u]);
        printf("Loaded %s: %d rows\n", fname, n);
    }

    /* FAR/FRR across a sweep of thresholds (for the report's table/graph). */
    printf("\n  Thr    FAR    FRR\n");
    for (double thr = 60.0; thr <= 95.0; thr += 2.5) {
        double far, frr;
        rates(users, thr, &far, &frr);
        printf("%6.1f  %.3f  %.3f\n", thr, far, frr);
    }

    /* Equal Error Rate: the threshold where FAR and FRR are closest. */
    double best = 1e9, et = 0, ef = 0, er = 0;
    for (double thr = 60.0; thr <= 95.0; thr += 0.1) {
        double far, frr;
        rates(users, thr, &far, &frr);
        if (fabs(far - frr) < best) { best = fabs(far - frr); et = thr; ef = far; er = frr; }
    }
    printf("\nEER near Thr = %.2f:  FAR = %.3f,  FRR = %.3f,  EER = %.3f\n",
           et, ef, er, (ef + er) / 2.0);

    return 0;
}
