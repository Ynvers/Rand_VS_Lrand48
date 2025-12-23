#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <sys/sysinfo.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/wait.h>
#include <errno.h>

#define PORT 8080
#define SERVER_IP "127.0.0.1"

// Configuration de l'histogramme
// NOTE: 2147483648 * 8 bytes ~= 16 GB. Assurez-vous d'avoir assez de RAM.
#define RANGE_MAX ((unsigned long)RAND_MAX + 1)

// Nombre total de nombres aléatoires à générer (RAND_MAX * 100)
#define NUM_ITERATIONS ((unsigned long)RAND_MAX * 100) 

// Optimized type for histogram bins (2 bytes vs 8 bytes) to save RAM (4GB vs 16GB)
typedef unsigned short histo_type; 

// Clés IPC (pour ftok si besoin, ou on utilise IPC_PRIVATE pour père/fils)
// On utilisera IPC_PRIVATE car les processus sont liés (père/fils).

// Structure pour les sémaphores (si non définie par sys/sem.h sur certains systèmes)
union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

#endif
