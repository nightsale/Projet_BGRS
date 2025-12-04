#include "biblio_Maison.h"
#include "fonction.h" // INDISPENSABLE pour connaître le contenu de 'struct Produit'
#include <stdio.h>    // Pour printf, fgets
#include <stdlib.h>   // Pour malloc, free, strtof
#include <time.h>     // Pour time_t, difftime

// --- GESTION ID (Déplacé ici) ---
#define MY_UINT32_MAX 4294967295U
static uint32_t next_available_id = 1;

void reset_next_available_id(void) {
    next_available_id = 1;
}

uint32_t generate_unique_id(void) {
    if (next_available_id == MY_UINT32_MAX) {
        fprintf(stderr, "Alerte : ID max atteint.\n");
        return 0;
    }
    return next_available_id++;
}

// --- OUTILS MAISON ---

size_t my_strlen(const char *str) {
    size_t len = 0;
    while (str[len] != '\0') len++;
    return len;
}

char my_toupper(char c) {
    if (c >= 'a' && c <= 'z') return c - 32;
    return c;
}

int my_strcasecmp(const char *s1, const char *s2) {
    while (*s1 && *s2) {
        char c1 = my_toupper(*s1);
        char c2 = my_toupper(*s2);
        if (c1 != c2) return c1 - c2;
        s1++; s2++;
    }
    return my_toupper(*s1) - my_toupper(*s2);
}

void my_strcpy(char *dest, const char *src) {
    int i = 0;
    while (src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}

void remove_newline(char *buffer) {
    for (int i = 0; buffer[i] != '\0'; i++) {
        if (buffer[i] == '\n') {
            buffer[i] = '\0';
            break;
        }
    }
}

// --- SAISIES ---

float saisir_float_securise(const char *invite, float min, float max) {
    char buffer[1024];
    float valeur = 0.0f;
    char *endptr;
    int saisie_valide = 0;

    while (!saisie_valide) {
        printf("%s", invite);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) return min - 1.0f;
        valeur = strtof(buffer, &endptr);
        if (endptr == buffer || (*endptr != '\n' && *endptr != '\0')) {
            printf("Erreur : Format decimal attendu.\n");
            continue;
        }
        if (valeur < min || valeur > max) {
            printf("Erreur : Hors plage.\n");
            continue;
        }
        saisie_valide = 1;
    }
    return valeur;
}

long saisir_entier_securise(const char *invite, long min, long max) {
    char buffer[1024];
    long valeur = 0;
    char *endptr;
    int saisie_valide = 0;

    while (!saisie_valide) {
        printf("%s", invite);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) return min - 1;
        valeur = strtol(buffer, &endptr, 10);
        if (endptr == buffer || (*endptr != '\n' && *endptr != '\0')) {
            printf("Erreur : Saisie invalide.\n");
            continue;
        }
        if (valeur < min || valeur > max) {
            printf("Erreur : Hors plage.\n");
            continue;
        }
        saisie_valide = 1;
    }
    return valeur;
}

time_t saisir_date_peremption(const char *invite) {
    char buffer[64];
    struct tm tm_struct = {0};
    int jour, mois, annee;

    printf("%s (Laissez vide pour N/A) : ", invite);
    if (fgets(buffer, sizeof(buffer), stdin) == NULL) return 0;
    remove_newline(buffer);

    if (my_strlen(buffer) == 0) return 0;

    if (sscanf(buffer, "%d/%d/%d", &jour, &mois, &annee) != 3) {
        printf("Erreur : Format invalide (JJ/MM/AAAA).\n");
        return (time_t)-1;
    }
    if (jour < 1 || jour > 31 || mois < 1 || mois > 12 || annee < 1900) {
        printf("Erreur : Date incoherente.\n");
        return (time_t)-1;
    }
    tm_struct.tm_mday = jour;
    tm_struct.tm_mon  = mois - 1;
    tm_struct.tm_year = annee - 1900;
    tm_struct.tm_hour = 12;
    tm_struct.tm_isdst = -1;
    return mktime(&tm_struct);
}

// --- UTILITAIRES ---

const char* recuperer_libelle_categorie(char cat) {
    switch (cat) {
        case 'P': return "Potions et Elixirs";
        case 'S': return "Pansements/Compresses";
        case 'M': return "Medicaments/Serums";
        case 'O': return "Outils medicaux";
        case 'C': return "Consommables divers";
        default: return "INCONNU";
    }
}

const char* recuperer_libelle_peremption(time_t peremption) {
    static char str[30];
    if (peremption == 0) return "N/A";
    time_t now = time(NULL);
    double seconds_left = difftime(peremption, now);
    if (seconds_left <= 0) return "PERIME !";
    long days_left = (long)(seconds_left / 86400.0);
    if (days_left < 1) snprintf(str, sizeof(str), "< 1 jour");
    else snprintf(str, sizeof(str), "%ld jours", days_left);
    return str;
}

// --- GESTION LISTE ---

void ajouter_loot_interne(Produit **head, const char *nom, char categorie,
                                 int quantite, float prix, const char *desc, int peremption) {
    if (!peremption) peremption=0;

    Produit *nouveau = (Produit *)malloc(sizeof(Produit));
    if (nouveau == NULL) return;

    nouveau->id = generate_unique_id(); // Utilise la fonction locale à biblio.c

    if (nom != NULL) {
        size_t len = my_strlen(nom);
        nouveau->nom = (char *)malloc(len + 1);
        if (nouveau->nom) my_strcpy(nouveau->nom, nom);
        else { free(nouveau); return; }
    } else nouveau->nom = NULL;

    if (desc != NULL) {
        size_t len = my_strlen(desc);
        nouveau->description = (char *)malloc(len + 1);
        if (nouveau->description) my_strcpy(nouveau->description, desc);
        else {
            if(nouveau->nom) free(nouveau->nom);
            free(nouveau); return;
        }
    } else nouveau->description = NULL;

    nouveau->categorie = categorie;
    nouveau->quantite = quantite;
    nouveau->prix_unitaire = prix;
    nouveau->date_peremption = peremption;
    nouveau->next = NULL;

    if (*head == NULL) {
        *head = nouveau;
    } else {
        Produit *temp = *head;
        while (temp->next != NULL) temp = temp->next;
        temp->next = nouveau;
    }
}

Produit *Produit_position(Produit *head, const char *nom) {
    Produit *courant = head;
    while (courant != NULL) {
        if (courant->nom && my_strcasecmp(courant->nom, nom) == 0)
            return courant;
        courant = courant->next;
    }
    return NULL;
}


void sanitize_string(char *str) { // <-- C'est le bon nom
    if (!str) return;
    for (int i = 0; str[i] != '\0'; i++) {
        // Remplace les tabulations (casse le CSV) et les retours chariots
        if (str[i] == '\t' || str[i] == '\r') {
            str[i] = ' ';
        }
        // Optionnel : empêcher les caractères non imprimables
        if (str[i] < 32 && str[i] != '\0') {
            str[i] = '?';
        }
    }
}