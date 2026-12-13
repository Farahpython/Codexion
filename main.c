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

long long calculate_dongle_cooldown(t_coder *coder)
{
    long long current_time;
    long long left_remaining;
    long long right_remaining;

    current_time = timeInMilliseconds();

    left_remaining = coder->left_dongle->last_release_time
        + coder->simulation->dongle_cooldown - current_time;

    right_remaining = coder->right_dongle->last_release_time
        + coder->simulation->dongle_cooldown - current_time;

    if (left_remaining < 0)
        left_remaining = 0;
    if (right_remaining < 0)
        right_remaining = 0;

    return (left_remaining > right_remaining)
        ? left_remaining : right_remaining;
}

void *take_dongle(void *arg)
{
    t_request request;
    t_coder *coder = (t_coder *)arg;
    t_scheduler *scheduler = coder->simulation->scheduler;
    // Creates a request and submits it to the scheduler.
    init_request(&request, coder);
    if (submit_request(scheduler, &request))
    {
        pthread_mutex_lock(&scheduler->mutex);
        while (coder->granted == 0 && coder->simulation->is_running)
            pthread_cond_wait(&scheduler->grant_cond,
                              &scheduler->mutex);
        // Reset granted flag for future requests
        if (!coder->simulation->is_running)
        {
            pthread_mutex_unlock(&scheduler->mutex);
            return (NULL);
        }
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
    // continuously processes requests until the simulation stops
    while (1)
    {
        t_request request;
        pthread_mutex_lock(&scheduler->mutex);
        while (scheduler->size == 0 && scheduler->simulation->is_running)
        {
            pthread_cond_wait(&scheduler->request_cond,
                              &scheduler->mutex);
        }
        if (!scheduler->simulation->is_running)
        {
            pthread_mutex_unlock(&scheduler->mutex);
            break;
        }
        int result;
        result = select_request(scheduler, &request);
        if (result < 0)
        {
            scheduler->simulation->is_running = 0;
            pthread_cond_broadcast(&scheduler->grant_cond);
            pthread_cond_broadcast(&scheduler->request_cond);
            pthread_mutex_unlock(&scheduler->mutex);
            break;
        }
        if (result == 0)
            pthread_cond_wait(&scheduler->request_cond,
                            &scheduler->mutex);
        
        pthread_mutex_unlock(&scheduler->mutex);
    }
    return (NULL);
}

int start_simulation(t_simulation *simulation, t_scheduler *scheduler, int total_coders)
{
    simulation->start_time = timeInMilliseconds();
    simulation->is_running = 1;
    simulation->total_coders = total_coders;
    simulation->time_to_compile = 1000;
    simulation->time_to_debug = 500;
    simulation->time_to_refactor = 500;
    simulation->time_to_burnout = 10000;
    simulation->dongle_cooldown = 2000; // 2 seconds cooldown
    if (!init_scheduler(scheduler, total_coders)) {
        fprintf(stderr, "Failed to initialize scheduler\n");
        return (0);
    }
    simulation->scheduler = scheduler;
    scheduler->simulation = simulation;
    scheduler->policy = FIFO;
    if (!init_dongles(&simulation->dongles, simulation->total_coders, simulation->dongle_cooldown)) {
        free_scheduler(scheduler);
        fprintf(stderr, "Failed to initialize dongles\n");
        return (0);
    }
    return (1);
}

int create_scheduler_thread(t_scheduler *scheduler, pthread_t *scheduler_thread)
{
    // Create the scheduler thread
    if (pthread_create(scheduler_thread, NULL,
                   start_scheduler, scheduler) != 0)
    {
        perror("Failed to create scheduler thread");
        return (0);
    }
    return (1);
}


int allocate_init_create_assign(t_simulation *simulation,
    t_coder **coders, pthread_t *th, int total_coders,
    int *created_threads, int *initialized_coders)
{
    int i;

    *created_threads = 0;
    *initialized_coders = 0;
    i = 0;
    while (i < total_coders)
    {
        if (!init_and_allocate_coder(&coders[i], i, simulation))
        {
            perror("Failed to allocate memory for coder");
            return (0);
        }
        (*initialized_coders)++;

        if (pthread_create(&th[i], NULL, take_dongle,
                coders[i]) != 0)
        {
            fprintf(stderr, "Failed to create coder thread %d\n", i);
            return (0);
        }
        (*created_threads)++;
        i++;
    }
    
    return (1);
}


void shutdown_simulation(t_simulation *simulation, t_scheduler *scheduler,
     pthread_t scheduler_thread, t_coder **coders, int initialized_coders)
{
    pthread_mutex_lock(&scheduler->mutex);
    simulation->is_running = 0;
    pthread_cond_broadcast(&scheduler->request_cond);
    pthread_cond_broadcast(&scheduler->grant_cond);
    pthread_mutex_unlock(&scheduler->mutex);
    pthread_join(scheduler_thread, NULL);
    free_all(coders, simulation, scheduler, initialized_coders);
}

int main(int argc, char *argv[])
{
    int total_coders;
    int created_threads = 0;
    int initialized_coders = 0;

    if (argc != 2)
        return (1);

    total_coders = atoi(argv[1]);

    t_simulation simulation;
    t_scheduler scheduler;
    pthread_t scheduler_thread;
    pthread_t th[total_coders];
    t_coder *coder_data[total_coders];

    simulation.scheduler = &scheduler;
    if (!start_simulation(&simulation, &scheduler, total_coders))
    {
        fprintf(stderr, "Failed to start simulation\n");
        return (1);
    }

    if (!create_scheduler_thread(simulation.scheduler,
            &scheduler_thread))
    {
        free_all(NULL, &simulation, simulation.scheduler, 0);
        return (1);
    }

    if (!allocate_init_create_assign(&simulation, coder_data, th,
            total_coders, &created_threads, &initialized_coders))
    {
        shutdown_simulation(&simulation, simulation.scheduler,
            scheduler_thread, coder_data, initialized_coders);
        return (1);
    }

    int i = 0;
    while (i < created_threads)
    {
        pthread_join(th[i], NULL);
        i++;
    }
    shutdown_simulation(&simulation, simulation.scheduler,
        scheduler_thread, coder_data, initialized_coders);

    return (0);
}            
