# 🧅 BGRS - Bureau de Gestion des Ressources de Soin

> **Application sécurisée de gestion d'inventaire médical pour la Nation Cyboulette.**



## 📖 Contexte

Le **Bureau de Gestion des Ressources de Soin (BGRS)** est une application CLI (Command Line Interface) critique développée pour répondre à l'urgence sanitaire de la **Nation Cyboulette** face aux attaques des *Uiteurdizuiteur*.

Ce projet met en œuvre les principes de **programmation défensive**: gestion rigoureuse de la mémoire dynamique, validation stricte des entrées utilisateurs et robustesse face aux données corrompues.

-----

## ✨ Fonctionnalités

L'application permet la gestion complète d'une base de données de produits médicaux via une liste chaînée dynamique.

### 📦 Gestion de l'inventaire (CRUD)

* **Affichage** : Liste formatée de tous les produits (ID, Nom, Catégorie, Quantité, Prix, Péremption).
* **Ajout** : Création dynamique de nouveaux produits avec validation des champs.
* **Suppression** : Retrait sécurisé d'un produit par son ID unique avec libération mémoire immédiate.
* **Modification** : Mise à jour des champs (Nom, Description, Quantité, Prix, Catégorie,Péremption).
* **Recherche** : Recherche insensible à la casse par nom de produit.

### 🛡️ Sécurité & Robustesse (C Défensif)

* **Intégrité des données** : Sauvegarde chiffrée (Vigenère) et vérification par **Checksum** pour empêcher la modification manuelle des fichiers de sauvegarde.
* **Saisie sécurisée** : Utilisation exclusive de `fgets` (pas de `scanf`) et conversion sécurisée (`strtol`, `strtof`) pour éviter les buffer overflows et boucles infinies.
* **Gestion mémoire** :
    * Allocation dynamique contrôlée.
    * Aucune fuite de mémoire (Validé sous **Valgrind**).
    * Interception du signal `SIGINT` (Ctrl+C) pour un nettoyage propre en cas d'arrêt d'urgence.

-----

## ⚙️ Installation et Compilation

### Prérequis

* GCC (GNU Compiler Collection)
* Make

### Compilation

Le projet utilise un `Makefile` strict respectant les normes de sécurité (`-Wall -Wextra -Werror -fsanitize=address`).

Pour compiler l'application :

```bash
make
```

Pour nettoyer les fichiers objets et l'exécutable :

```bash
make clean
```

-----

## 🚀 Utilisation

Lancer l'application depuis le terminal :

```bash
./bgrs_app
```

### 📋 Menu Principal

L'interface propose les options suivantes :

1.  **Afficher l'inventaire**
2.  **Ajouter un produit** (Catégories : `P`otion, `S`oins, `M`édic, `O`utils, `C`onsommables)
3.  **Supprimer un produit**
4.  **Modifier un produit**
5.  **Rechercher un produit**
6.  **Sauvegarder l'inventaire** (Génère `inventaire.save` et `inventaire.chk`)
7.  **Charger un inventaire** (Vérifie l'intégrité avant chargement)
8.  **Quitter**

### 🏷️ Catégories de produits gérées

* **[P]** : Potions et Élixirs
* **[S]** : Pansements et Compresses
* **[M]** : Médicaments et Sérums
* **[O]** : Outils médicaux
* **[C]** : Consommables divers

-----

## 📂 Structure du Projet

* `main.c` : Point d'entrée, gestion du menu et des signaux.
* `biblio.c` / `biblio_Maison.h` : Outils bas niveau (gestion chaînes, saisies sécurisées, ID).
* `storage.c` : Gestion de la persistance (Sauvegarde, Chargement, Chiffrement, Checksum).
* `fonction.c` / `fonction.h` : Logique métier (CRUD, Listes chaînées).
* `Makefile` : Script de compilation automatisé.

-----

## 🧪 Tests et Validation

Le projet a été soumis à une batterie de tests pour assurer sa stabilité:

* ✅ **Fuzzing manuel** : Entrées de chaînes vides, trop longues, caractères spéciaux.
* ✅ **Limites** : Prix négatifs, quantités hors normes, dates invalides.
* ✅ **Mémoire** : Vérification de l'absence de fuites (`Allocated = Freed`) après manipulation intensive.
* ✅ **Anti-Tampering** : Tentative de modification du fichier de sauvegarde détectée par le système de checksum.

-----

## 📚 Documentation
La documentation technique complète (API, Graphes d'appels) générée automatiquement est disponible ici :

[![Documentation](https://img.shields.io/badge/Documentation-En%20Ligne-blue?style=for-the-badge&logo=read-the-docs)](https://projet-bgrs.datapulse.nc)
-----

## 👥 Auteur

**Tao Battarel** - *Développement C Sécurisé*.

-----
