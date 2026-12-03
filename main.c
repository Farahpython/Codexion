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

void* take_dongle(void *arg) {
    t_coder *coder = (t_coder *)arg;
    int total_coders = coder -> total_coders;
    for (int i = 0; i < total_coders; i++)
    {
        // critical section
        pthread_mutex_lock(&mutex);
        printf("%lld %d has taken a dongle\n", timeInMilliseconds() - coder -> start_time, coder->id);
        pthread_mutex_unlock(&mutex);
    }
    free(coder);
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
    int i;
    for (i = 0; i < coders; i++) {
        // each coder has dynamically allocated memory 
        t_coder *coder = malloc(sizeof(t_coder));
        coder->id = i;
        coder->dongles_held = 0;
        coder->total_coders = coders;
        coder->start_time = start_time;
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
    pthread_mutex_destroy(&mutex);
    return 0;
}              
