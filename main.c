#include "fonction.h"
#include <signal.h> //!< Nécessaire pour gérer les signaux
#include <stdlib.h> //!< Pour exit()
#include <stdio.h>  //!< AJOUTER CECI pour printf

static Produit **ptr_sauvegarde_inventaire = NULL;
//!<handler pour la gestion de l'interruption

/**
 * @brief Gestionnaire de signal pour l'arrêt d'urgence (SIGINT / Ctrl+C).
 * * Intercepte l'interruption pour libérer proprement la mémoire avant de quitter,
 * évitant ainsi les fuites de mémoire (Memory Leaks) même en cas de fermeture brutale.
 * * @param sig Numéro du signal reçu.
 */
void gestion_arret_urgence(int sig) {
    (void)sig; //!< Pour éviter le warning "unused variable"

    printf("\n\n!!! Ctrl+C détectée!!!\n");
    printf("Nettoyage de la mémoire...\n");

    //!< Si le pointeur global a été connecté, on nettoie
    if (ptr_sauvegarde_inventaire != NULL && *ptr_sauvegarde_inventaire != NULL) {
        inventory_destroy(ptr_sauvegarde_inventaire);
        printf("Mémoire libérée avec succès.\n");
    } else {
        printf("Rien à libérer ou inventaire vide.\n");
    }

    printf("Fermeture du BGRS. Au revoir.\n");

    //!< On quitte proprement (0 indique que le nettoyage s'est bien passé)
    exit(0);
}
int main(void) {
    //!< Variable locale principale (comme avant)
    Produit *inventaire = NULL;

    //!< --- MISE EN PLACE DE LA SÉCURITÉ ---
    //!< 1. On connecte le pointeur global à l'adresse de notre variable locale
    ptr_sauvegarde_inventaire = &inventaire;

    //!< 2. On configure l'interception du signal SIGINT (Ctrl+C)
    signal(SIGINT, gestion_arret_urgence);


    //!< --- DÉBUT DU PROGRAMME NORMAL ---
    printf("Bienvenue dans le Bureau de Gestion des Ressources de Soin (BGRS) !\n");

    //!< Chargement initial (Loot de départ)
    start_loot(&inventaire);

    int choix = 0;
    do {
        affichage_Menu();

        //!< Si l'utilisateur fait Ctrl+C pendant la saisie, 'gestion_arret_urgence' prendra le relais
        choix = (int)saisir_entier_securise("Votre choix : ", 1, 8);
		if (choix == 0) {
			choix = 8;
			printf("\n\n!!! Ctrl+D détectée!!!\nAntispam activé\n");
		} //!< On transforme 0 en 8 pour quitter si CTRL D

        switch (choix) {
            case 1:
                afficher_inventaire(inventaire);
                break;
            case 2:
                ajouter_Produit(&inventaire);
                break;
            case 3:
                supprimer_Produit(&inventaire);
                break;
            case 4:
                modifier_Produit(&inventaire);
                break;
            case 5:
                rechercher_Produit(&inventaire);
                break;
            case 6:
                sauvegarder_Inventaire(inventaire);
                break;
            case 7:
                charger_Inventaire(&inventaire);
                break;
            case 8:
                printf("Fermeture du BGRS. Au revoir !\n");
                break;

            default:
                printf("Choix invalide. Veuillez réessayer.\n");
        }

        if (choix != 8) attendre_entree();

    } while (choix != 8);

    //!<!< Nettoyage normal (si l'utilisateur quitte via le menu 8)
    inventory_destroy(&inventaire);

    //!<!< Par sécurité, on déconnecte le pointeur global avant de finir
    ptr_sauvegarde_inventaire = NULL;

    return 0;
}