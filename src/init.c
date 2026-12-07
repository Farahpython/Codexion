#include <stdlib.h>
#include "includes/structs.h"

int init_scheduler(t_scheduler *scheduler, int total_coders)
{
    scheduler->size = 0;
    scheduler->capacity = total_coders;
    scheduler->requests = malloc(sizeof(t_request) * scheduler->capacity);

    if (!scheduler->requests)
        return (0);

    if (pthread_mutex_init(&scheduler->mutex, NULL) != 0)
        return (0);
    if (pthread_cond_init(&scheduler->cond, NULL) != 0)
        return (0);
    memset(scheduler->requests, 0,
        sizeof(t_request) * scheduler->capacity);
    return (1);
}

void init_request(t_request *request, t_coder *coder)
{
    request->coder = coder;
    request->arrival_time = timeInMilliseconds();
    request->deadline = ...;
}
