#ifndef PROJET_BGRS_BIBLIO_MAISON_H
#define PROJET_BGRS_BIBLIO_MAISON_H

#include <stddef.h> // Pour size_t
#include <time.h>   // Pour time_t
#include <stdint.h> // AJOUTER CECI pour uint32_t
struct Produit; 

// --- Outils Chaînes & Maths ---
size_t my_strlen(const char *str);
char my_toupper(char c);
int my_strcasecmp(const char *s1, const char *s2);
void my_strcpy(char *dest, const char *src);
void remove_newline(char *buffer);

// --- Outils Saisie ---
float saisir_float_securise(const char *invite, float min, float max);
long saisir_entier_securise(const char *invite, long min, long max); // Déplacé ici car générique
time_t saisir_date_peremption(const char *invite);
void sanitize_string(char *str);
int lire_input_safe(char *buffer, size_t taille);

// --- Outils Métier / Affichage ---
const char* recuperer_libelle_categorie(char cat);
const char* recuperer_libelle_peremption(time_t peremption);

// --- Gestion IDs ---
void reset_next_available_id(void);
uint32_t generate_unique_id(void);

// --- Manipulation Liste (Complexe) ---
// Note : head est de type struct Produit**
void ajouter_loot_interne(struct Produit **head, const char *nom, char categorie, int quantite, float prix, const char *desc, time_t peremption);
struct Produit *Produit_position(struct Produit *head, const char *nom);

#endif