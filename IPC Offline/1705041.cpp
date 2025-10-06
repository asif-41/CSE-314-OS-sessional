#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <stdlib.h>
#include <vector>
#include <queue>
#include <random>
#include <chrono>
#include <cmath>
using namespace std;



/////////////////////////////////////////////////////////////////
//          INITIAL VALUES

struct Passenger;

int cur_time = 0;
int arrival_rate = 30;      //  30 passengers per 60 minutes.
int unit_time = 60;
int mult_time = 4;
int last_passenger_id = 1;
int lost_pass_rate = 3;

vector<Passenger *> passengers;
vector<pthread_t *> passenger_threads;

int kiosk_count;
int security_belt_count;
int security_belt_capacity;

int each_kiosk_time;
int sec_check_time;
int boarding_gate_time;
int vip_channel_time;

double average = ( ((double) arrival_rate) / unit_time );
int total_arrival = 0;

default_random_engine generator;
poisson_distribution<int> distribution(average);

chrono::time_point<chrono::system_clock> start;

chrono::duration<double> elapsed_seconds;

/////////////////////////////////////////////////////////////////

int get_current_time(){
    elapsed_seconds = chrono::system_clock::now() - start;
    int k = round(elapsed_seconds.count());

    return k;
}

struct Passenger{
    int id;
    int state;      //  0 airport, 1 waiting_kiosk, 2 kiosk_done
                    //  2 waiting_sec, 3 sec_done
                    //  3 waiting_boarding, 9 boarding_done_plane
                    //  4 waiting_vip_channel_left, 5 waiting_special_kiosk
                    //  6 special_kiosk_done_waiting_vip_channel_left
                    //  7 waiting_vip_channel_right
                    //  8 vip_waiting_boarding

    int passenger_times;
    int is_vip;     //  1 for vip
    pthread_mutex_t move;

    Passenger(int id, int is_vip){
        this->id = id;
        state = 0;
        passenger_times = get_current_time();
        this->is_vip = is_vip;

        pthread_mutex_init(&move, NULL);
        pthread_mutex_lock(&move);
    }
};



/////////////////////////////////////////////////////////////////
//          Semaphores

sem_t kiosk_empty_sem;
pthread_mutex_t kiosk_state_check_sem;
pthread_mutex_t *kiosk_state_change_sem;
int *kiosk_state;       //  kiosk_state[i] = 0 -> free, 1 -> occupied

sem_t *sec_available_sem;

pthread_mutex_t boarding_check_sem;

pthread_mutex_t special_kiosk_sem;

pthread_mutex_t print_mutex;



queue<Passenger *> left_waiting_queue;
queue<Passenger *> right_waiting_queue;

int channel_idle = 1;
int left_dir_count = 0;
int right_dir_count = 0;

pthread_mutex_t check_channel_avail_sem;
pthread_mutex_t try_move_right_sem;
pthread_mutex_t try_move_left_sem;

/////////////////////////////////////////////////////////////////




/////////////////////////////////////////////////////////////////
//          MAIN FUNCTIONS

void assign_kiosk(Passenger *p, char *s) {
    p->state = 1;
    sem_wait(&kiosk_empty_sem);

    pthread_mutex_lock(&kiosk_state_check_sem);
    int k = -1;
    for(int i=0; i<kiosk_count; i++) {
        if(kiosk_state[i] == 0) {
            k = i;
            break;
        }
    }
    pthread_mutex_lock(&kiosk_state_change_sem[k]);
    kiosk_state[k] = 1;
    pthread_mutex_unlock(&kiosk_state_change_sem[k]);
    pthread_mutex_unlock(&kiosk_state_check_sem);

    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s has started self-check in at kiosk %d at time %d\n\n", p->id, s, k+1, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    sleep(each_kiosk_time);
    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s has finished check in at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    pthread_mutex_lock(&kiosk_state_change_sem[k]);
    kiosk_state[k] = 0;
    pthread_mutex_unlock(&kiosk_state_change_sem[k]);

    sem_post(&kiosk_empty_sem);
    if(p->is_vip == 0) p->state = 2;
    else p->state = 4;
    sleep(1);
}

void assign_security_belt(Passenger *p, char *s){
    p->state = 2;
    int k = rand() % security_belt_count;

    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s has started waiting for security check in belt %d from time %d\n\n", p->id, s, k+1, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    sem_wait(& sec_available_sem[k]);
    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s has started the security check at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    sleep(sec_check_time);
    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s has crossed the security check at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    sem_post(& sec_available_sem[k]);
    p->state = 3;
    sleep(1);
}

void check_boarding_pass(Passenger *p, char *s){
    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s has started waiting to be boarded at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    pthread_mutex_lock(&boarding_check_sem);

    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s has started boarding the plane at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    int k = rand() % lost_pass_rate;
    sleep(boarding_gate_time);

    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    if(k < (lost_pass_rate-1)) printf("Passenger %d%s has boarded the plane at time %d\n\n", p->id, s, p->passenger_times);
    else printf("Passenger %d%s has noticed that he lost boarding pass at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    pthread_mutex_unlock(&boarding_check_sem);
    if(k < (lost_pass_rate-1)) p->state = 9;
    else {
        p->state = 7;
        sleep(1);
    }
}

void special_kiosk_check(Passenger *p, char *s){
    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s has started waiting at special kiosk at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    pthread_mutex_lock(&special_kiosk_sem);

    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s has started check in at special kiosk at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    sleep(each_kiosk_time);

    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s finished check in at special kiosk at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    pthread_mutex_unlock(&special_kiosk_sem);
    p->state = 6;
    sleep(1);
}

void vip_channel_left_to_right(Passenger *p, char *s){

    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s has started waiting at left stop of vip channel at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    pthread_mutex_lock(&check_channel_avail_sem);
    if(channel_idle == 1 || right_dir_count > 0){
        channel_idle = 0;
        right_dir_count++;
        pthread_mutex_unlock(&p->move);
    }
    else left_waiting_queue.push(p);
    pthread_mutex_unlock(&check_channel_avail_sem);

    pthread_mutex_lock(&p->move);

    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s has started moving left to right through vip channel at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    sleep(vip_channel_time);

    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s has reached right stop of vip channel at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    pthread_mutex_lock(&check_channel_avail_sem);
    right_dir_count--;
    if(right_dir_count == 0){
        channel_idle = 1;
        pthread_mutex_unlock(&try_move_left_sem);
    }
    pthread_mutex_unlock(&check_channel_avail_sem);

    p->state = 8;
    sleep(1);
}

void vip_channel_right_to_left(Passenger *p, char *s){

    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s has started waiting at right stop of vip channel at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    pthread_mutex_lock(&check_channel_avail_sem);
    if(channel_idle == 1 || (left_dir_count > 0 && left_waiting_queue.size() == 0)){
        channel_idle = 0;
        left_dir_count++;
        pthread_mutex_unlock(&p->move);
    }
    else right_waiting_queue.push(p);
    pthread_mutex_unlock(&check_channel_avail_sem);

    pthread_mutex_lock(&p->move);

    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s has started moving right to left through vip channel at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    sleep(vip_channel_time);

    pthread_mutex_lock(&print_mutex);
    p->passenger_times = get_current_time();
    printf("Passenger %d%s has reached special kiosk through vip channel at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    pthread_mutex_lock(&check_channel_avail_sem);
    left_dir_count--;
    if(left_dir_count == 0){
        channel_idle = 1;
        pthread_mutex_unlock(&try_move_right_sem);
    }
    pthread_mutex_unlock(&check_channel_avail_sem);

    p->state = 5;
    sleep(1);
}

void *passenger_propagator(void *arg){

    Passenger *p = (Passenger *) arg;

    //  ARRIVAL
    char *s = "";
    if(p->is_vip == 1) s = " (VIP) ";

    pthread_mutex_lock(&print_mutex);
    printf("Passenger %d%s has arrived at the airport at time %d\n\n", p->id, s, p->passenger_times);
    pthread_mutex_unlock(&print_mutex);

    //  KIOSK
    assign_kiosk(p, s);

    //  SECURITY BELT OR VIP
    if(p->state == 2) {
        assign_security_belt(p, s);
        check_boarding_pass(p, s);
    }
    else if(p->state == 4) {
        vip_channel_left_to_right(p, s);
        check_boarding_pass(p,s);
    }

    //  BOARDING PASS LOST
    if(p->state == 7){
        while(p->state != 9){
            vip_channel_right_to_left(p, s);
            special_kiosk_check(p, s);
            vip_channel_left_to_right(p, s);
            check_boarding_pass(p, s);
        }
    }
}

void *try_move_right(void *arg){
    while(true){
        pthread_mutex_lock(&try_move_right_sem);

        while(left_waiting_queue.size() != 0){

            pthread_mutex_lock(&check_channel_avail_sem);

            Passenger *p = left_waiting_queue.front();
            left_waiting_queue.pop();
            right_dir_count++;

            channel_idle = 0;
            pthread_mutex_unlock(&check_channel_avail_sem);

            pthread_mutex_unlock(&p->move);
        }
    }
}

void *try_move_left(void *arg){
    while(true){
        pthread_mutex_lock(&try_move_left_sem);

        while(right_waiting_queue.size() != 0){

            pthread_mutex_lock(&check_channel_avail_sem);

            Passenger *p = right_waiting_queue.front();
            right_waiting_queue.pop();
            left_dir_count++;

            channel_idle = 0;
            pthread_mutex_unlock(&check_channel_avail_sem);

            pthread_mutex_unlock(&p->move);
        }
    }
}

/////////////////////////////////////////////////////////////////






//////////////////////////////////////////////////////////////////
//          FUNDAMENTAL FUNCTIONS

void * passenger_generator(void *arg){

    while(cur_time < (mult_time * unit_time) ){

        int arrived = distribution(generator);
        total_arrival += arrived;

        pthread_mutex_lock(&print_mutex);
        for(int i=0; i<arrived; i++){
            Passenger *p = new Passenger(last_passenger_id, rand() % 2); //last_passenger_id % 2);
            pthread_t *pp = new pthread_t();

            passengers.push_back(p);
            passenger_threads.push_back(pp);

            last_passenger_id++;
            pthread_create(pp, NULL, passenger_propagator, (void *) p);
        }
        printf("%d passengers arrived at time %d, total_arrival: %d\n\n", arrived, get_current_time(), total_arrival);
        pthread_mutex_unlock(&print_mutex);

        sleep(1);
    }
}

void * time_propagator(void *arg){
    while(cur_time < (mult_time * unit_time) ){
        sleep(1);

        //pthread_mutex_lock(&print_mutex);
        cur_time++;
        //printf("Current time: %d\n", cur_time);
        //pthread_mutex_unlock(&print_mutex);
    }
}

void initialize_values(){

    //  Values
    scanf("%d %d %d", &kiosk_count, &security_belt_count, &security_belt_capacity);
    scanf("%d %d %d %d", &each_kiosk_time, &sec_check_time, &boarding_gate_time, &vip_channel_time);

    srand(time(0));

    //  Semaphores

    //  KIOSK SEMAPHORE
    pthread_mutex_init(&kiosk_state_check_sem, NULL);
    kiosk_state_change_sem = new pthread_mutex_t[kiosk_count];
    for(int i=0; i<kiosk_count; i++) pthread_mutex_init(&kiosk_state_change_sem[i], NULL);
    sem_init(&kiosk_empty_sem, 0, kiosk_count);

    kiosk_state = new int[kiosk_count];
    for(int i=0; i<kiosk_count; i++) kiosk_state[i] = 0;


    //  SECURITY BELT SEMAPHORE
    sec_available_sem = new sem_t[security_belt_count];
    for(int i=0; i<security_belt_count; i++) sem_init(& sec_available_sem[i], 0, security_belt_capacity);

    pthread_mutex_init(&boarding_check_sem, NULL);
    pthread_mutex_init(&special_kiosk_sem, NULL);
    pthread_mutex_init(&print_mutex, NULL);

    pthread_mutex_init(&check_channel_avail_sem, NULL);
    pthread_mutex_init(&try_move_left_sem, NULL);
    pthread_mutex_init(&try_move_right_sem, NULL);

    pthread_mutex_lock(&try_move_left_sem);
    pthread_mutex_lock(&try_move_right_sem);

    start = chrono::system_clock::now();
}

void free_values(){
    pthread_mutex_destroy(&kiosk_state_check_sem);
    for(int i=0; i<kiosk_count; i++) pthread_mutex_destroy(&kiosk_state_change_sem[i]);
    sem_destroy(&kiosk_empty_sem);
    for(int i=0; i<security_belt_count; i++) sem_destroy(&sec_available_sem[i]);
    pthread_mutex_destroy(&boarding_check_sem);
    pthread_mutex_destroy(&special_kiosk_sem);
    pthread_mutex_destroy(&print_mutex);

    pthread_mutex_destroy(&check_channel_avail_sem);
    pthread_mutex_destroy(&try_move_left_sem);
    pthread_mutex_destroy(&try_move_right_sem);
}

/////////////////////////////////////////////////////////////////////




//      CMD
//      g++ -pthread -o hehe offline.cpp
//      ./hehe inp.txt out.txt





int main(int argc, char **arg){

    if(argc < 3) return 0;

    freopen(arg[1], "r", stdin);
    freopen(arg[2], "w", stdout);

    initialize_values();

    pthread_t time_thread;
    pthread_t passenger_generator_thread;
    pthread_t right_move_thread, left_move_thread;

    pthread_create(&time_thread, NULL, time_propagator, NULL);
    pthread_create(&right_move_thread, NULL, try_move_right, NULL);
    pthread_create(&left_move_thread, NULL, try_move_left, NULL);
    sleep(1);
    pthread_create(&passenger_generator_thread, NULL, passenger_generator, NULL);

    pthread_join(time_thread, NULL);
    free_values();

return 0;
}
