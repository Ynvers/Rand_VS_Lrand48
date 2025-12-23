#include "common.h"
#include "plot_graphe.h"

int sem_id;
int shm_id;
histo_type *server_histogram = NULL;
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

void worker_thread_server(int id) {
     // Attendre le signal de départ (Barrière)
    P(sem_id);
    
    struct drand48_data buffer;
    srand48_r(id + 100, &buffer); // Seed distincte
    
    for (size_t k = 0; k < nb_tirage_par_proc; k++) {
        long int r_val;
        lrand48_r(&buffer, &r_val);
        long r = r_val % RANGE_MAX;
        
        __sync_fetch_and_add(&server_histogram[r], 1);
    }
    exit(0);
}

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1;
    socklen_t addrlen = sizeof(address);
    int n_cpus = get_nprocs();

    printf("[SERVEUR] Démarrage...\n");
    printf("[SERVEUR] Mon adresse IP est : ");
    fflush(stdout);
    if(system("hostname -I | awk '{print $1}'") == -1) {}
    printf("\n");

    // 1. Configuration Réseau
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed"); exit(1);
    }
    if (listen(server_fd, 3) < 0) {
        perror("listen failed"); exit(1);
    }

    // 2. Réception Client (Sequential Strategy pour Memory Safety)
    printf("[SERVEUR] En attente du client pour recevoir ses données...\n");
    new_socket = accept(server_fd, (struct sockaddr *)&address, &addrlen);
    if (new_socket < 0) { perror("accept"); exit(1); }

    printf("[SERVEUR] Client connecté. Réception des bins...\n");
    
    #define NUM_BINS 1000
    unsigned long client_binned[NUM_BINS];
    unsigned long server_binned[NUM_BINS];
    memset(client_binned, 0, sizeof(client_binned));
    memset(server_binned, 0, sizeof(server_binned));

    // Réception données client (1000 unsigned long)
    size_t total_received = 0;
    size_t expected = NUM_BINS * sizeof(unsigned long);
    ssize_t bytes;
    unsigned char *ptr = (unsigned char *)client_binned;
    
    while (total_received < expected) {
        bytes = recv(new_socket, ptr + total_received, expected - total_received, 0);
        if (bytes <= 0) break;
        total_received += bytes;
    }
    
    printf("[SERVEUR] Reçu %lu bytes du client.\n", total_received);
    close(new_socket);
    // On ne ferme pas server_fd si on voulait accepter d'autres, mais ici on arrête.
    close(server_fd);
    
    // Le client a fini et libéré sa RAM. On peut allouer la nôtre.
    
    // 3. Calcul Local (Generate Server Data)
    printf("[SERVEUR] Allocation Shared Memory (~4GB) pour le calcul local...\n");
    shm_id = shmget(IPC_PRIVATE, RANGE_MAX * sizeof(histo_type), IPC_CREAT | 0666);
    if (shm_id < 0) {
        perror("shmget failed"); exit(1);
    }
    server_histogram = (histo_type *)shmat(shm_id, NULL, 0);
    if (server_histogram == (histo_type *)-1) {
        perror("shmat failed"); exit(1);
    }
    
    // Création sémaphore
    sem_id = semget(IPC_PRIVATE, 1, IPC_CREAT | 0666);
    semctl(sem_id, 0, SETVAL, 0);

    nb_tirage_par_proc = NUM_ITERATIONS / n_cpus;
    
    printf("[SERVEUR] Lancement de %d processus (Fork/SHM/Sem) pour lrand48...\n", n_cpus);
    pid_t *pids = malloc(n_cpus * sizeof(pid_t));
    for (int i=0; i<n_cpus; i++) {
        pids[i] = fork();
        if (pids[i] == 0) {
            worker_thread_server(i);
            return 0;
        }
    }
    
    // Release Barrier
    printf("[SERVEUR] Libération barrière...\n");
    sleep(1);
    for(int i=0; i<n_cpus; i++) V(sem_id);
    
    // Wait
    for(int i=0; i<n_cpus; i++) wait(NULL);
    free(pids);
    
    printf("[SERVEUR] Calcul terminé. Agrégation (Binning)...\n");
    unsigned long chunk_size = RANGE_MAX / NUM_BINS;
    for (unsigned long i = 0; i < RANGE_MAX; i++) {
        int bin_idx = i / chunk_size;
        if (bin_idx >= NUM_BINS) bin_idx = NUM_BINS - 1;
        server_binned[bin_idx] += server_histogram[i];
    }
    
    printf("[SERVEUR] Libération mémoire...\n");
    shmdt(server_histogram);
    shmctl(shm_id, IPC_RMID, NULL);
    semctl(sem_id, 0, IPC_RMID);

    // 4. Sauvegarde
    printf("[SERVEUR] Sauvegarde results.dat...\n");
    FILE *f = fopen("data/results.dat", "w");
    if (!f) { perror("fopen"); exit(1); }
    fprintf(f, "# BinStart Client(Rand) Server(Lrand48)\n");
    for(int i=0; i<NUM_BINS; i++) {
        // X axis = start of range ? or center?
        unsigned long x_val = i * chunk_size;
        fprintf(f, "%lu %lu %lu\n", x_val, client_binned[i], server_binned[i]);
    }
    fclose(f);
    
    // 5. Graphique
    tracer_courbe();
    
    printf("[SERVEUR] Terminé.\n");
    return 0;
}