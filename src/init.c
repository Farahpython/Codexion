#include <stdlib.h>
#include "includes/structs.h"
#include "codexion.h"

int init_scheduler(t_scheduler *scheduler, int total_coders)
{
    
    scheduler->size = 0;
    scheduler->capacity = total_coders;
    scheduler->requests = malloc(sizeof(t_request) * scheduler->capacity);

    if (!scheduler->requests){
        return (0);
    }

    if (pthread_mutex_init(&scheduler->mutex, NULL) != 0)
    {
        free(scheduler->requests);
        scheduler->requests = NULL;
        return (0);
    }
    if (pthread_cond_init(&scheduler->cond, NULL) != 0)
    {
        pthread_mutex_destroy(&scheduler->mutex);
        free(scheduler->requests);
        scheduler->requests = NULL;
        return (0);
    }
    return (1);
}

void init_request(t_request *request, t_coder *coder)
{
    request->coder = coder;
    request->arrival_time = timeInMilliseconds();
    request->deadline = ...;
}

int init_dongles(t_dongle **dongles, int total_coders)
{
    int i;
    *dongles = malloc(sizeof(t_dongle) * total_coders);
    if (!*dongles)
        return (0);
    i = 0;
    while (i < total_coders)
    {
        (*dongles)[i].is_taken = 0;
        (*dongles)[i].last_release_time = timeInMilliseconds();

        if (pthread_mutex_init(&(*dongles)[i].mutex, NULL) != 0)
        {
            while (i > 0)
            {
                i--;
                pthread_mutex_destroy(&(*dongles)[i].mutex);
            }
            free(*dongles);
            *dongles = NULL;
            return (0);
        }
        i++;
    }
    return (1);
}

void init_simulation(t_simulation *simulation, int total_coders,
     long long time_to_compile, long long time_to_debug, long long time_to_refactor)
{
    simulation->total_coders = total_coders;
    simulation->time_to_compile = time_to_compile;
    simulation->time_to_debug = time_to_debug;
    simulation->time_to_refactor = time_to_refactor;
}

int init_and_allocate_coder(t_coder **coder, int id, t_simulation *simulation)
{
    *coder = malloc(sizeof(t_coder));
    if (!*coder)
        return 0;
    (*coder)->id = id;
    (*coder)->granted = 0;
    (*coder)->dongles_held = 0;
    (*coder)->state = COMPILING;
    (*coder)->simulation = simulation;
    (*coder)->last_compile_start = simulation->start_time;
    return 1;
}