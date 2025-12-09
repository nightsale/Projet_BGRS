#include "fonction.h"
#include <stdio.h>
#include <stdlib.h>

// --- FONCTIONS PUBLIQUES ---
/**
 * @brief Affiche le menu principal de l'application.
 */
void affichage_Menu(void){
    printf("\n=== Bureau de Gestion des Ressources de Soin (BGRS) ===\n");
    printf("1. Afficher l'inventaire complet\n");
    printf("2. Ajouter un produit\n");
    printf("3. Supprimer un produit\n");
    printf("4. Modifier un produit\n");
    printf("5. Rechercher un produit\n");
    printf("6. Sauvegarder l'inventaire\n");
    printf("7. Charger un inventaire\n");
    printf("8. Quitter\n");
}

/**
 * @brief Affiche l'inventaire complet sous forme de tableau formaté.
 * * Signale visuellement (en rouge) les produits périmés.
 * * Affiche la description sur une ligne dédiée pour chaque produit.
 * * @param head Tête de la liste chaînée.
 */
void afficher_inventaire(Produit *head) {
    Produit *courant = head;
    printf("\n=== INVENTAIRE BGRS ===\n");

    if (courant == NULL) {
        printf("L'inventaire est actuellement vide.\n");
        return;
    }

    // On définit une ligne de séparation standard pour le tableau
    const char *separateur = "+------+----------------------------------+-----------------------+--------+-----------+-------------+";

    printf("%s\n", separateur);
    printf("| ID   | NOM                              | CATEGORIE             | QTE    | PRIX (€)  | PEREMPTION  |\n");
    printf("%s\n", separateur);

    while (courant != NULL) {
        const char *libelle_cat = recuperer_libelle_categorie(courant->categorie);
        const char *libelle_peremption = recuperer_libelle_peremption(courant->date_peremption);

        // Vérification de la péremption pour la couleur
        int est_perime = (my_strcasecmp(libelle_peremption, "PERIME !") == 0);

        // 1. Affichage de la ligne principale (ID, Nom, etc.)
        if (est_perime) {
            printf("| %-4u | %-32s | %-21s | %-6d | %-9.2f | \033[31m%-11s\033[0m |\n",
                   courant->id,
                   courant->nom ? courant->nom : "N/A",
                   libelle_cat,
                   courant->quantite,
                   courant->prix_unitaire,
                   libelle_peremption
            );
        } else {
            printf("| %-4u | %-32s | %-21s | %-6d | %-9.2f | %-11s |\n",
                   courant->id,
                   courant->nom ? courant->nom : "N/A",
                   libelle_cat,
                   courant->quantite,
                   courant->prix_unitaire,
                   libelle_peremption
            );
        }

        // 2. Affichage de la description sur la ligne du dessous
        // On met un petit retrait pour faire propre
        if (courant->description && my_strlen(courant->description) > 0) {
            printf("| > Desc : %s\n", courant->description);
        } else {
            printf("| > Desc : (Aucune description)\n");
        }

        // 3. On ferme la case de ce produit avec un séparateur pour bien délimiter
        printf("%s\n", separateur);

        courant = courant->next;
    }
}

/**
 * @brief Initialise l'inventaire avec un jeu de données par défaut.
 * * @param head Pointeur vers la tête de la liste.
 */
void start_loot(Produit **head) {
    printf("Chargement du loot de départ...\n");
    time_t now = time(NULL);
    ajouter_loot_interne(head, "Gel Hydroalcoolique divers", 'C', 20, 5.0, "Elimine 99.99% virus", now + 3600*24*30);
    ajouter_loot_interne(head, "Scalpel Photonique", 'O', 2, 120.0, "Instrument de precision", 0);
    ajouter_loot_interne(head, "WD-40", 'C', 20, 10.0, "Restaure 100% PV equipement", 0);
    ajouter_loot_interne(head, "Serum de Vitalite Beta", 'M', 5, 25.0, "Reactif experimental", now + 3600*24*365);
    ajouter_loot_interne(head, "Pansement Ecoprix", 'S', 342, 1.0, "Pansement basique", 0);
    ajouter_loot_interne(head, "Duct tape", 'C', 20, 10.0, "Tout equipement brise...", 0);
    ajouter_loot_interne(head, "Potion de Soin Ultime", 'P', 3, 300.0, "Restaure 100% PV", now + 3600*24*7);
    printf("Loot chargé !\n");
}

/**
 * @brief Libère proprement toute la mémoire allouée pour la liste.
 * * Parcourt la liste et free() le nom, la description et la structure elle-même
 * pour chaque maillon. Met le pointeur de tête à NULL.
 * * @param head Pointeur vers la tête de la liste.
 */
void inventory_destroy(Produit **head){
    if (head == NULL || *head == NULL) return;
    Produit *courant = *head;
    Produit *next_node = NULL;
    while (courant != NULL) {
        next_node = courant->next;
        if (courant->nom) free(courant->nom);
        if (courant->description) free(courant->description);
        free(courant);
        courant = next_node;
    }
    *head = NULL;
}

/**
 * @brief Gère l'ajout interactif d'un nouveau produit par l'utilisateur.
 * * Effectue des saisies sécurisées, vérifie l'unicité du nom,
 * nettoie les entrées (sanitize) et alloue la mémoire nécessaire.
 * * @param head Pointeur vers la tête de la liste.
 */
void ajouter_Produit(Produit **head) {
    char buffer_nom[65], buffer_desc[1025], buffer_cat[10];

    printf("\n=== SAISIE D'UN NOUVEAU PRODUIT ===\n");

    // --- NOM ---
    printf("Nom du produit (max 64) : ");
    // Si la lecture échoue (trop long), on quitte la fonction pour éviter de créer n'importe quoi
    if (!lire_input_safe(buffer_nom, sizeof(buffer_nom))) return;
    sanitize_string(buffer_nom);

    if (my_strlen(buffer_nom) == 0) return;
    if (Produit_position(*head, buffer_nom) != NULL) {
        printf("Annulé : Le produit existe déja.\n");
        return;
    }

    // --- CATEGORIE ---
    char categorie = '\0';
    int cat_valide = 0;
    while (!cat_valide) {
        printf("\nSelectionnez la categorie [P, S, M, O, C] : ");
        // Utilisation sécurisée ici aussi (évite overflow si on tape 50 char)
        if (lire_input_safe(buffer_cat, sizeof(buffer_cat))) {
            char c = my_toupper(buffer_cat[0]);
            if (c == 'P' || c == 'S' || c == 'M' || c == 'O' || c == 'C') {
                categorie = c;
                cat_valide = 1;
            } else {
                printf("Erreur : Categorie invalide.\n");
            }
        }
    }

    // --- QUANTITE & PRIX (Utilisent déjà les fonctions sécurisées de biblio) ---
    int quantite = (int)saisir_entier_securise("Quantite : ", 0, 10000);
    float prix = saisir_float_securise("Prix unitaire : ", 0.0, 100000.0);

    // --- DESCRIPTION ---
    printf("Description : ");
    if (!lire_input_safe(buffer_desc, sizeof(buffer_desc))) {
        printf("Annulation de l'ajout (description invalide).\n");
        return;
    }
    sanitize_string(buffer_desc);

    // --- PEREMPTION ---
    time_t peremption_time = (time_t)-1;
    while (peremption_time == (time_t)-1) {
        peremption_time = saisir_date_peremption("Date de peremption (JJ/MM/AAAA)");
    }

    ajouter_loot_interne(head, buffer_nom, categorie, quantite, prix, buffer_desc, peremption_time);
    printf("--> Produit ajoute avec succes !\n");
}

/**
 * @brief Recherche et affiche un produit spécifique.
 * * Demande le nom à l'utilisateur et affiche les détails si trouvé.
 * * @param head Pointeur vers la tête de la liste.
 */
void rechercher_Produit(Produit **head){
    char buffer_nom[65];
    printf("\n=== RECHERCHE ===\nNom : ");

    if (!lire_input_safe(buffer_nom, sizeof(buffer_nom))) return;
    sanitize_string(buffer_nom);

    Produit *recherche = Produit_position(*head, buffer_nom);
    if (recherche == NULL) {
        printf("Produit introuvable.\n");
        return;
    }

    const char *libelle_peremption = recuperer_libelle_peremption(recherche->date_peremption);

    printf("| %-4u | %-32s | %-9c | %-6d | %-9.2f | %-11s |\n",
           recherche->id, recherche->nom, recherche->categorie,
           recherche->quantite, recherche->prix_unitaire, libelle_peremption);
    printf("+------+----------------------------------+-----------+--------+-----------+-------------+\n");

    // --- AJOUT DE L'AFFICHAGE DESCRIPTION ---
    printf("| Description :\n");
    // On peut ajouter une petite mise en forme ou juste le texte brut
    printf("| %s\n", recherche->description ? recherche->description : "Aucune description");
    printf("+--------------------------------------------------------------------------------------+\n");
}

/**
 * @brief Met le programme en pause jusqu'à l'appui sur Entrée.
 * * Vide le buffer stdin si nécessaire.
 */
void attendre_entree(void) {
    printf("\nAppuyez sur [ENTREE] pour continuer...");
    char buffer[100];
    fgets(buffer, sizeof(buffer), stdin);
}

/**
 * @brief Supprime un produit de la liste via son ID unique.
 * * Gère la reconnexion des maillons de la liste chaînée et libère la mémoire.
 * * @param head Pointeur vers la tête de la liste.
 */
void supprimer_Produit(Produit **head) {
    printf("\n=== SUPPRESSION D'UN PRODUIT ===\n");
    if (*head == NULL) {
        printf("Erreur : L'inventaire est vide.\n");
        return;
    }
    afficher_inventaire(*head);
    // 2147483647L est LONG_MAX sur 32bit standard
    long id_cible = saisir_entier_securise("Entrez l'ID a supprimer : ", 0, 2147483647L);

    Produit *courant = *head;
    Produit *precedent = NULL;

    while (courant != NULL && courant->id != (uint32_t)id_cible) {
        precedent = courant;
        courant = courant->next;
    }

    if (courant == NULL) {
        printf("Echec : ID %ld introuvable.\n", id_cible);
        return;
    }

    if (precedent == NULL) {
        *head = courant->next;
    } else {
        precedent->next = courant->next;
    }

    if (courant->nom) free(courant->nom);
    if (courant->description) free(courant->description);
    free(courant);

    printf("--> Produit supprime.\n");
}

/**
 * @brief Modifie un champ spécifique d'un produit existant.
 * * Permet de modifier le Nom, la Description, la Quantité, le Prix,
 * la Catégorie ou la Date de péremption.
 * Gère la réallocation mémoire si le nom ou la description changent.
 * * @param head Pointeur vers la tête de la liste.
 */
void modifier_Produit(Produit **head) {
    printf("\n=== MODIFICATION D'UN PRODUIT ===\n");
    if (*head == NULL) {
        printf("Erreur : L'inventaire est vide.\n");
        return;
    }
    afficher_inventaire(*head);
    long id_cible = saisir_entier_securise("Entrez l'ID a modifier : ", 0, 2147483647L);

    Produit *courant = *head;
    while (courant != NULL && courant->id != (uint32_t)id_cible) {
        courant = courant->next;
    }

    if (courant == NULL) {
        printf("Erreur : ID %ld introuvable.\n", id_cible);
        return;
    }

    printf("\nProduit : %s (ID: %u)\n", courant->nom, courant->id);
    printf("1. Nom\n2. Description\n3. Quantite\n4. Prix\n5. Categorie\n6. Péremption\n7. Annuler\n");

    int choix = (int)saisir_entier_securise("Choix : ", 1, 7);
    char buffer[1025];
    char *nouvelle_chaine = NULL;

switch (choix) {
        case 1: // NOM
            printf("Nouveau nom : ");
            if (!lire_input_safe(buffer, 65)) break; // On sort du case si erreur
            sanitize_string(buffer);
            if (my_strlen(buffer) == 0) break;

            nouvelle_chaine = (char *)malloc(my_strlen(buffer) + 1);
            if (!nouvelle_chaine) return;
            my_strcpy(nouvelle_chaine, buffer);

            free(courant->nom);
            courant->nom = nouvelle_chaine;
            printf("Nom modifie.\n");
            break;

        case 2: // DESCRIPTION
            printf("Nouvelle description : ");
            if (!lire_input_safe(buffer, 1025)) break;
            sanitize_string(buffer);

            nouvelle_chaine = (char *)malloc(my_strlen(buffer) + 1);
            if (!nouvelle_chaine) return;
            my_strcpy(nouvelle_chaine, buffer);

            if (courant->description) free(courant->description);
            courant->description = nouvelle_chaine;
            printf("Description modifiee.\n");
            break;

        case 3: // QUANTITE
            courant->quantite = (int)saisir_entier_securise("Nouvelle quantite : ", 0, 10000);
            printf("Quantite mise a jour.\n");
            break;

        case 4: // PRIX
            courant->prix_unitaire = saisir_float_securise("Nouveau prix : ", 0.0, 100000.0);
            printf("Prix mis a jour.\n");
            break;

		case 5: // CATEGORIE
            printf("Nouvelle categorie (P, S, M, O, C) : ");
            if (lire_input_safe(buffer, sizeof(buffer))) { // Check overflow
                char c = my_toupper(buffer[0]);
                if (c == 'P' || c == 'S' || c == 'M' || c == 'O' || c == 'C') {
                    courant->categorie = c;
                    printf("Categorie mise a jour.\n");
                } else {
                    printf("Categorie invalide.\n");
                }
            }
            break;
		case 6:
			printf("Nouvelle Date de peremption : ");
			time_t peremption_time = (time_t)-1;
    		while (peremption_time == (time_t)-1) {
        	peremption_time = saisir_date_peremption("Date de peremption (JJ/MM/AAAA)");
    		}
			courant->date_peremption = peremption_time;
			break;
        case 7: printf("Annule.\n"); break;
    }
}