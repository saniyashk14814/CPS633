/*
 * acl.c -- Authorization module, ACL (DAC) part. CPS 633 Lab 7.
 *
 * Holds the Section 3.1 access-control matrix, forms per-file ACLs,
 * checks access requests (public default right is 'x'), and edits the
 * matrix on (user, file, new rights).
 */
#include <stdio.h>
#include <string.h>

#define NUSERS 5
#define NFILES 6

/* acm[user][file] = that cell's rights, e.g. "rwx", "rw", or "" for none. */
char acm[NUSERS][NFILES][4];

/* Load the initial matrix from the lab spec (Section 3.1). */
void init_acm(void) {
    const char *init[NUSERS][NFILES] = {
        {"rwx","rwx","rwx","rwx","rwx","rwx"},  /* User1 */
        {"rw", "",   "rx", "",   "r",  ""   },  /* User2 */
        {"",   "",   "rw", "rw", "",   ""   },  /* User3 */
        {"rx", "",   "",   "r",  "r",  ""   },  /* User4 */
        {"",   "rwx","",   "r",  "",   "r"  },  /* User5 */
    };
    for (int u = 0; u < NUSERS; u++)
        for (int f = 0; f < NFILES; f++)
            strcpy(acm[u][f], init[u][f]);
}

/* Effective rights = explicit rights + the public default 'x'. */
void effective(int u, int f, char *out) {
    strcpy(out, acm[u][f]);
    if (strchr(out, 'x') == NULL) strcat(out, "x");
}

/* Print the whole matrix. */
void print_acm(void) {
    printf("\n       File1 File2 File3 File4 File5 File6\n");
    for (int u = 0; u < NUSERS; u++) {
        printf("User%d  ", u + 1);
        for (int f = 0; f < NFILES; f++)
            printf("%-5s ", acm[u][f][0] ? acm[u][f] : "-");
        printf("\n");
    }
}

/* Print the ACLs: for each file, every user's effective rights. */
void print_acls(void) {
    printf("\nACLs (public/default right on every file: x)\n");
    for (int f = 0; f < NFILES; f++) {
        printf("File%d: ", f + 1);
        for (int u = 0; u < NUSERS; u++) {
            char eff[8];
            effective(u, f, eff);
            printf("User%d=%s  ", u + 1, eff);
        }
        printf("\n");
    }
}

/* Check a request (e.g. "r", "rw") for user u on file f, print the result. */
void check_access(int u, int f, const char *req) {
    char eff[8];
    effective(u, f, eff);
    int granted = 1;
    for (int i = 0; req[i]; i++)
        if (strchr(eff, req[i]) == NULL) { granted = 0; break; }

    if (granted)
        printf("Your '%s' access request to the file '%d' is granted\n", req, f + 1);
    else
        printf("You only have '%s' access rights to the file '%d'\n", eff, f + 1);
}

/* Edit the matrix: set user u's rights on file f. */
void edit_acm(int u, int f, const char *rights) {
    strcpy(acm[u][f], rights);
    printf("Updated: User%d on File%d is now '%s'\n",
           u + 1, f + 1, rights[0] ? rights : "(none)");
}

int main(void) {
    init_acm();
    int choice;
    for (;;) {
        printf("\n1=matrix  2=ACLs  3=request  4=edit  5=quit\nChoice: ");
        if (scanf("%d", &choice) != 1 || choice == 5) break;

        if (choice == 1) print_acm();
        else if (choice == 2) print_acls();
        else if (choice == 3) {
            int u, f; char req[8];
            printf("User (1-5): ");  scanf("%d", &u);
            printf("File (1-6): ");  scanf("%d", &f);
            printf("Access requested (r/w/x or combo): "); scanf("%7s", req);
            if (u < 1 || u > NUSERS || f < 1 || f > NFILES) { printf("bad input\n"); continue; }
            check_access(u - 1, f - 1, req);
        }
        else if (choice == 4) {
            int u, f; char rights[8];
            printf("User (1-5): ");  scanf("%d", &u);
            printf("File (1-6): ");  scanf("%d", &f);
            printf("New rights (rwx / rw / - for none): "); scanf("%7s", rights);
            if (u < 1 || u > NUSERS || f < 1 || f > NFILES) { printf("bad input\n"); continue; }
            if (strcmp(rights, "-") == 0) rights[0] = '\0';
            edit_acm(u - 1, f - 1, rights);
        }
    }
    return 0;
}
