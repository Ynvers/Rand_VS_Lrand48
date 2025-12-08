// client.c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/sysinfo.h>

#define PORT 8080
#define SERVER_IP "127.0.0.1"

unsigned int *table = NULL;
size_t nb_tirage_par_thread = 0;

void *tache_thread(void *arg) {
	long thread_id = (long)arg;
	unsigned int seed = (unsigned int)thread_id; 

	for (size_t k = 0; k < nb_tirage_par_thread; k++) {
		int r = rand_r(&seed);
		__sync_fetch_and_add(&table[r], 1);
	}
	return NULL;
}

int main() {
	size_t nombre_cases = (size_t)RAND_MAX + 1;
	size_t taille_totale = nombre_cases * sizeof(unsigned int);
	int n_cpus = get_nprocs();

	// 1. Allocation Global
	printf("[CLIENT] Allocation de %.2f Go...\n", (double)taille_totale / (1024*1024*1024));
	table = calloc(nombre_cases, sizeof(unsigned int));
	if (!table) { perror("Erreur calloc"); exit(1); }

	nb_tirage_par_thread = (((size_t)RAND_MAX * 5) / n_cpus);

	// 2. Calculs
	printf("[CLIENT] Lancement calcul sur %d threads...\n", n_cpus);
	pthread_t *threads_ids = malloc(n_cpus * sizeof(pthread_t));

	for (long i = 0; i < n_cpus; i++) {
		pthread_create(&threads_ids[i], NULL, tache_thread, (void *)i);
	}
	for (int i = 0; i < n_cpus; i++) {
		pthread_join(threads_ids[i], NULL);
	}
	free(threads_ids);
	printf("[CLIENT] Calcul terminé.\n");

	// 3. Envoi Réseau
	int sock = 0;
	struct sockaddr_in serv_addr;

	if ((sock = socket(AF_INET, SOCK_STREAM, 0)) < 0) exit(1);

	serv_addr.sin_family = AF_INET;
	serv_addr.sin_port = htons(PORT);
	inet_pton(AF_INET, SERVER_IP, &serv_addr.sin_addr);

	if (connect(sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
		perror("Connexion échouée"); exit(1);
	}

	printf("[CLIENT] Envoi des données...\n");
		
	size_t total_envoye = 0;
	unsigned char *ptr_memoire = (unsigned char *)table; // Pointeur pour parcourir le tableau
	size_t taille_paquet = 64 * 1024; // 64 Ko

	while (total_envoye < taille_totale) {
		size_t a_envoyer = taille_totale - total_envoye;
		if (a_envoyer > taille_paquet) a_envoyer = taille_paquet;

		// On envoie le contenu de la variable globale 'table' petit à petit
		ssize_t envoye = send(sock, ptr_memoire + total_envoye, a_envoyer, 0);
		
		if (envoye == -1) break;
		total_envoye += envoye;
	}

	printf("[CLIENT] Terminé.\n");
	free(table);
	close(sock);
	return 0;
}