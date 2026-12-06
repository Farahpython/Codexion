#include <stdlib.h>
#include "includes/structs.h"

int init_scheduler(t_scheduler *scheduler, int total_coders)
{
    scheduler->size = 0;
    scheduler->capacity = total_coders;
    scheduler->requests = malloc(sizeof(t_request) * scheduler->capacity);

    if (!scheduler->requests)
        return (0);

    memset(scheduler->requests, 0,
        sizeof(t_request) * scheduler->capacity);
    return (1);
}
