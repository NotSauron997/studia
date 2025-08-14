#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <string.h>
#include <sys/types.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <unistd.h>
#include <string.h>
typedef struct{
        char username[50];                                              // 50, poniewaz taki limit ma oryginalny Twitter
        int isFree;                                                     // 1 - wolny slot, 0 - zajety slot
        char message[280];                                              // 280, poniewaz taki limit ma oryginalny Twitter
        int likes;
}Tweet;
Tweet *tweets;
int main(int argc, char **argv) {
    char cmd;
    if(argc != 3){							// inicjowanie wszystkich niezbednych elementow i obsluga bledow
        perror("Nieprawidlowa ilosc argumentow!");
        exit(1);
    }
	if(strlen(argv[2]) > 50){			
		printf("Przekroczono limit nazwy uzytkownika (50 znakow)!\n");
		exit(1);
	}
    key_t key = ftok(argv[1], 1);
    if(key == -1){
        perror("Blad przy probie pozyskania klucza!\n");
        exit(1);
    }
    int n_shmid = shmget(key + 1, sizeof(int), 0666);
    if(n_shmid == -1){
		perror("Blad przy pozyskiwaniu identyfikatora pamieci dzielonej ilosci tweetow!\n");
    	exit(1);
    }
    int *n_shm_addr = (int*)shmat(n_shmid, NULL, 0);
    if(n_shm_addr == NULL){
        printf("Blad przypisania adresu pamieci wspoldzielonej ilosci tweetow!\n");
        exit(1);
    }
	int tweetNumber = *n_shm_addr;
	int free_shmid = shmget(key + 2, sizeof(int), 0666);
	if(free_shmid == -1){
		printf("Blad przy pozyskiwaniu identyfikatora pamieci dzielonej pierwszego wolnego tweeta!\n");
		exit(1);
	}
	int *free_shm_addr = (int*)shmat(free_shmid, NULL, 0);
	if(free_shm_addr == NULL){
		printf("Blad przypisania adresu pamieci wspoldzielonej pierwszego wolnego tweeta!\n");
		exit(1);
	}
	int shmid = shmget(key, sizeof(Tweet) * tweetNumber, 0666);
	if(shmid == -1){
		printf("Blad przy pozyskiwaniu identyfikatora pamieci wspoldzielonej tweetow\n");
		exit(1);
	}
	tweets = (Tweet*)shmat(shmid, NULL, 0);
	int firstFreeTweet = *free_shm_addr;
    int semid = semget(key, tweetNumber, 0666);
    if(semid == -1){
        printf("Blad przy tworzeniu id semaforow!\n");
        exit(1);
   	}
    printf("Twitter 2.0 wita! (wersja C)\n");				
    printf("[Wolnych %d wpisow (na %d)]\n", tweetNumber - firstFreeTweet + 1, tweetNumber);
	for(int i = 0; i < firstFreeTweet; i++){
		if(strlen(tweets[i].username) > 0){
        	printf("%d. %s [Autor: %s, Polubienia: %d]\n", i + 1, tweets[i].message, tweets[i].username, tweets[i].likes);
        }
    }	
	printf("Podaj akcje (N)owy wpis, (L)ike\n");
	scanf("%c", &cmd); 
	getchar();
	char post[280];
	int subCmd;
	if(cmd == 'N'){
        if(firstFreeTweet > tweetNumber){						// obsluga dodawania wpisow
			printf("Na serwerze nie ma wolnych slotow! Przepraszamy :(\n");
			exit(1);
		}
		struct sembuf sem_op;								// proba zajecia semafora pierwszego wolnego tweeta
        sem_op.sem_flg = 0;
		int tmp = 1;
        while(tmp){
			if(firstFreeTweet > tweetNumber){
				printf("Na serwerze nie ma wolnych slotow! Przepraszamy :(\n");
				exit(1);
			}
			else{									// sprawdzam, czy w miedzyczasie nie zostaly dodane tweety
        		while(strlen(tweets[firstFreeTweet - 1].username) > 0){
					firstFreeTweet++;
					*free_shm_addr = firstFreeTweet;
				}
				sem_op.sem_num = firstFreeTweet - 1;
				sem_op.sem_op = 0;								
        		int sem_val = semctl(semid, firstFreeTweet - 1, GETVAL);	// sprawdzam, czy semafor jest zajety
        		if(sem_val == 1){
					sem_op.sem_op = -1;
            		if(semop(semid, &sem_op, 1) == -1){
						printf("Blad dostepu do semafora!\n");
						exit(1);	
					}
            		tmp = 0;
				}
				else{								// jesli semafor jest zajety, to idziemy do nastepnego tweeta, bo obecny zostanie dodany
					firstFreeTweet++;
					*free_shm_addr = firstFreeTweet;
				}
			}
       	}	
		printf("Napisz co ci chodzi po glowie:\n");
        fgets(post, sizeof(post), stdin);						// pobieramy tresc posta i przypisujemy wszystkie informacje do odpowiedniego tweeta
		strncpy(tweets[firstFreeTweet - 1].message, post, strlen(post));
		strcpy(tweets[firstFreeTweet - 1].username, argv[2]);
		tweets[firstFreeTweet - 1].likes = 0;
		tweets[firstFreeTweet - 1].isFree = 0;
        sem_op.sem_op = 1; 								// proba zwolnienia semafora	
        if(semop(semid, &sem_op, 1) == -1){
			printf("Blad przy zwalnianiu semafora!\n");
        	exit(1);
        }
		firstFreeTweet++;
		*free_shm_addr = firstFreeTweet;
		printf("Dziekujemy za skorzystanie z serwisu Twitter 2.0!\n");
	} 
	else if(cmd == 'L'){									// obsluga polubien
    	printf("Ktory wpis chcesz polubic?\n");
		scanf("%d", &subCmd);
		if(subCmd >= firstFreeTweet){
			printf("Taki tweet nie istnieje :((\n");
			exit(1);
		}
		struct sembuf sem_op;                                   			// proba zajecia semafora wybranego tweeta
		sem_op.sem_num = subCmd - 1;
		sem_op.sem_op = -1;
		sem_op.sem_flg = 0;
		if(semop(semid, &sem_op, 1) == -1){
			printf("Blad dostepu do semafora! Sprobuj ponownie pozniej\n");
			exit(1);
		}
		tweets[subCmd - 1].likes++;
		sem_op.sem_op = 1;                        			                // proba zwolnienia semafora    
		if(semop(semid, &sem_op, 1) == -1){
            printf("Blad przy zwalnianiu semafora!\n");
			exit(1);
		}
		printf("Dziekujemy za skorzystanie z serwisu Twitter 2.0!\n");
	} 
    else{
        printf("Błąd! Nie rozpoznano takiej akcji!\n");
       	exit(1);
    }
	return 0;
}

