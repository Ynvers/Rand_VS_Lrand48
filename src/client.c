#include "common.h"

int sem_id;
int shm_id;
histo_type *histogram = NULL;
size_t nb_tirage_par_proc = 0;

void P(int semid) {
    struct sembuf sb = {0, -1, 0};
    if (semop(semid, &sb, 1) == -1) {
        perror("P() failed");
        exit(1);
    }
}

void V(int semid) {
    struct sembuf sb = {0, 1, 0};
    if (semop(semid, &sb, 1) == -1) {
        perror("V() failed");
        exit(1);
    }
}

void worker_process(int id) {
    // Attendre le signal de départ du père (Barrière)
    P(sem_id);
    
    // Graine unique par processus basée sur PID et ID
    unsigned int seed = getpid() + id;
    
    // Boucle de génération
    // Note: Accès direct à la mémoire partagée avec opération atomique
    // car le verrouillage par mutex/sémaphore pour chaque itération serait trop lent.
    for (size_t k = 0; k < nb_tirage_par_proc; k++) {
        long r = rand_r(&seed); // 0 à RAND_MAX
        // Update atomique dans la mémoire partagée
        __sync_fetch_and_add(&histogram[r], 1);
    }
    
    exit(0);
}

int main(int argc, char *argv[]) {
    const char *server_ip = SERVER_IP;
    if (argc > 1) {
        server_ip = argv[1];
    }

    int n_cpus = get_nprocs();
    
    printf("[CLIENT] Connexion prévue vers : %s\n", server_ip);
    printf("[CLIENT] Démarrage du test avec %d processus via Fork/SHM/Sem...\n", n_cpus);
    
    // 1. Création Mémoire Partagée
    printf("[CLIENT] Allocation Shared Memory (~%lu GB)...\n", (RANGE_MAX * sizeof(histo_type)) / (1024*1024*1024));
    shm_id = shmget(IPC_PRIVATE, RANGE_MAX * sizeof(histo_type), IPC_CREAT | 0666);
    if (shm_id < 0) {
        perror("shmget failed");
        exit(1);
    }
    
    histogram = (histo_type *)shmat(shm_id, NULL, 0);
    if (histogram == (histo_type *)-1) {
        perror("shmat failed");
        // Tentative de nettoyage
        shmctl(shm_id, IPC_RMID, NULL);
        exit(1);
    }
    
    // Initialisation à 0 (Normalement calloc le fait mais shmget peut retourner de la mémoire sale si pas nettoyée par OS, 
    // mais IPC_Rrivate garantit nouveau segment ou zeroed si Linux. Par sécurité memset est long. 
    // Linux shmget returns zeroed memory. On fait confiance à l'OS pour gagner du temps au boot.)
    // Verify first elements? No, trust OS.
    
    // 2. Création Sémaphore (Barrière de démarrage)
    sem_id = semget(IPC_PRIVATE, 1, IPC_CREAT | 0666);
    if (sem_id < 0) {
        perror("semget failed");
        shmdt(histogram);
        shmctl(shm_id, IPC_RMID, NULL);
        exit(1);
    }
    
    // Init à 0 (bloquant)
    if (semctl(sem_id, 0, SETVAL, 0) == -1) {
        perror("semctl init failed");
        exit(1);
    }

    nb_tirage_par_proc = NUM_ITERATIONS / n_cpus;
    
    printf("[CLIENT] Lancement de %d processus pour %lu itérations totales...\n", n_cpus, NUM_ITERATIONS);
    
    pid_t *pids = malloc(n_cpus * sizeof(pid_t));
    
    for (int i = 0; i < n_cpus; i++) {
        pids[i] = fork();
        if (pids[i] == 0) {
            // Enfant
            worker_process(i);
            return 0; // Sécurité
        } else if (pids[i] < 0) {
            perror("fork failed");
            exit(1);
        }
    }
    
    // Relâche la barrière
    printf("[CLIENT] Libération de la barrière...\n");
    sleep(1);
    for(int i=0; i<n_cpus; i++) V(sem_id);
    
    // Attente fin
    for (int i = 0; i < n_cpus; i++) {
        wait(NULL);
    }
    free(pids);
    
    printf("[CLIENT] Calcul terminé. Agrégation (Binning) pour envoi léger...\n");
    
    // Binning : 1000 buckets
    #define NUM_BINS 1000
    unsigned long *binned_data = calloc(NUM_BINS, sizeof(unsigned long));
    unsigned long chunk_size = RANGE_MAX / NUM_BINS;
    
    // Agrégation locale
    for (unsigned long i = 0; i < RANGE_MAX; i++) {
        // Warning: i is 2e9, should fit in ulong.
        int bin_idx = i / chunk_size;
        if (bin_idx >= NUM_BINS) bin_idx = NUM_BINS - 1;
        binned_data[bin_idx] += histogram[i];
    }
    
    printf("[CLIENT] Données compressées. Libération mémoire 16GB...\n");
    
    // Nettoyage SHM avant connexion pour libérer RAM serveur (si même machine)
    shmdt(histogram);
    shmctl(shm_id, IPC_RMID, NULL);
    semctl(sem_id, 0, IPC_RMID);

    // 3. Réseau
    int sock = 0;
    struct sockaddr_in serv_addr;

    if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation error");
        exit(1);
    }

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, server_ip, &serv_addr.sin_addr);

    printf("[CLIENT] Connexion au serveur...\n");
    while (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
        printf("[CLIENT] En attente du serveur...\n");
        sleep(2);
    }

    printf("[CLIENT] Envoi des données (1000 bins)...\n");
    if (send(sock, binned_data, NUM_BINS * sizeof(unsigned long), 0) < 0) {
        perror("Send failed");
    } else {
        printf("[CLIENT] Données envoyées.\n");
    }

    free(binned_data);
    close(sock);
    
    printf("[CLIENT] Terminé proprement.\n");
    return 0;
}