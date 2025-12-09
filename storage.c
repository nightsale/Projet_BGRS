#include "fonction.h" // Inclut biblio_Maison.h
#include <stdio.h>
#include <stdlib.h> // strtoul, etc.

#include <string.h> // AJOUTER CECI pour strtok, strlen, memset

#define VIGENERE_KEY "CYBERBOULETTEFOREVER"
#define CHECKSUM_FILE "inventaire.chk"
#define DATA_FILE "inventaire.save"

//Partie chiffrement et checksum
/**
 * @brief Chiffre une chaîne de caractères avec l'algorithme de Vigenère.
 * * @param input Chaîne en clair.
 * @param key Clé de chiffrement.
 * @param output Buffer de sortie (doit être alloué).
 * @note Effectue des casts explicites pour éviter les warnings de conversion.
 */
static void vigenere_encrypt(const char *input, const char *key, char *output) {
    int len = (int)my_strlen(key); // Cast explicite size_t -> int
    int i;
    for (i = 0; input[i] != '\0'; i++) {
        // Cast explicite du résultat final en (char)
        output[i] = (char)(((input[i] - 32 + key[i % len] - 32) % 95) + 32);
    }
    output[i] = '\0';
}

/**
 * @brief Déchiffre une chaîne de caractères chiffrée par Vigenère.
 * * @param input Chaîne chiffrée.
 * @param key Clé de déchiffrement.
 * @param output Buffer de sortie.
 */
static void vigenere_decrypt(const char *input, const char *key, char *output, size_t max_len) {
    int len = (int)my_strlen(key); // Cast explicite size_t -> int
    int i;
    for (i = 0; input[i] != '\0' && i < (int)max_len - 1; i++) {
        int val = (input[i] - 32) - (key[i % len] - 32);
        if (val < 0) val += 95;
        // Cast explicite en (char)
        output[i] = (char)((val % 95) + 32);
    }
    output[i] = '\0';
}

/**
 * @brief Calcule le Checksum (hash) d'un fichier pour vérifier son intégrité.
 * * Utilise l'algorithme DJB2 modifié, mélangé avec la clé Vigenère pour plus de sécurité.
 * * @param filename Nom du fichier à analyser.
 * @return unsigned long Le hash calculé.
 */
static unsigned long calculer_checksum(const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) return 0;

    unsigned long hash = 5381;
    int c;
    const char *key = VIGENERE_KEY;

    // cast unsigned char
    for (int i = 0; key[i] != '\0'; i++) {
        hash = ((hash << 5) + hash) + (unsigned char)key[i];
    }

    // cast unsigned char
    while ((c = fgetc(f)) != EOF) {
        hash = ((hash << 5) + hash) + (unsigned char)c;
    }
    fclose(f);
    return hash;
}

/**
 * @brief Sauvegarde l'intégralité de la liste chaînée dans un fichier.
 * * Applique le chiffrement Vigenère sur chaque champ sensible avant écriture.
 * Calcule et sauvegarde ensuite le checksum du fichier généré.
 * * @param head Tête de la liste à sauvegarder.
 */
void sauvegarder_Inventaire(Produit *head) {
    FILE *f = fopen(DATA_FILE, "w");
    if (f == NULL) {
        perror("ERREUR");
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
        fprintf(f, "%s\t", encrypted_str);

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
    fclose(f);

    unsigned long check_val = calculer_checksum(DATA_FILE);
    FILE *f_chk = fopen(CHECKSUM_FILE, "w");
    if (f_chk) {
        fprintf(f_chk, "%lu", check_val);
        fclose(f_chk);
        printf("Intégrité : Checksum calculé et sauvegardé.\n");
    }

    printf("Succès : %d produits exportés.\n", compteur);
}

/**
 * @brief Charge l'inventaire depuis le fichier de sauvegarde.
 * * Vérifie d'abord l'intégrité du fichier via le checksum.
 * Si intègre : détruit la liste actuelle, lit le fichier, déchiffre les champs
 * et reconstruit la liste chaînée en mémoire.
 * * @param head Pointeur vers la tête de la liste (sera modifié).
 */
void charger_Inventaire(Produit **head){
    FILE *f_chk = fopen(CHECKSUM_FILE, "r");
    if (f_chk) {
        unsigned long stored_sum = 0;
        unsigned long current_sum = 0;
        char buffer_chk[64];

        if (fgets(buffer_chk, sizeof(buffer_chk), f_chk) != NULL) {
            stored_sum = strtoul(buffer_chk, NULL, 10);
            current_sum = calculer_checksum(DATA_FILE);

            if (current_sum != 0 && stored_sum != current_sum) {
                printf("\nALERTE SÉCURITÉ : INTÉGRITÉ COMPROMISE\n");
                fclose(f_chk);
                return;
            } else {
                printf("Verif Intégrité OK.\n");
            }
        }
        fclose(f_chk);
    }

    if (*head != NULL) {
        inventory_destroy(head);
    }

    reset_next_available_id();

    FILE *f = fopen(DATA_FILE, "r");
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
        if (my_strlen(line_buffer) < 5) continue;

        Produit *nouveau = (Produit *)malloc(sizeof(Produit));
        if (!nouveau) { fclose(f); return; }
        memset(nouveau, 0, sizeof(Produit));
        nouveau->next = NULL;

        char *token = strtok(line_buffer, "\t");
        if (token) nouveau->id = generate_unique_id();

        token = strtok(NULL, "\t");
        if (token) {
            vigenere_decrypt(token, VIGENERE_KEY, decrypted_buffer, sizeof(decrypted_buffer));
            nouveau->nom = (char *)malloc(my_strlen(decrypted_buffer) + 1);
            if (nouveau->nom) my_strcpy(nouveau->nom, decrypted_buffer);
        }

        token = strtok(NULL, "\t");
        if (token) {
            vigenere_decrypt(token, VIGENERE_KEY, decrypted_buffer, sizeof(decrypted_buffer));
             nouveau->description = (char *)malloc(my_strlen(decrypted_buffer) + 1);
             if (nouveau->description) my_strcpy(nouveau->description, decrypted_buffer);
        }

        token = strtok(NULL, "\t");
        if (token) {
            vigenere_decrypt(token, VIGENERE_KEY, decrypted_buffer, sizeof(decrypted_buffer));
             nouveau->quantite = atoi(decrypted_buffer);
        }

        token = strtok(NULL, "\t");
        if (token) {
            vigenere_decrypt(token, VIGENERE_KEY, decrypted_buffer, sizeof(decrypted_buffer));
             nouveau->prix_unitaire = strtof(decrypted_buffer, NULL);
        }

        token = strtok(NULL, "\t");
        if (token) {
            vigenere_decrypt(token, VIGENERE_KEY, decrypted_buffer, sizeof(decrypted_buffer));
             nouveau->categorie = decrypted_buffer[0];
        }

        token = strtok(NULL, "\t");
        if (token) {
            vigenere_decrypt(token, VIGENERE_KEY, decrypted_buffer, sizeof(decrypted_buffer));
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