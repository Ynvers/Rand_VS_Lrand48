#include <stdio.h>
#include <stdlib.h>
#include "plot_graphe.h"

void tracer_courbe()
{
    printf("[PLOT] Génération du graphique...\n");
    
    // Création du script Gnuplot
    FILE *gp = fopen("data/plot.gp", "w");
    if (!gp) {
        perror("Erreur lors de la création du script gnuplot");
        return;
    }

    fprintf(gp, "set term pngcairo size 1200,800 enhanced font 'Verdana,10'\n");
    fprintf(gp, "set output 'data/distribution_comparison.png'\n");
    fprintf(gp, "set title 'Comparaison des générateurs : rand() vs lrand48()'\n");
    fprintf(gp, "set xlabel 'Nombre généré (0 à RANGE_MAX-1)'\n");
    fprintf(gp, "set ylabel 'Fréquence'\n");
    fprintf(gp, "set grid\n");
    fprintf(gp, "set style data lines\n");
    // bucket is column 1, client is col 2, server is col 3
    fprintf(gp, "plot 'data/results.dat' using 1:2 title 'Client (rand)' with lines lw 2 lc rgb 'red', \\\n");
    fprintf(gp, "     'data/results.dat' using 1:3 title 'Serveur (lrand48)' with lines lw 2 lc rgb 'blue'\n");
    
    fclose(gp);

    // Exécution de Gnuplot
    int ret = system("gnuplot data/plot.gp");
    if (ret != 0) {
        printf("[PLOT] Erreur : L'exécution de Gnuplot a échoué. Assurez-vous que gnuplot est installé.\n");
        printf("[PLOT] Vous pouvez essayer de l'installer avec 'sudo apt install gnuplot'\n");
    } else {
        printf("[PLOT] Graphique généré : data/distribution_comparison.png\n");
    }
}