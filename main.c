#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "includes/structs.h"
#include <pthread.h>
#include <time.h>

long long timeInMilliseconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (((long long)ts.tv_sec)*1000)+(ts.tv_nsec/1000000);
}

int submit_request(t_scheduler *scheduler, t_request *request) {
    pthread_mutex_lock(&scheduler->mutex);
    if (insert_request(scheduler, request)) {
        pthread_mutex_unlock(&scheduler->mutex);
        return 1;
    }
    pthread_mutex_unlock(&scheduler->mutex);
    return 0;
}

void* take_dongle(void *arg) {
    t_request request;
    t_coder *coder = (t_coder *)arg;
    init_request(&request, coder);
    if (submit_request(coder->simulation->scheduler, &request)) {
        pthread_mutex_lock(&coder->simulation->scheduler->mutex);
        while (1) {
            t_request min_request = extract_min_request(coder->simulation->scheduler);
            if (min_request.coder == coder) {
                pthread_mutex_unlock(&coder->simulation->scheduler->mutex);
                perform_activity(coder, COMPILING);
                break;
            } else {
                insert_request(coder->simulation->scheduler, &min_request);
                pthread_cond_wait(&coder->simulation->scheduler->cond, &coder->simulation->scheduler->mutex);
            }
        }
    } else {
        printf("Failed to submit request for coder %d\n", coder->id);
    }
    return NULL;
}


int main(int argc, char* argv[]) {
    t_simulation simulation;
    simulation.start_time = timeInMilliseconds();
    // sets # of coders from argv[1] 
    int coders = atoi(argv[1]);
    simulation.total_coders = coders;
    // initialize the scheduler, the mutex, and the threads.
    pthread_t th[coders];
    t_scheduler scheduler;
    if (!init_scheduler(&scheduler, coders)) {
        perror("Failed to initialize scheduler");
        return 1;
    }
    if (!init_dongles(&simulation.dongles, simulation.total_coders)) {
        free_scheduler(&scheduler);
        perror("Failed to initialize dongles");
        return 1;
    }
    t_coder *coders_data[coders];
    scheduler.policy = FIFO;
    int i;
    int created_threads;
    created_threads = 0;
    for (i = 0; i < coders; i++) {
        if (!init_and_allocate_coder(&coders_data[i], i, &simulation)) {
            int j = 0;
            while (j < created_threads)
            {
                pthread_join(th[j], NULL);
                j++;
            }
            free_all(coders_data, &simulation, &scheduler, i);
            perror("Failed to allocate memory for coder");
            return 1;
        }
        if (pthread_create(&th[i], NULL, &take_dongle, coders_data[i]) != 0) {
            int j = 0;
            while (j < created_threads)
            {
                pthread_join(th[j], NULL);
                j++;
            }
            free_all(coders_data, &simulation, &scheduler, i + 1);
            perror("Failed to create thread");
            return 1;
        }
        created_threads++;
    }
    
    for (i = 0; i < coders; i++) {
        if (pthread_join(th[i], NULL) != 0) {
            return 2;
        }
    }
    free_all(coders_data, &simulation, &scheduler, coders);
    return 0;
}              
