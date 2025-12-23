# Comparaison de Générateurs Aléatoires (Client/Serveur)

Ce projet est une application client-serveur en C conçue pour comparer la distribution des nombres aléatoires générés par deux méthodes différentes : `rand()` (côté client) et `lrand48()` (côté serveur).

L'application illustre également l'utilisation de la programmation système sous Linux, notamment :
- Les **sockets TCP** pour la communication réseau.
- La **mémoire partagée (Shared Memory)** pour le stockage de grands volumes de données.
- Les **sémaphores** pour la synchronisation entre processus.
- Le **multi-processus** (fork) pour paralléliser la génération de nombres.
- L'intégration avec **Gnuplot** pour la visualisation des résultats.

## Fonctionnalités

1.  **Client (`rand()`)** :
    - Génère une grande quantité de nombres aléatoires en utilisant la fonction standard `rand()`.
    - Classe ces nombres dans des "bins" (colocations) pour créer un histogramme local.
    - Envoie cet histogramme au serveur via une connexion TCP.

2.  **Serveur (`lrand48()`)** :
    - Attend la connexion du client.
    - Reçoit l'histogramme du client.
    - Lance plusieurs processus (basé sur le nombre de cœurs CPU disponibles) pour générer ses propres nombres aléatoires avec `lrand48()`.
    - Utilise la mémoire partagée pour agréger les résultats de tous les processus.
    - Compare les deux distributions et génère un fichier de données (`data/results.dat`).
    - Appelle automatiquement `gnuplot` pour générer un graphique comparatif (`data/distribution_comparison.png`).

## Prérequis

- **Système d'exploitation** : Linux (testé sur Ubuntu).
- **Compilateur** : `gcc`
- **Outil de visualisation** : `gnuplot`

Pour installer les dépendances sur Ubuntu/Debian :
```bash
sudo apt update
sudo apt install build-essential gnuplot
```

## Structure du Projet

- `src/` : Code source C (`client.c`, `server.c`, `plot_graphe.c`, `common.h`).
- `data/` : Contient le script Gnuplot (`plot.gp`) et les fichiers de sortie (`results.dat`, `*.png`).
- `bin/` : Exécutables compilés (créé automatiquement).
- `Makefile` : Script de compilation.

## Compilation

Utilisez simplement la commande `make` à la racine du projet :

```bash
make
```

Cela générera les exécutables `bin/server` et `bin/client`.

## Utilisation

1.  **Lancer le serveur** (dans un terminal) :
    ```bash
    ./bin/server
    ```
    Le serveur affichera son adresse IP (ou 127.0.0.1) et attendra une connexion.

2.  **Lancer le client** (dans un autre terminal) :
    ```bash
    ./bin/client <ADRESSE_IP_SERVEUR>
    ```
    Exemple (si le serveur est local) :
    ```bash
    ./bin/client 127.0.0.1
    ```

## Résultats

Une fois l'exécution terminée :
1.  Les résultats bruts sont sauvegardés dans `data/results.dat`.
2.  Pour avoir le graphique, il faut exécuter : 
    ```bash
    gnuplot data/plot.gp
    ```
3.  Ouvrez l'image pour visualiser la comparaison des distributions :
    ```bash
    xdg-open data/distribution_comparison.png
    ```

## Nettoyage

Pour supprimer les exécutables et fichiers temporaires :
```bash
make clean
```
