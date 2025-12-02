#include "fonction.h"
#include <stdio.h>

#define VIGENERE_KEY "CYBERBOULETTEFOREVER"
#define CHECKSUM_FILE "inventaire.chk"
#define DATA_FILE "inventaire.save"

//Parte chiffrement et checksum
static void vigenere_encrypt(const char *input, const char *key, char *output) {
    int len = strlen(key);
    int i;
    for (i = 0; input[i] != '\0'; i++) {
        output[i] = ((input[i] - 32 + key[i % len] - 32) % 95) + 32;
    }
    output[i] = '\0';
}

static void vigenere_decrypt(const char *input, const char *key, char *output) {
    int len = strlen(key);
    int i;
    for (i = 0; input[i] != '\0'; i++) {
        int val = (input[i] - 32) - (key[i % len] - 32);
        if (val < 0) val += 95;
        output[i] = (val % 95) + 32;
    }
    output[i] = '\0';
}

/**
 * @brief Calcule un HMAC simplifié (Hash avec clé secrète).
 * L'attaquant ne peut pas générer ce checksum sans connaître la VIGENERE_KEY.
 */
static unsigned long calculer_checksum(const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) return 0;

    unsigned long hash = 5381;
    int c;
    // On hache d'abord la clé secrète.
    // L'état initial du hash dépendra donc de cette clé.
    const char *key = VIGENERE_KEY;
    for (int i = 0; key[i] != '\0'; i++) {
        hash = ((hash << 5) + hash) + key[i];
    }

    // On continue le hachage avec le contenu du fichier.
    while ((c = fgetc(f)) != EOF) {
        hash = ((hash << 5) + hash) + c;
    }

    fclose(f);
    return hash;
}


// partie sauvegarde et chargement
// --- SAUVEGARDE ---
void sauvegarder_Inventaire(Produit *head) {
    FILE *f = fopen(DATA_FILE, "w");
    if (f == NULL) {
        perror("ERREUR: Impossible de créer le fichier de sauvegarde");
        return;
    }

    Produit *courant = head;
    int compteur = 0;
    char temp_str[2048];
    char encrypted_str[2048];

    printf("\nSauvegarde sécurisée en cours...\n");

    while (courant != NULL) {
        // ID
        snprintf(temp_str, sizeof(temp_str), "%u", courant->id);
        vigenere_encrypt(temp_str, VIGENERE_KEY, encrypted_str);
        fprintf(f, "%s\t", encrypted_str); // Séparateur TAB

        // NOM
        vigenere_encrypt(courant->nom ? courant->nom : "Inconnu", VIGENERE_KEY, encrypted_str);
        fprintf(f, "%s\t", encrypted_str);

        // DESCRIPTION
        vigenere_encrypt(courant->description ? courant->description : "Vide", VIGENERE_KEY, encrypted_str);
        fprintf(f, "%s\t", encrypted_str);

        // QUANTITÉ
        snprintf(temp_str, sizeof(temp_str), "%d", courant->quantite);
        vigenere_encrypt(temp_str, VIGENERE_KEY, encrypted_str);
        fprintf(f, "%s\t", encrypted_str);

        // PRIX
        snprintf(temp_str, sizeof(temp_str), "%.2f", courant->prix_unitaire);
        vigenere_encrypt(temp_str, VIGENERE_KEY, encrypted_str);
        fprintf(f, "%s\t", encrypted_str);

        // CATÉGORIE
        snprintf(temp_str, sizeof(temp_str), "%c", courant->categorie);
        vigenere_encrypt(temp_str, VIGENERE_KEY, encrypted_str);
        fprintf(f, "%s\t", encrypted_str);

        // DATE
        snprintf(temp_str, sizeof(temp_str), "%ld", (long)courant->date_peremption);
        vigenere_encrypt(temp_str, VIGENERE_KEY, encrypted_str);
        fprintf(f, "%s\n", encrypted_str);

        courant = courant->next;
        compteur++;
    }
    fclose(f); // On ferme le fichier de données AVANT de calculer son checksum

    // --- ÉCRITURE DU CHECKSUM ---
    unsigned long check_val = calculer_checksum(DATA_FILE);
    FILE *f_chk = fopen(CHECKSUM_FILE, "w");
    if (f_chk) {
        fprintf(f_chk, "%lu", check_val);
        fclose(f_chk);
        printf("Intégrité : Checksum calculé et sauvegardé (%lu).\n", check_val);
    } else {
        perror("Attention : Impossible de sauvegarder le checksum");
    }

    printf("Succès : %d produits exportés.\n", compteur);
}

// --- CHARGEMENT ---
void charger_Inventaire(Produit **head){
    // 1. VERIFICATION INTEGRITE
    FILE *f_chk = fopen(CHECKSUM_FILE, "r");

    // Si le fichier de checksum existe, on DOIT le vérifier
    if (f_chk) {
        unsigned long stored_sum = 0;
        unsigned long current_sum = 0;
        char buffer_chk[64];

        if (fgets(buffer_chk, sizeof(buffer_chk), f_chk) != NULL) {
            // Lecture
            stored_sum = strtoul(buffer_chk, NULL, 10);

            // Calcul en direct
            current_sum = calculer_checksum(DATA_FILE);

            // --- Zone de debug ---
            //printf("\n[DEBUG] Checksum stocké (fichier .chk) : %lu\n", stored_sum);
            //printf("[DEBUG] Checksum calculé (fichier .save): %lu\n", current_sum);

            if (current_sum == 0) {
                 printf("ERREUR CRITIQUE : Impossible de lire 'inventaire.save' pour vérification.\n");
                 fclose(f_chk);
                 return;
            }

            if (stored_sum != current_sum) {
                printf("\n=========================================\n");
                printf(" ALERTE SÉCURITÉ : INTÉGRITÉ COMPROMISE \n");
                printf("=========================================\n");
                printf("Le fichier a été modifié manuellement !\n");
                printf("Chargement annulé.\n");
                fclose(f_chk);
                return; // on quitte
            } else {
                printf("Verif Intégrité OK.\n");
            }
        }
        fclose(f_chk);
    } else {
        printf("Note: Pas de fichier .chk, chargement sans sécurité.\n");
    }

    // 2. CHARGEMENT
    if (*head != NULL) {
        inventory_destroy(head);//on supprime le contenu actuel
    }

    reset_next_available_id();

    FILE *f = fopen(DATA_FILE, "r"); // on ouvre par secu apres avois verifier de l'auth du fichier
    if (!f) {
        printf("Aucun fichier de sauvegarde trouvé.\n");
        return;
    }

    char line_buffer[4096];
    char decrypted_buffer[2048];
    int compteur = 0;
    Produit *queue = NULL;

    printf("Chargement...\n");

    while (fgets(line_buffer, sizeof(line_buffer), f)) {
        line_buffer[strcspn(line_buffer, "\n")] = 0;
        if (strlen(line_buffer) < 5) continue;

        Produit *nouveau = (Produit *)malloc(sizeof(Produit));
        if (!nouveau) { fclose(f); return; }
        memset(nouveau, 0, sizeof(Produit));

        nouveau->next = NULL;

        // Lecture avec TABULATION \t
        char *token = strtok(line_buffer, "\t"); //acceptable car verif du fichier
        if (token) nouveau->id = generate_unique_id();

        token = strtok(NULL, "\t");
        if (token) {
            vigenere_decrypt(token, VIGENERE_KEY, decrypted_buffer);
            nouveau->nom = (char *)malloc(strlen(decrypted_buffer) + 1);
            if (nouveau->nom) strcpy(nouveau->nom, decrypted_buffer);
        }

        token = strtok(NULL, "\t");
        if (token) {
             vigenere_decrypt(token, VIGENERE_KEY, decrypted_buffer);
             nouveau->description = (char *)malloc(strlen(decrypted_buffer) + 1);
             if (nouveau->description) strcpy(nouveau->description, decrypted_buffer);
        }

        token = strtok(NULL, "\t");
        if (token) {
             vigenere_decrypt(token, VIGENERE_KEY, decrypted_buffer);
             nouveau->quantite = atoi(decrypted_buffer);
        }

        token = strtok(NULL, "\t");
        if (token) {
             vigenere_decrypt(token, VIGENERE_KEY, decrypted_buffer);
             nouveau->prix_unitaire = strtof(decrypted_buffer, NULL);
        }

        token = strtok(NULL, "\t");
        if (token) {
             vigenere_decrypt(token, VIGENERE_KEY, decrypted_buffer);
             nouveau->categorie = decrypted_buffer[0];
        }

        token = strtok(NULL, "\t");
        if (token) {
             vigenere_decrypt(token, VIGENERE_KEY, decrypted_buffer);
             nouveau->date_peremption = (time_t)strtol(decrypted_buffer, NULL, 10);
        }

        if (*head == NULL) {
            *head = nouveau;
            queue = nouveau;
        } else {
            queue->next = nouveau;
            queue = nouveau;
        }
        compteur++;
    }
    fclose(f);
    printf("Succès : %d produits chargés.\n", compteur);
}