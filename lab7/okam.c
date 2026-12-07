/*
 * okam.c -- OKAM integration: keystroke authentication + ACL authorization.
 * CPS 633 Lab 7.
 *
 * A user claims an identity and presents a keystroke sample. We compute
 * the deviation D between the claimed user's enrolment and the presented
 * sample. If D <= threshold the user is authenticated and the request
 * (file + access) goes to the ACL check; otherwise we print "Access Failed!".
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define ROWS 3000
#define SETSIZE 500
#define NUSERS 5
#define NFILES 6

typedef struct { int key1, key2, fly, dwell1, dwell2; } Keystroke;
Keystroke users[NUSERS][ROWS];
char acm[NUSERS][NFILES][4];

int load_user(const char *fn, Keystroke d[]) {
    FILE *fp = fopen(fn, "r");
    if (!fp) { printf("cannot open %s\n", fn); return 0; }
    char h[256]; fgets(h, sizeof(h), fp);
    int n = 0;
    while (n < ROWS &&
           fscanf(fp, "%d %d %d %d %d",
                  &d[n].key1, &d[n].key2, &d[n].fly, &d[n].dwell1, &d[n].dwell2) == 5)
        n++;
    fclose(fp); return n;
}

double deviation(Keystroke *ref, Keystroke *mon) {
    int n = SETSIZE; double dg = 0, mg = 0;
    for (int i = 0; i < n - 1; i++)
        if (mon[i].fly != 0) dg += (double)abs(ref[i].fly - mon[i].fly) / mon[i].fly;
    for (int i = 0; i < n; i++)
        mg += (double)abs(ref[i].dwell1 - mon[i].dwell1) / mon[i].dwell1;
    return (dg / (n - 1) + mg / n) * 50.0;
}

void init_acm(void) {
    const char *init[NUSERS][NFILES] = {
        {"rwx","rwx","rwx","rwx","rwx","rwx"},
        {"rw","","rx","","r",""},
        {"","","rw","rw","",""},
        {"rx","","","r","r",""},
        {"","rwx","","r","","r"},
    };
    for (int u = 0; u < NUSERS; u++)
        for (int f = 0; f < NFILES; f++) strcpy(acm[u][f], init[u][f]);
}
void effective(int u, int f, char *o) { strcpy(o, acm[u][f]); if (!strchr(o, 'x')) strcat(o, "x"); }
void check_access(int u, int f, const char *req) {
    char e[8]; effective(u, f, e); int g = 1;
    for (int i = 0; req[i]; i++) if (!strchr(e, req[i])) { g = 0; break; }
    if (g) printf("Your '%s' access request to the file '%d' is granted\n", req, f + 1);
    else   printf("You only have '%s' access rights to the file '%d'\n", e, f + 1);
}

int main(void) {
    for (int u = 0; u < NUSERS; u++) { char fn[32]; sprintf(fn, "user%d.txt", u + 1); load_user(fn, users[u]); }
    init_acm();

    int claim, sampU, sampS, file; double thr; char access[8];
    printf("=== OKAM access attempt ===\n");
    printf("Claimed user id (1-5): ");          scanf("%d", &claim);
    printf("Present sample from user (1-5): "); scanf("%d", &sampU);
    printf("...their verification set (1-5): ");scanf("%d", &sampS);
    printf("Threshold (EER ~76): ");            scanf("%lf", &thr);
    printf("File (1-6): ");                      scanf("%d", &file);
    printf("Access requested: ");                scanf("%7s", access);

    double D = deviation(&users[claim - 1][0], &users[sampU - 1][sampS * SETSIZE]);
    printf("\nDeviation D = %.4f  (threshold %.2f)\n", D, thr);

    if (D <= thr) {
        printf("Authenticated as User%d. Passing to authorization...\n", claim);
        check_access(claim - 1, file - 1, access);
    } else {
        printf("Access Failed!\n");
    }
    return 0;
}
