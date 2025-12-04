#ifndef APPLICATION_BGRS_FONCTION_H
#define APPLICATION_BGRS_FONCTION_H

#include <stdint.h>
#include <time.h>
// On inclut biblio pour avoir accès aux outils partout
#include "biblio_Maison.h"

// Définition de la structure Produit
typedef struct Produit {
    uint32_t id;
    char *nom;
    char *description;
    int quantite;
    float prix_unitaire;
    char categorie;
    time_t date_peremption;
    struct Produit *next;
} Produit;

// Fonctions Métier pures (Haut niveau)
void affichage_Menu(void);
void afficher_inventaire(Produit *head);
void inventory_destroy(Produit **head);
void ajouter_Produit(Produit **head);
void supprimer_Produit(Produit **head);
void modifier_Produit(Produit **head);
void start_loot(Produit **head);
void rechercher_Produit(Produit **head);
void attendre_entree(void);

// Fonctions Storage
void sauvegarder_Inventaire(Produit *head);
void charger_Inventaire(Produit **head);

#endif