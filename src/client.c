#include "common.h"

unsigned long *histogram = NULL;
size_t nb_tirage_par_thread = 0;

void *worker_thread(void *arg) {
	long thread_id = (long)arg;
	unsigned int seed = (unsigned int)thread_id; // Graine unique par thread
		
	// Histogramme local pour réduire la contention (optimisation optionnelle, mais atomique global est plus simple)
	// Pour simplifier et éviter trop de surcoût mémoire, nous utilisons des attributions atomiques.
	// Mais pour la performance avec une forte contention, le local est mieux.
	// Vu qu'on a 1000 buckets et potentiellement beaucoup de threads, la contention pourrait être élevée.
	// Utilisons un histogramme local et fusionnons-le à la fin.
		
	unsigned long *local_hist = calloc(NUM_BUCKETS, sizeof(unsigned long));
	if(!local_hist) return NULL;

	for (size_t k = 0; k < nb_tirage_par_thread; k++) {
		long r = rand_r(&seed); // 0 à RAND_MAX
		// Mappage vers le seau (bucket)
		// Attention au dépassement : r * NUM_BUCKETS peut dépasser un int 32 bits
		// RAND_MAX est constant.
		
		size_t bucket = (size_t)((double)r / (double)RAND_MAX * NUM_BUCKETS);
		if (bucket >= NUM_BUCKETS) bucket = NUM_BUCKETS - 1;
		
		local_hist[bucket]++;
	}

	// Fusion vers global
	// L'accès à l'histogramme global nécessite une protection si on n'utilisait pas d'atomiques.
	// Mais comme on fusionne une fois à la fin, on peut utiliser un mutex ou un ajout atomique.
	// L'ajout atomique est le plus simple.
	for(int i=0; i<NUM_BUCKETS; i++) {
		__sync_fetch_and_add(&histogram[i], local_hist[i]);
	}

	free(local_hist);
	return NULL;
}

int main(int argc, char *argv[]) {
	const char *server_ip = SERVER_IP;
	if (argc > 1) {
		server_ip = argv[1];
	}
		
	int n_cpus = get_nprocs();
		
	printf("[CLIENT] Connexion prévue vers : %s\n", server_ip);
	printf("[CLIENT] Démarrage du test de distribution RAND...\n");
	printf("[CLIENT] Allocation de l'histogramme (%d buckets)...\n", NUM_BUCKETS);
	histogram = calloc(NUM_BUCKETS, sizeof(unsigned long));
	if (!histogram) { perror("calloc"); exit(1); }

	nb_tirage_par_thread = NUM_ITERATIONS / n_cpus;
		
	printf("[CLIENT] Lancement de %d threads pour %ld itérations...\n", n_cpus, (long)NUM_ITERATIONS);
	pthread_t *threads = malloc(n_cpus * sizeof(pthread_t));

	for (long i = 0; i < n_cpus; i++) {
		pthread_create(&threads[i], NULL, worker_thread, (void *)i);
	}
	for (int i = 0; i < n_cpus; i++) {
		pthread_join(threads[i], NULL);
	}
	free(threads);
	printf("[CLIENT] Calcul terminé.\n");

	// Réseau
	int sock = 0;
	struct sockaddr_in serv_addr;

	if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
		perror("Erreur création socket"); exit(1);
	}

	serv_addr.sin_family = AF_INET;
	serv_addr.sin_port = htons(PORT);
	inet_pton(AF_INET, server_ip, &serv_addr.sin_addr);

	if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
		perror("Connexion échouée"); exit(1);
	}

	printf("[CLIENT] Envoi des données...\n");
	send(sock, histogram, NUM_BUCKETS * sizeof(unsigned long), 0);
		
	printf("[CLIENT] Données envoyées. Sortie.\n");
	free(histogram);
	close(sock);
	return 0;
}