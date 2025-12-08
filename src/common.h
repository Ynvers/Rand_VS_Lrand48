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
#define NUM_BUCKETS 1000
// Nombre total de nombres aléatoires à générer
#define NUM_ITERATIONS ((unsigned long)RAND_MAX * 10) 

// Valeur max pour la normalisation (RAND_MAX est généralement 2^31-1)
// Nous allons normaliser les deux générateurs vers des "seaux" (buckets) mappés [0..NUM_BUCKETS-1]
// Index du seau = (valeur * NUM_BUCKETS) / MAX_VAL

#endif
