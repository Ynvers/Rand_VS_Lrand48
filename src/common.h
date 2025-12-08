#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <sys/sysinfo.h>

#define PORT 8080
#define SERVER_IP "127.0.0.1"

// Configuration de l'histogramme
#define RANGE_MAX 1000
// Nombre total de nombres aléatoires à générer
#define NUM_ITERATIONS ((unsigned long)RAND_MAX * 10) 

// Valeur max pour la normalisation
// Nous générons des nombres [0..RANGE_MAX-1] directement.
// Index du seau = valeur générée


#endif
