#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "includes/codexion.h"
#include "includes/structs.h"
#include <pthread.h>
#include <time.h>

long long timeInMilliseconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (((long long)ts.tv_sec)*1000)+(ts.tv_nsec/1000000);
}


void *take_dongle(void *arg)
{
    t_request request;
    t_coder *coder = (t_coder *)arg;
    t_scheduler *scheduler = coder->simulation->scheduler;
    init_request(&request, coder);
    if (submit_request(scheduler, &request))
    {
        pthread_mutex_lock(&scheduler->mutex);
        while (coder->granted == 0)
            pthread_cond_wait(&scheduler->grant_cond,
                              &scheduler->mutex);
        // Reset granted flag for future requests
        coder->granted = 0;
        pthread_mutex_unlock(&scheduler->mutex);
        perform_activity(coder, COMPILING);
    }
    else
        printf("Failed to submit request for coder %d\n", coder->id);

    return (NULL);
}


void *start_scheduler(void *arg)
{
    t_scheduler *scheduler = (t_scheduler *)arg;
    while (1)
    {
        t_request request;
        pthread_mutex_lock(&scheduler->mutex);
        while (scheduler->size == 0 && scheduler->simulation->is_running)
            pthread_cond_wait(&scheduler->request_cond,
                              &scheduler->mutex);
        if (!scheduler->simulation->is_running)
        {
            pthread_mutex_unlock(&scheduler->mutex);
            break;
        }
        select_request(scheduler, &request);
        pthread_mutex_unlock(&scheduler->mutex);
    }
    return (NULL);
}

int main(int argc, char* argv[]) {
    (void)argc;
    t_simulation simulation;
    simulation.start_time = timeInMilliseconds();
    // sets # of coders from argv[1] 
    int coders = atoi(argv[1]);
    simulation.total_coders = coders;
    // initialize the scheduler, the mutex, and the threads.
    pthread_t th[coders];
    pthread_t scheduler_thread;
    t_scheduler scheduler;
    if (!init_scheduler(&scheduler, coders)) {
        perror("Failed to initialize scheduler");
        return 1;
    }
    
    simulation.scheduler = &scheduler;
    simulation.is_running = 1;
    if (!init_dongles(&simulation.dongles, simulation.total_coders)) {
        free_scheduler(&scheduler);
        perror("Failed to initialize dongles");
        return 1;
    }
    t_coder *coders_data[coders];
    scheduler.policy = FIFO;
    if (pthread_create(&scheduler_thread, NULL,
                   &start_scheduler, &scheduler) != 0)
    {
        perror("Failed to create scheduler thread");
        return (1);
    }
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
    pthread_mutex_lock(&scheduler.mutex);
    simulation.is_running = 0;
    pthread_cond_signal(&scheduler.request_cond);
    pthread_mutex_unlock(&scheduler.mutex);
    pthread_join(scheduler_thread, NULL);
    free_all(coders_data, &simulation, &scheduler, coders);
    return 0;
}              
