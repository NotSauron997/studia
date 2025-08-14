#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/shm.h>
#include <signal.h>
#include <string.h>
#include <sys/sem.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/ipc.h>
key_t key;
int shmid;
int semid;
int n_shmid;
int free_shmid;
int *n_shm_addr;
int *free_shm_addr;
int firstFreeTweet;
int tweetNumber;
typedef struct{
	char username[50];						// 50, poniewaz taki limit ma oryginalny Twitter
	int isFree;							// 1 - wolny slot, 0 - zajety slot
	char message[280];						// 280, poniewaz taki limit ma oryginalny Twitter
	int likes;	
}Tweet;
Tweet *tweets;								
void handler(int signal){
	if(signal == SIGINT){						// obsluga CTRL + C, odlacza pamiec, a potem usuwa ja i semafory
        printf("\nDostalem SIGINT, koncze prace i sprzatam...\n");
		if(shmdt(tweets) == -1){
			printf("Blad przy odlaczaniu pamieci wspoldzielonej!\n");
			exit(1);
		}
		if(shmctl(shmid, IPC_RMID, NULL) == -1){
			printf("Blad przy usuwaniu pamieci wspoldzielonej!\n");
			exit(1);
        }
		if (shmctl(free_shmid, IPC_RMID, NULL) == -1) {
			printf("Blad przy usuwaniu pamieci wspoldzielonej!\n");
			exit(1);
		}
		if (shmctl(n_shmid, IPC_RMID, NULL) == -1) {
			printf("Blad przy usuwaniu pamieci wspoldzielonej!\n");
			exit(1);
		}
        if(semctl(semid, 0, IPC_RMID) == -1){
			printf("Blad przy usuwaniu semaforow!\n");
			exit(1);
        }
		printf("\nSerwer zakonczyl prace.\n");
		exit(0);
	}
	if(signal == SIGTSTP){									// obsluga CTRL + Z, jesli tweet istnieje, to wypisuje jego zawartosc i inne dane
		Tweet *tweets = (Tweet*)shmat(shmid, NULL, 0);
		firstFreeTweet = *free_shm_addr;					// pobieram wartosc pierwszego wolnego tweeta
		printf("\n______ Twitter 2.0: ______\n");
		if (firstFreeTweet == 1) {
			printf("Brak wpisow\n");
		}
		for(int i = 0; i < firstFreeTweet; i++){
			if(strlen(tweets[i].username) > 0){
				printf("%d. %s [Autor: %s, Polubienia: %d]\n", i + 1, tweets[i].message, tweets[i].username, tweets[i].likes);
			}
		}
	}
}
int main(int argc, char **argv){
	printf("[serwer]: Twitter 2.0 (wersja C)\n");
	if(argc != 3){							// obsluga bledow i generowanie kluczy/ID
		printf("Blad! Niepoprawna ilosc argumentow!\n");
		exit(1);
	}
	if(atoi(argv[2]) < 1){
		printf("Bledny argument! Serwer musi miec przynajmniej 1 slot!\n");
		exit(1);
	}
    signal(SIGINT, handler);
    signal(SIGTSTP, handler);	
	key = ftok(argv[1], 1);
	if(key == -1){
		printf("Blad przy probie pozyskania klucza!\n");
		exit(1);
	}
	printf("[serwer]: Tworze klucz na podstawie podanego pliku...OK (klucz: %d)\n", key);
	shmid = shmget(key, sizeof(Tweet) * atoi(argv[2]), IPC_CREAT | 0666);	
	if(shmid == -1){
		printf("Blad przy pozyskiwaniu identyfikatora pamieci dzielonej dla tweetow!\n");
		exit(1);
	}
	tweets = (Tweet*)shmat(shmid, NULL, 0);
	if(tweets == NULL){
		printf("Blad przypisania adresu pamieci wspoldzielonej dla tweetow!\n");
		exit(1);
	}
	printf("[serwer]: Tworze segment pamieci na %d wpisow po %lu bajtow...OK (id: %d, rozmiar %lub)\n", atoi(argv[2]), sizeof(Tweet), shmid, atoi(argv[2]) * sizeof(Tweet));
	free_shmid = shmget(key + 2, sizeof(int), IPC_CREAT | 0666);
	if(free_shmid == -1){
        printf("Blad przy pozyskiwaniu identyfikatora pamieci dzielonej dla pierwszego wolnego tweeta!\n");
		exit(1);
	}
	free_shm_addr = (int*)shmat(free_shmid, NULL, 0);
	if(free_shm_addr == NULL){
		printf("Blad przypisania adresu pamieci wspoldzielonej dla pierwszego wolnego tweeta!\n");
		exit(1);
	}
	n_shmid = shmget(key + 1, sizeof(int), IPC_CREAT | 0666);
	if(n_shmid == -1){
		printf("Blad przy pozyskiwaniu identyfikatora pamieci dzielonej dla ilosci slotow!\n");
		exit(1);
    }
	n_shm_addr = (int*)shmat(n_shmid, NULL, 0);
	if(n_shm_addr == NULL){
		printf("Blad przypisania adresu pamieci wspoldzielonej dla ilosci slotow!\n");
		exit(1);
    }
	semid = semget(key, atoi(argv[2]), IPC_CREAT | 0666);
	if(semid == -1){
		printf("Blad przy tworzeniu semaforow!\n");
		exit(1);
	}	
	for(int i = 0; i < atoi(argv[2]); i++){				// ustawiam n semaforow
		if(semctl(semid, i, SETVAL, 1) == -1){
			printf("Blad przy ustawianiu wartosci semafora %d!\n", i);
			exit(1);
		}
	}
	firstFreeTweet = 1;
	*n_shm_addr = atoi(argv[2]);
	*free_shm_addr = firstFreeTweet;				// na starcie pierwszy wolny tweet to tweet pierwszy, bo serwer jest pusty
	for(int i = 0; i < atoi(argv[2]); i++){				// na starcie kazdy tweet jest wolny(pusty)
		tweets[i].isFree = 1;
	}
	printf("Wszystko dziala.\n");
	while(1){							// nieskonczona petla, serwer oczekuje na klientow

	}
	return 0;
}
