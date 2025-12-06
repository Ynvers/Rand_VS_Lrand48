#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <stddef.h>
#include <sys/sysinfo.h>
#include <sys/wait.h>

// Constantes
#define SHM_KEY 1234
#define SEM_KEY 5678


int main() {
	int n_cpus = get_nprocs();
	size_t nb_tirage = ((size_t)RAND_MAX * 10) / n_cpus;
	size_t nombre_cases = (size_t)RAND_MAX + 1;
	size_t taille_en_octets = nombre_cases * sizeof(unsigned int);

	printf("[INFO] Demande de %zu octets (%.2f Go) de RAM...\n", 
			taille_en_octets, 
			(double)taille_en_octets / (1024*1024*1024));

	int shmid = shmget(SHM_KEY, taille_en_octets, IPC_CREAT | 0666);
	if (shmid < 0)
	{
		perror("Erreur critique shmget");
		exit(1);
	}
	printf("[INFO] Mémoire partagée créée avec succès (ID: %d)\n", shmid);

	unsigned int *table = (unsigned int *)shmat(shmid, NULL, 0);
	if (table == (void *)-1)
	{
		perror("Erreur shmat");
		exit(1);
	}

	int i;
	for (i = 0; i < n_cpus; i++)
	{
		pid_t   pid = fork();
		if (pid == 0)
		{
			srand(getpid());
			unsigned long k;
			for (k = 0; k < nb_tirage; k++)
			{
				int r = rand();
				__sync_fetch_and_add(&table[r], 1);
			}
			shmdt(table);
			exit(0);
		}
	}

	printf("[PERE] En attente des %d fils...\n", n_cpus);
	while (wait(NULL) > 0);
	printf("[PERE] Tous les fils ont fini !\n");

	for(int j=0; j<=30; j++)
		printf("Index %d : %u\n", j, table[j]);

	shmdt(table);
	shmctl(shmid, IPC_RMID, NULL);
	printf("[INFO] Nettoyage terminé.\n");
}
