/*
 * rbac.c -- Authorization module, RBAC3 part. CPS 633 Lab 7.
 *
 * Roles: Sales, Technical Staff, Manager. Users are assigned to roles
 * (only one manager). Role rights are derived from the Section 3.1
 * matrix as the union of each role's users; the Manager inherits the
 * union of all other roles. Public default right is 'x'.
 */
#include <stdio.h>
#include <string.h>

#define NUSERS 5
#define NFILES 6
#define NROLES 3
enum { SALES, TECH, MANAGER };
const char *role_name[NROLES] = { "Sales", "Technical Staff", "Manager" };

char role_rights[NROLES][NFILES][4];
int  user_role[NUSERS];

/* Add every right char in src into dst (set union). */
void add_rights(char *dst, const char *src) {
    for (int i = 0; src[i]; i++)
        if (strchr(dst, src[i]) == NULL) {
            int l = strlen(dst);
            dst[l] = src[i];
            dst[l + 1] = '\0';
        }
}

void init_roles(void) {
    /* Derived from Section 3.1 (union of each role's users). */
    const char *sales[NFILES] = {"rw", "",    "rwx", "rw", "r", ""};
    const char *tech[NFILES]  = {"rx", "rwx", "",    "r",  "r", "r"};

    for (int f = 0; f < NFILES; f++) {
        strcpy(role_rights[SALES][f], sales[f]);
        strcpy(role_rights[TECH][f],  tech[f]);
        /* Manager inherits the union of the other roles. */
        role_rights[MANAGER][f][0] = '\0';
        add_rights(role_rights[MANAGER][f], sales[f]);
        add_rights(role_rights[MANAGER][f], tech[f]);
    }

    /* Default assignment: User1 manager, 2-3 sales, 4-5 technical. */
    user_role[0] = MANAGER;
    user_role[1] = SALES;  user_role[2] = SALES;
    user_role[3] = TECH;   user_role[4] = TECH;
}

/* Effective rights for a role on a file = role rights + public 'x'. */
void effective(int role, int f, char *out) {
    strcpy(out, role_rights[role][f]);
    if (strchr(out, 'x') == NULL) strcat(out, "x");
}

void print_roles(void) {
    printf("\nRole access matrix:\n");
    printf("            File1 File2 File3 File4 File5 File6\n");
    for (int r = 0; r < NROLES; r++) {
        printf("%-11s ", role_name[r]);
        for (int f = 0; f < NFILES; f++)
            printf("%-5s ", role_rights[r][f][0] ? role_rights[r][f] : "-");
        printf("\n");
    }
    printf("\nAssignments:\n");
    for (int u = 0; u < NUSERS; u++)
        printf("  User%d -> %s\n", u + 1, role_name[user_role[u]]);
}

/* Assign user u to a role; only one manager allowed. */
int assign_role(int u, int role) {
    if (role == MANAGER)
        for (int i = 0; i < NUSERS; i++)
            if (i != u && user_role[i] == MANAGER) {
                printf("Only one manager allowed (User%d is manager).\n", i + 1);
                return 0;
            }
    user_role[u] = role;
    printf("User%d is now %s\n", u + 1, role_name[role]);
    return 1;
}

/* Check access by the user's role, print grant/deny. */
void check_access(int u, int f, const char *req) {
    int role = user_role[u];
    char eff[8];
    effective(role, f, eff);
    int granted = 1;
    for (int i = 0; req[i]; i++)
        if (strchr(eff, req[i]) == NULL) { granted = 0; break; }

    if (granted)
        printf("Your '%s' access request to the file '%d' is granted\n", req, f + 1);
    else
        printf("You only have '%s' access rights to the file '%d'\n", eff, f + 1);
}

int main(void) {
    init_roles();
    int choice;
    for (;;) {
        printf("\n1=roles+assignments  2=assign role  3=request  4=quit\nChoice: ");
        if (scanf("%d", &choice) != 1 || choice == 4) break;

        if (choice == 1) print_roles();
        else if (choice == 2) {
            int u, r;
            printf("User (1-5): "); scanf("%d", &u);
            printf("Role (0=Sales 1=Technical 2=Manager): "); scanf("%d", &r);
            if (u < 1 || u > NUSERS || r < 0 || r >= NROLES) { printf("bad input\n"); continue; }
            assign_role(u - 1, r);
        }
        else if (choice == 3) {
            int u, f; char req[8];
            printf("User (1-5): "); scanf("%d", &u);
            printf("File (1-6): "); scanf("%d", &f);
            printf("Access requested: "); scanf("%7s", req);
            if (u < 1 || u > NUSERS || f < 1 || f > NFILES) { printf("bad input\n"); continue; }
            check_access(u - 1, f - 1, req);
        }
    }
    return 0;
}
