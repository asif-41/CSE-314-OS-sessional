#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <semaphore.h>

sem_t sem_bin;
pthread_mutex_t bin_sem;

void * thread_func(void *arg){
    int id = *( (int *) arg );
    for(int i=0; i<5; i++){

        //pthread_mutex_lock(&bin_sem);
        sem_wait(&sem_bin);
        printf("In thread %d: %d\n", id, i);
        //pthread_mutex_unlock(&bin_sem);
        sem_post(&sem_bin);

        if(id == 1) sleep(1);
        else sleep(2);
    }

}

int main(){

    //pthread_mutex_init(&bin_sem, NULL);
    sem_init(&sem_bin, 0, 1);

    int k1 = 1;
    pthread_t t1;
    pthread_create(&t1, NULL, thread_func, (void *) &k1);

    int k2 = 2;
    pthread_t t2;
    pthread_create(&t2, NULL, thread_func, (void *) &k2);

    pthread_exit(NULL);
    //pthread_mutex_destroy(&bin_sem);
    sem_destroy(&sem_bin);

return 0;
}



//
//void* func1(void *arg){
//
//    for(int i=0; i<5; i++){
//        printf("In thread 1, i: %d\n", i);
//        sleep(3);
//    }
//}
//
//void* func2(void *arg1){
//    for(int i=0; i<5; i++){
//        printf("In thread 2, i: %d\n", i);
//        sleep(2);
//    }
//    pthread_t *temp = (pthread_t *) arg1;
//    pthread_cancel(*temp);
//}
//
//int main(){
//
//    pthread_t t1;
//    pthread_t t2;
//
//    pthread_create(&t1, NULL, func1, NULL);
//    pthread_create(&t2, NULL, func2, (void *) &t1);
//
//    pthread_join(t1, NULL);
//    printf("1 shesh");
//    pthread_join(t2, NULL);
//    printf("2 shesh");
//
//return 0;
//}
