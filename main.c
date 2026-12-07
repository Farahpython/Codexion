#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "includes/structs.h"
#include <pthread.h>
#include <time.h>

pthread_mutex_t mutex;

long long timeInMilliseconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (((long long)ts.tv_sec)*1000)+(ts.tv_nsec/1000000);
}

void submit_request(t_scheduler *scheduler, t_request *request) {
    pthread_mutex_lock(&scheduler->mutex);
    insert_request(scheduler, request);
    pthread_mutex_unlock(&scheduler->mutex);
}

void* take_dongle(void *arg) {
    t_request request;
    t_coder *coder = (t_coder *)arg;
    init_request(&request, coder);
    submit_request(coder->simulation->scheduler, &request);
    return NULL;
}

int main(int argc, char* argv[]) {
    long long start_time;
    start_time = timeInMilliseconds();
    // sets # of coders from argv[1] 
    int coders = atoi(argv[1]);
    // Array of threads
    pthread_t th[coders];
    pthread_mutex_init(&mutex, NULL);
    t_scheduler scheduler;
    t_coder *coders_data[coders];
    init_scheduler(&scheduler, coders);
    scheduler.policy = FIFO;
    int i;
    for (i = 0; i < coders; i++) {
        // each coder has dynamically allocated memory 
        t_coder *coder = malloc(sizeof(t_coder));
        if (!coder) {
            perror("Failed to allocate memory for coder");
            return 1;
        }
        coders_data[i] = coder;
        coder->id = i;
        coder->dongles_held = 0;
        coder->total_coders = coders;
        coder->start_time = start_time;
        coder->granted = 0;
        if (pthread_create(&th[i], NULL, &take_dongle, coder) != 0) {
            perror("Failed to create thread");
            return 1;
        }
    }
    for (i = 0; i < coders; i++) {
        if (pthread_join(th[i], NULL) != 0) {
            return 2;
        }
    }
    for (i = 0; i < coders; i++)
    {
        free(coders_data[i]);
    }
    pthread_mutex_destroy(&mutex);
    return 0;
}              
