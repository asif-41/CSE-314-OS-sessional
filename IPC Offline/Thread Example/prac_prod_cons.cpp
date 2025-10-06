#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <semaphore.h>
#include <queue>
using namespace std;

sem_t empty;
sem_t full;
pthread_mutex_t mutex;
queue<int> q;

void * producer(void * arg){
    printf("%s\n", (char *) arg);

    for(int i=1; i<=10; i++){
        int item = i;

        sem_wait(&empty);

        pthread_mutex_lock(&mutex);
        printf("Producer produced item %d.\n", item);
        q.push(item);
        pthread_mutex_unlock(&mutex);

        sem_post(&full);

        sleep(1);
    }

}

void * consumer(void * arg){
    printf("%s\n", (char *) arg);

    for(int i=1; i<10; i++){

        sem_wait(&full);

        pthread_mutex_lock(&mutex);
        int item = q.front();
        q.pop();
        printf("Consumer consumed item %d.\n", item);
        pthread_mutex_unlock(&mutex);

        sem_post(&empty);

        sleep(3);
    }
}




int main(){

    pthread_mutex_init(&mutex, NULL);
    sem_init(&empty, 0, 3);
    sem_init(&full, 0, 0);

    pthread_t prod;
    pthread_t cons;

    char *msg_prod = "I am producer";
    char *msg_cons = "I am consumer";

    pthread_create(&prod, NULL, producer, (void *) msg_prod);
    pthread_create(&prod, NULL, consumer, (void *) msg_cons);

    pthread_exit(NULL);
    pthread_mutex_destroy(&mutex);
    sem_destroy(&empty);
    sem_destroy(&full);

return 0;
}
