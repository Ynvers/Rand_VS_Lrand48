// server.c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <sys/sysinfo.h>

#define PORT 8080
#define BUFFER_SIZE (64 * 1024) 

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

	printf("[SERVEUR] Allocation de %.2f Go...\n", (double)taille_totale / (1024*1024*1024));
	table = calloc(nombre_cases, sizeof(unsigned int));
	if (!table)
	{
		perror("Erreur calloc"); 
		exit(1);
	}

	nb_tirage_par_thread = (((size_t)RAND_MAX * 5) / n_cpus);

	printf("[SERVEUR] Calcul local avec %d threads...\n", n_cpus);
	pthread_t *threads_ids = malloc(n_cpus * sizeof(pthread_t));

	for (long i = 0; i < n_cpus; i++)
		pthread_create(&threads_ids[i], NULL, tache_thread, (void *)i);

	for (int i = 0; i < n_cpus; i++)
		pthread_join(threads_ids[i], NULL);
	free(threads_ids);
	printf("[SERVEUR] Calcul local terminé.\n");

	// 3. Réseau : Préparation
	int server_fd, new_socket;
	struct sockaddr_in address;
	int opt = 1;
	int addrlen = sizeof(address);

	server_fd = socket(AF_INET, SOCK_STREAM, 0);
	setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
		
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = INADDR_ANY;
	address.sin_port = htons(PORT);

	bind(server_fd, (struct sockaddr *)&address, sizeof(address));
	listen(server_fd, 3);

	printf("[SERVEUR] En attente du client...\n");
	new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);

	// 4. Réception et Fusion
	// On lit par petits paquets et on ajoute au tableau global
	unsigned int *buffer_reseau = malloc(BUFFER_SIZE);
	size_t index_courant = 0;
	ssize_t octets_recus;

	printf("[SERVEUR] Réception et fusion des données client...\n");
	while ((octets_recus = recv(new_socket, buffer_reseau, BUFFER_SIZE, 0)) > 0) {
		int nombre_entiers = octets_recus / sizeof(unsigned int);
		
		for (int i = 0; i < nombre_entiers; i++) {
			if (index_courant < nombre_cases) {
				// ADDITION DIRECTE : Résultat Client + Résultat Serveur
				table[index_courant] += buffer_reseau[i];
				index_courant++;
			}
		}
	}

	printf("[SERVEUR] Fusion terminée.\n");
		
	// Vérification
	unsigned long somme_totale = 0;
	unsigned long cases_non_nulles = 0;

	printf("[SERVEUR] Vérification de l'intégrité des données...\n");
	for(size_t i = 0; i < nombre_cases; i++) {
		if (table[i] > 0) {
			somme_totale += table[i];
			cases_non_nulles++;
		}
	}

	printf("------------------------------------------------\n");
	printf("RÉSULTAT FINAL :\n");
	printf("- Cases touchées (non nulles) : %lu\n", cases_non_nulles);
	printf("- Total des tirages comptés   : %lu\n", somme_totale);
		
	size_t total_theorique = (((size_t)RAND_MAX * 5) * 2);
	printf("- Total théorique attendu : %zu\n", total_theorique);

	if (somme_totale > 0) {
		printf("[SUCCES] Le calcul a bien eu lieu !\n");
	} else {
		printf("[ECHEC] Le tableau est vide.\n");
	}
	printf("------------------------------------------------\n");
	free(buffer_reseau);
	free(table); // Libère la variable globale
	close(new_socket);
	close(server_fd);
	return 0;
}