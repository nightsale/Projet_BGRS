#include "biblio_Maison.h"
#include "fonction.h" // INDISPENSABLE pour connaître le contenu de 'struct Produit'
#include <stdio.h>    // Pour printf, fgets
#include <stdlib.h>   // Pour malloc, free, strtof
#include <time.h>     // Pour time_t, difftime

// --- GESTION ID ---
#define MY_UINT32_MAX 4294967295U // On met un maximum de 2^32-1

static uint32_t next_available_id = 1;

/**
 * @brief Réinitialise le compteur d'ID global.
 * * Cette fonction est utilisée lors du chargement d'un nouvel inventaire
 * pour éviter les conflits ou les sauts injustifiés dans la numérotation.
 */
void reset_next_available_id(void) {
    next_available_id = 1;
}

/**
 * @brief Génère un identifiant unique pour un produit.
 * * @return uint32_t Le nouvel ID généré.
 * @note Vérifie si le maximum (MY_UINT32_MAX) est atteint pour éviter l'overflow.
 */
uint32_t generate_unique_id(void) {
    if (next_available_id == MY_UINT32_MAX) {
        fprintf(stderr, "Alerte : ID max atteint.\n");
        return 0;
    }
    return next_available_id++;
}

// --- OUTILS MAISON ---

/**
 * @brief Calcule la longueur d'une chaîne de caractères (implémentation maison).
 * * @param str La chaîne à analyser.
 * @return size_t Le nombre de caractères avant le '\0'.
 */
size_t my_strlen(const char *str) {
    size_t len = 0;
    while (str[len] != '\0') len++;
    return len;
}

/**
 * @brief Convertit un caractère en majuscule.
 * * @param c Le caractère à convertir.
 * @return char Le caractère en majuscule ou inchangé s'il n'est pas une lettre.
 */
char my_toupper(char c) {
    if (c >= 'a' && c <= 'z') return c - 32;
    return c;
}

/**
 * @brief Compare deux chaînes sans tenir compte de la casse (Case Insensitive).
 * * @param s1 Première chaîne.
 * @param s2 Deuxième chaîne.
 * @return int 0 si égales, <0 si s1 < s2, >0 si s1 > s2.
 */
int my_strcasecmp(const char *s1, const char *s2) {
    while (*s1 && *s2) {
        char c1 = my_toupper(*s1);
        char c2 = my_toupper(*s2);
        if (c1 != c2) return c1 - c2;
        s1++; s2++;
    }
    return my_toupper(*s1) - my_toupper(*s2);
}

/**
 * @brief Copie une chaîne source vers une destination (implémentation maison).
 * * @param dest Buffer de destination (doit être assez grand).
 * @param src Chaîne source.
 * @warning Ne vérifie pas la taille du buffer destination (délégué à l'appelant).
 */
void my_strcpy(char *dest, const char *src) {
    int i = 0;
    while (src[i] != '\0') {
        dest[i] = src[i];
        i++;
    }
    dest[i] = '\0';
}


/**
 * @brief Supprime le caractère de saut de ligne '\n' à la fin d'une chaîne.
 * * Utile après l'utilisation de fgets() qui conserve le retour chariot.
 * @param buffer La chaîne à modifier.
 */
void remove_newline(char *buffer) {
    for (int i = 0; buffer[i] != '\0'; i++) {
        if (buffer[i] == '\n') {
            buffer[i] = '\0';
            break;
        }
    }
}

// --- SAISIES ---
/**
 * @brief Lit une chaîne de manière sécurisée (Anti-débordement).
 * * Vérifie la taille, vide le buffer stdin si dépassement, et supprime le \n.
 * * @param buffer Le tableau de char destination.
 * @param taille La taille du tableau (sizeof(buffer)).
 * @return int 1 si succès, 0 si erreur (vide ou trop long).
 */
int lire_input_safe(char *buffer, size_t taille) {
    if (fgets(buffer, (int)taille, stdin) == NULL) return 0;

    size_t len = my_strlen(buffer);

    // Détection débordement : si le buffer est plein et ne finit pas par \n
    if (len == taille - 1 && buffer[len - 1] != '\n') {
        // On vide le tampon d'entrée
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
        printf("\033[31m/!\\ Erreur : Saisie trop longue (limite : %lu caracteres).\033[0m\n", (unsigned long)taille - 1);
        return 0; // Échec
    }

    remove_newline(buffer);
    return 1; // Succès
}
/**
 * @brief Demande une saisie flottante sécurisée à l'utilisateur.
 * * Boucle tant que la saisie n'est pas un nombre valide compris entre min et max.
 * Utilise strtof pour la conversion sécurisée.
 * * @param invite Message à afficher à l'utilisateur.
 * @param min Valeur minimale acceptée.
 * @param max Valeur maximale acceptée.
 * @return float La valeur validée.
 */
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

/**
 * @brief Demande une saisie entière sécurisée à l'utilisateur.
 * * Boucle tant que la saisie n'est pas un entier valide compris entre min et max.
 * Utilise strtol pour la conversion et la détection d'erreurs.
 * * @param invite Message à afficher.
 * @param min Valeur minimale (long).
 * @param max Valeur maximale (long).
 * @return long La valeur validée.
 */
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

/**
 * @brief Demande la saisie d'une date et la convertit en time_t.
 * * Attend un format JJ/MM/AAAA. Vérifie la validité calendaire (mois < 13, etc.).
 * * @param invite Message à afficher.
 * @return time_t Le timestamp de la date, ou 0 si vide/invalide.
 */
time_t saisir_date_peremption(const char *invite) {
    char buffer[64];
    struct tm tm_struct = {0};
    int jour, mois, annee;

    printf("%s (Laissez vide pour N/A) : ", invite);
	if (!lire_input_safe(buffer, sizeof(buffer))) {
        // Si overflow ou erreur, on renvoie erreur pour forcer la resaisie
        return (time_t)-1;
    }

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
/**
 * @brief Renvoie le libellé complet correspondant au code catégorie.
 * * @param cat Le caractère représentant la catégorie ('P', 'S', etc.).
 * @return const char* Une chaîne statique décrivant la catégorie.
 */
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

/**
 * @brief Formate l'affichage de la date de péremption ou calcule le temps restant.
 * * @param peremption Le timestamp de péremption.
 * @return const char* Chaîne statique ("X jours", "PERIME !" ou "N/A").
 */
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

/**
 * @brief Fonction interne pour ajouter un produit directement (utilisé pour le loot/chargement).
 * * Alloue dynamiquement les champs nom et description.
 * * @param head Pointeur vers la tête de la liste.
 * @param nom Nom du produit.
 * @param categorie Code catégorie.
 * @param quantite Quantité initiale.
 * @param prix Prix unitaire.
 * @param desc Description du produit.
 * @param peremption Date de péremption (time_t).
 */
void ajouter_loot_interne(Produit **head, const char *nom, char categorie,
                          int quantite, float prix, const char *desc, time_t peremption) {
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

/**
 * @brief Recherche un produit dans la liste par son nom.
 * * @param head Tête de la liste.
 * @param nom Nom recherché (insensible à la casse).
 * @return Produit* Pointeur vers le produit trouvé ou NULL.
 */
Produit *Produit_position(Produit *head, const char *nom) {
    Produit *courant = head;
    while (courant != NULL) {
        if (courant->nom && my_strcasecmp(courant->nom, nom) == 0)
            return courant;
        courant = courant->next;
    }
    return NULL;
}

/**
 * @brief Assainit une chaîne de caractères pour la sécurité.
 * * Remplace les tabulations (\t) par des espaces pour ne pas corrompre le fichier CSV de sauvegarde.
 * Remplace également les retours chariots (\r) et gère les caractères non imprimables.
 * * @param str La chaîne à nettoyer (modifiée en place).
 */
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