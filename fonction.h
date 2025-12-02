#ifndef APPLICATION_BGRS_FONCTION_H
#define APPLICATION_BGRS_FONCTION_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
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

// Les fonctions doivent recevoir la liste en paramètre
uint32_t generate_unique_id(void);
void affichage_Menu(void);
void afficher_inventaire(Produit *head);
void inventory_destroy(Produit **head);
void ajouter_Produit(Produit **head);
void supprimer_Produit(Produit **head);
void modifier_Produit(Produit **head);
void start_loot(Produit **head);
long saisir_entier_securise(const char *invite, long min, long max);
void rechercher_Produit(Produit **head);
void attendre_entree(void);
//fonction storage
void reset_next_available_id(void);
void sauvegarder_Inventaire(Produit *head);
void charger_Inventaire(Produit **head);
#endif