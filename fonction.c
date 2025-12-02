#include "fonction.h"
#include <errno.h>
#include <limits.h>
#include <strings.h>
#include <ctype.h>

static uint32_t next_available_id = 1; // ID unique pour chaque produit meme si suppression par la suite

void reset_next_available_id(void) {
    next_available_id = 1;
}


// Sanctuaire des variables statiques


uint32_t generate_unique_id(void) {
    if (next_available_id == UINT32_MAX) {
        fprintf(stderr, "Alerte de sécurité : Dépassement de la capacité d'ID.\n");
        return 0;
    }
    return next_available_id++;
}

	// Fonction de saisie securiser

static float saisir_float_securise(const char *invite, float min, float max) {
    char buffer[1024];
    float valeur = 0.0f;
    char *endptr;
    int saisie_valide = 0;

    while (!saisie_valide) {
        printf("%s", invite);

        // 1. Lecture sécurisée
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            return min - 1.0f; // Erreur critique
        }

        // 2. Conversion
        errno = 0;
        valeur = strtof(buffer, &endptr);

        // 3. Vérifications (Erreurs, texte non numérique, restes)
        if (endptr == buffer || (*endptr != '\n' && *endptr != '\0') || errno == ERANGE) {
            printf("Erreur : Saisie invalide (format decimal attendu, ex: 12.50).\n");
            continue;
        }

        // 4. Plage
        if (valeur < min || valeur > max) {
            printf("Erreur : Hors plage (%.2f - %.2f).\n", min, max);
            continue;
        }

        saisie_valide = 1;
    }
    return valeur;
}
	//-----
// Fonction utilitaire pour traduire le code catégorie en texte lisible affin d'economiser de l'espace
static const char* recuperer_libelle_categorie(char cat) {
    switch (cat) {
        case 'P': return "Potions et Elixirs";
        case 'S': return "Pansements/Compresses";
        case 'M': return "Medicaments/Serums";
        case 'O': return "Outils medicaux";
        case 'C': return "Consommables divers";
        default: return "INCONNU";
    }
}


static void ajouter_loot_interne(Produit **head, const char *nom, char categorie,
                                 int quantite, float prix, const char *desc, int peremption) {
    if (!peremption) peremption=0;

    // 1. Allocations (Identique à avant)
    Produit *nouveau = (Produit *)malloc(sizeof(Produit));
    if (nouveau == NULL) return;

    nouveau->id = generate_unique_id();

// 3. Allocation et copie du NOM (Correction strcpy -> memcpy)
    if (nom != NULL) {
        size_t len_nom = strlen(nom); // On calcule la taille une seule fois
        nouveau->nom = (char *)malloc(len_nom + 1);
        if (nouveau->nom) {
            // memcpy est plus performant et accepté si la taille est connue
            memcpy(nouveau->nom, nom, len_nom + 1);
        } else {
             free(nouveau); return; // Gestion erreur alloc
        }
    } else {
        nouveau->nom = NULL;
    }

    // 4. Allocation et copie de la DESCRIPTION (Correction strcpy -> memcpy)
    if (desc != NULL) {
        size_t len_desc = strlen(desc);
        nouveau->description = (char *)malloc(len_desc + 1);
        if (nouveau->description) {
            memcpy(nouveau->description, desc, len_desc + 1);
        } else {
            if(nouveau->nom) free(nouveau->nom);
            free(nouveau); return;
        }
    } else {
        nouveau->description = NULL;
    }
    nouveau->categorie = categorie;
    nouveau->quantite = quantite;
    nouveau->prix_unitaire = prix;
    nouveau->date_peremption = peremption;

    // --- C'EST ICI QUE CA CHANGE (Insertion en Queue) ---

    // Comme c'est le dernier, son suivant est forcément NULL
    nouveau->next = NULL;

    if (*head == NULL) {
        // Cas 1 : La liste est vide, le nouveau devient la tête
        *head = nouveau;
    } else {
        // Cas 2 : La liste n'est pas vide, on doit trouver le dernier élément

        Produit *temp = *head;
        while (temp->next != NULL) {
            temp = temp->next; // On avance jusqu'au bout
        }
        // On accroche le nouveau à la fin
        temp->next = nouveau;
    }
}



static Produit *Produit_position(Produit *head, const char *nom) {
    Produit *courant = head;
    while (courant != NULL) {
        if (courant->nom && strcasecmp(courant->nom, nom) == 0)
            return courant;
        courant = courant->next;
    }
    return NULL;
}



////////---------------------------------------------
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

long saisir_entier_securise(const char *invite, long min, long max) {
    char buffer[1024];
    long valeur = 0;
    char *endptr;
    int saisie_valide = 0;

    while (!saisie_valide) {
        printf("%s", invite);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
            return min - 1;
        }
        errno = 0;
        valeur = strtol(buffer, &endptr, 10);

        if ((errno == ERANGE) || errno != 0 || endptr == buffer || (*endptr != '\n' && *endptr != '\0')) {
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

void afficher_inventaire(Produit *head) {
    Produit *courant = head;
    printf("\n=== INVENTAIRE BGRS ===\n");

    if (courant == NULL) {
        printf("L'inventaire est actuellement vide.\n");
        return;
    }

    // Tableau élargi pour accueillir les libellés longs
    printf("+------+----------------------------------+-----------------------+--------+-----------+\n");
    printf("| ID   | NOM                              | CATEGORIE             | QTE    | PRIX (€)  |\n");
    printf("+------+----------------------------------+-----------------------+--------+-----------+\n");

    while (courant != NULL) {
        // On récupère le texte complet grâce au char stocké
        const char *libelle_cat = recuperer_libelle_categorie(courant->categorie);

        printf("| %-4u | %-32s | %-21s | %-6d | %-9.2f |\n",
               courant->id,
               courant->nom ? courant->nom : "N/A",
               libelle_cat, // Affiche le texte complet (ex: "Potions...")
               courant->quantite,
               courant->prix_unitaire);

        courant = courant->next;
    }
    printf("+------+----------------------------------+-----------------------+--------+-----------+\n");
}





void start_loot(Produit **head) {
    printf("Chargement du loot de départ...\n");
    ajouter_loot_interne(head, "Gel Hydroalcoolique divers", 'C', 20, 5.0, "Elimine 99.99% des virus...", 0);
    ajouter_loot_interne(head, "Scalpel Photonique", 'O', 2, 120.0, "Instrument de precision...", 0);
    ajouter_loot_interne(head, "WD-40", 'C', 20, 10.0, "Restaure 100% PV equipement...", 0);
    ajouter_loot_interne(head, "Serum de Vitalite Beta", 'M', 5, 25.0, "Reactif experimental...", 0);
    ajouter_loot_interne(head, "Pansement Ecoprix", 'S', 342, 1.0, "Pansement basique...", 0);
    ajouter_loot_interne(head, "Duct tape", 'C', 20, 10.0, "Tout equipement brise redevient utilisable...", 0);
    ajouter_loot_interne(head, "Potion de Soin Ultime", 'P', 3, 300.0, "Restaure 100% PV...", 0);
    printf("Loot chargé !\n");
}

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

void ajouter_Produit(Produit **head) {
    char buffer_nom[65], buffer_desc[1025], buffer_cat[10];

    printf("\n=== SAISIE D'UN NOUVEAU PRODUIT ===\n");
    printf("Nom du produit (max 64) : ");
    if (fgets(buffer_nom, sizeof(buffer_nom), stdin) == NULL) return;
    buffer_nom[strcspn(buffer_nom, "\n")] = 0;

    if (strlen(buffer_nom) == 0) return;
    if (Produit_position(*head, buffer_nom) != NULL) {
        printf("Annulé : Le produit existe déja.\n");
        return;
    }

    // --- SELECTION DE LA CATEGORIE ---
    char categorie = '\0';
    int cat_valide = 0;
    while (!cat_valide) {
        printf("\nSelectionnez la categorie :\n");
        printf(" [P] Potions et Elixirs\n");
        printf(" [S] Pansements et Compresses\n");
        printf(" [M] Medicaments et Serums\n");
        printf(" [O] Outils medicaux\n");
        printf(" [C] Consommables divers\n");
        printf("Votre choix (lettre) : ");

        if (fgets(buffer_cat, sizeof(buffer_cat), stdin) != NULL) {
            // Convertir en majuscule pour être gentil avec l'utilisateur
            // (nécessite <ctype.h>, sinon on fait un check manuel simple)
			char c = toupper((unsigned char)buffer_cat[0]); // Convertir en majuscule de mainiere pplus robuste

            if (c == 'P' || c == 'S' || c == 'M' || c == 'O' || c == 'C') {
                categorie = c;
                cat_valide = 1;
            } else {
                printf("Erreur : Categorie invalide. Utilisez P, S, M, O ou C.\n");
            }
        }
    }

    int quantite = (int)saisir_entier_securise("Quantite : ", 0, 10000);
    float prix = saisir_float_securise("Prix unitaire : ", 0.0, 100000.0);

    printf("Description : ");
    if (fgets(buffer_desc, sizeof(buffer_desc), stdin) == NULL) return;
    buffer_desc[strcspn(buffer_desc, "\n")] = 0;

    // On passe bien le char 'categorie' validé
    ajouter_loot_interne(head, buffer_nom, categorie, quantite, prix, buffer_desc, 0);
    printf("--> Produit ajoute avec la categorie '%s' !\n", recuperer_libelle_categorie(categorie));
}

void rechercher_Produit(Produit **head){
    char buffer_nom[65];
    printf("\n=== RECHERCHE ===\nNom : ");
    if (fgets(buffer_nom, sizeof(buffer_nom), stdin) == NULL) return;
    buffer_nom[strcspn(buffer_nom, "\n")] = 0;

    Produit *recherche = Produit_position(*head, buffer_nom);
    if (recherche == NULL) {
        printf("Produit introuvable.\n");
        return;
    }

    printf("+------+----------------------------------+-----------+--------+-----------+\n");
    printf("| %-4u | %-32s | %-9c | %-6d | %-9.2f |\n",
           recherche->id, recherche->nom, recherche->categorie,
           recherche->quantite, recherche->prix_unitaire);
    printf("+------+----------------------------------+-----------+--------+-----------+\n");
}

void attendre_entree(void) {
    printf("\nAppuyez sur [ENTREE] pour continuer...");
    char buffer[100];
    fgets(buffer, sizeof(buffer), stdin);
}

void supprimer_Produit(Produit **head) {
    printf("\n=== SUPPRESSION D'UN PRODUIT ===\n");

    // 1. Vérification si liste vide
    if (*head == NULL) {
        printf("Erreur : L'inventaire est vide, rien à supprimer.\n");
        return;
    }
    afficher_inventaire(*head);
    // 2. Saisie sécurisée de l'ID cible
    // On utilise long pour matcher le retour de la fonction de saisie,
    // puis on castera en uint32_t.
    long id_cible = saisir_entier_securise("Entrez l'ID du produit à supprimer : ", 0, LONG_MAX);

    Produit *courant = *head;
    Produit *precedent = NULL;

    // 3. Recherche du produit dans la liste
    while (courant != NULL && courant->id != (uint32_t)id_cible) {
        precedent = courant;
        courant = courant->next;
    }

    // 4. Si le produit n'est pas trouvé
    if (courant == NULL) {
        printf("Echec : Aucun produit trouvé avec l'ID %ld.\n", id_cible);
        return;
    }

    // 5. Déchaînage (Modification des pointeurs)
    if (precedent == NULL) {
        // CAS 1 : On supprime le premier élément (la Tête)
        *head = courant->next; // La tête devient le 2ème élément
    } else {
        // CAS 2 : On supprime un élément au milieu ou à la fin
        precedent->next = courant->next; // On saute par-dessus l'élément à supprimer
    }

    // 6. Libération de la mémoire (CRITIQUE pour éviter les fuites)
    // On libère d'abord les champs dynamiques internes
    if (courant->nom != NULL) {
        free(courant->nom);
        courant->nom = NULL; // Bonne pratique défensive
    }
    if (courant->description != NULL) {
        free(courant->description);
        courant->description = NULL;
    }

    // Puis on libère le maillon lui-même
    free(courant);

    printf("--> Produit (ID %ld) supprimé proprement de l'inventaire.\n", id_cible);
}

void modifier_Produit(Produit **head) {
    printf("\n=== MODIFICATION D'UN PRODUIT ===\n");

    // 1. Vérification liste vide
    if (*head == NULL) {
        printf("Erreur : L'inventaire est vide.\n");
        return;
    }
    afficher_inventaire(*head);
    // 2. Recherche du produit par ID
    long id_cible = saisir_entier_securise("Entrez l'ID du produit à modifier : ", 0, LONG_MAX);

    Produit *courant = *head;
    while (courant != NULL && courant->id != (uint32_t)id_cible) {
        courant = courant->next;
    }

    if (courant == NULL) {
        printf("Erreur : Aucun produit trouvé avec l'ID %ld.\n", id_cible);
        return;
    }

    // 3. Affichage de l'état actuel pour confirmation
    printf("\nProduit sélectionné : %s (ID: %u)\n", courant->nom, courant->id);
    printf("1. Modifier le Nom\n");
    printf("2. Modifier la Description\n");
    printf("3. Modifier la Quantité\n");
    printf("4. Modifier le Prix\n");
    printf("5. Modifier la Catégorie\n");
    printf("6. Annuler\n");

    int choix = (int)saisir_entier_securise("Que voulez-vous modifier ? ", 1, 6);

    // Buffers pour les chaînes
    char buffer[1025];
    char *nouvelle_chaine = NULL;

    switch (choix) {
        case 1: // NOM
            printf("Nouveau nom (max 64) : ");
            if (fgets(buffer, 65, stdin) == NULL) return; // 64 + 1
            buffer[strcspn(buffer, "\n")] = 0; // Retirer \n

            if (strlen(buffer) == 0) {
                printf("Annulé : Le nom ne peut pas être vide.\n");
                return;
            }

            //On alloue d'abord
            nouvelle_chaine = (char *)malloc(strlen(buffer) + 1);
            if (nouvelle_chaine == NULL) {
                perror("Echec allocation mémoire modification");
                return; // On quitte sans avoir touché à l'ancien nom
            }

            // Si alloc OK, on copie
            memcpy(nouvelle_chaine, buffer, strlen(buffer) + 1);

            // Puis on libère l'ancien et on remplace
            free(courant->nom);
            courant->nom = nouvelle_chaine;
            printf("Nom modifié avec succès.\n");
            break;

        case 2: // DESCRIPTION
            printf("Nouvelle description (max 1024) : ");
            if (fgets(buffer, 1025, stdin) == NULL) return;
            buffer[strcspn(buffer, "\n")] = 0;

            // Gestion Atomique
            nouvelle_chaine = (char *)malloc(strlen(buffer) + 1);
            if (nouvelle_chaine == NULL) {
                perror("Echec allocation mémoire modification");
                return;
            }

            memcpy(nouvelle_chaine, buffer, strlen(buffer) + 1);

            if (courant->description) free(courant->description);
            courant->description = nouvelle_chaine;
            printf("Description modifiée avec succès.\n");
            break;

        case 3: // QUANTITE
            // On réutilise la validation existante
            courant->quantite = (int)saisir_entier_securise("Nouvelle quantité : ", 0, 10000);
            printf("Quantité mise à jour.\n");
            break;

        case 4: // PRIX
            courant->prix_unitaire = saisir_float_securise("Nouveau prix : ", 0.0, 100000.0);
            printf("Prix mis à jour.\n");
            break;

		case 5: // CATEGORIE
            printf("Nouvelle categorie :\n (P)otions, (S)oins, (M)edic, (O)utils, (C)onsommables\nChoix : ");
            if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
				char c = toupper((unsigned char)buffer[0]); // Convertir en majuscule de mainiere pplus robuste

                if (c == 'P' || c == 'S' || c == 'M' || c == 'O' || c == 'C') {
                    courant->categorie = c;
                    printf("Categorie mise a jour vers : %s\n", recuperer_libelle_categorie(c));
                } else {
                    printf("Erreur : Categorie invalide (Annule).\n");
                }
            }
            break;

        case 6:
            printf("Modification annulée.\n");
            break;
    }
}