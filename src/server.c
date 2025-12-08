#include "common.h"
#include "plot_graphe.h" // On suppose qu'on va créer un header pour plot_graphe

unsigned long *server_histogram = NULL;
unsigned long *client_histogram = NULL;
size_t nb_tirage_par_thread = 0;

void *worker_thread(void *arg) {
	long thread_id = (long)arg;
	struct drand48_data buffer;
	srand48_r(thread_id, &buffer);

	unsigned long *local_hist = calloc(NUM_BUCKETS, sizeof(unsigned long));
	if(!local_hist) return NULL;

	for (size_t k = 0; k < nb_tirage_par_thread; k++) {
		long int r;
		lrand48_r(&buffer, &r); // 0 à 2^31-1
		
		// Mappage vers le seau (bucket)
		// lrand48 retourne [0, 2^31-1]
		// seau = r * NUM_BUCKETS / 2^31
		
		size_t bucket = (size_t)((double)r / 2147483648.0 * NUM_BUCKETS);
		if (bucket >= NUM_BUCKETS) bucket = NUM_BUCKETS - 1;
		
		local_hist[bucket]++;
	}

	for(int i=0; i<NUM_BUCKETS; i++) {
		__sync_fetch_and_add(&server_histogram[i], local_hist[i]);
	}
	free(local_hist);
	return NULL;
}

int main() {
	int server_fd, new_socket;
	struct sockaddr_in address;
	int opt = 1;
	socklen_t addrlen = sizeof(address);
	int n_cpus = get_nprocs();

	printf("[SERVEUR] Démarrage du test de distribution LRAND48...\n");
    printf("[SERVEUR] Mon adresse IP est : ");
    fflush(stdout);
    system("hostname -I | awk '{print $1}'"); // Affiche la première IP trouvée
    printf("\n");

	// Configuration Réseau (Bind/Listen tôt pour que le client puisse se connecter)
	server_fd = socket(AF_INET, SOCK_STREAM, 0);
	setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = INADDR_ANY;
	address.sin_port = htons(PORT);

	if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
		perror("échec du bind");
		exit(1);
	}
	if (listen(server_fd, 3) < 0) {
		perror("listen");
		exit(1);
	}

	// 1. Calcul Local
	server_histogram = calloc(NUM_BUCKETS, sizeof(unsigned long));
	if (!server_histogram) { perror("calloc"); exit(1); }
		
	nb_tirage_par_thread = NUM_ITERATIONS / n_cpus;
		
	printf("[SERVEUR] Lancement de %d threads pour %ld itérations...\n", n_cpus, (long)NUM_ITERATIONS);
	pthread_t *threads = malloc(n_cpus * sizeof(pthread_t));
	for (long i = 0; i < n_cpus; i++) {
		pthread_create(&threads[i], NULL, worker_thread, (void *)i);
	}
	for (int i = 0; i < n_cpus; i++) {
		pthread_join(threads[i], NULL);
	}
	free(threads);
	printf("[SERVEUR] Calcul local terminé.\n");

	// 2. Réception Réseau
	printf("[SERVEUR] En attente du client...\n");
	new_socket = accept(server_fd, (struct sockaddr *)&address, &addrlen);

	client_histogram = calloc(NUM_BUCKETS, sizeof(unsigned long));
		
	size_t total_received = 0;
	size_t expected_bytes = NUM_BUCKETS * sizeof(unsigned long);
	ssize_t bytes;
		
	printf("[SERVEUR] Réception des données client...\n");
	while (total_received < expected_bytes) {
		bytes = recv(new_socket, (unsigned char*)client_histogram + total_received, expected_bytes - total_received, 0);
		if (bytes <= 0) break;
		total_received += bytes;
	}
	printf("[SERVEUR] Reçu %ld octets du client.\n", total_received);
	close(new_socket);
	close(server_fd);

	// 3. Sauvegarde des Données
	FILE *f = fopen("data/results.dat", "w");
	if (!f) { perror("fopen"); exit(1); }
	// En-tête
	fprintf(f, "# Bucket Client(Rand) Serveur(Lrand48)\n");
	for(int i=0; i<NUM_BUCKETS; i++) {
		fprintf(f, "%d %lu %lu\n", i, client_histogram[i], server_histogram[i]);
	}
	fclose(f);
	printf("[SERVEUR] Données sauvegardées dans data/results.dat\n");

	// 4. Graphique
	tracer_courbe(); // Défnini dans plot_graphe.c

	free(server_histogram);
	free(client_histogram);
	return 0;
}