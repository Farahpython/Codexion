#include <stdio.h>
#include "includes/structs.h"

void swap(t_request* request1, t_request* request2)
{
    t_request temp;
    temp = *request1;
    *request1 = *request2;
    *request2 = temp;
}

int insert_request(t_scheduler *scheduler, t_request* request)
{
    int index;
    int parent;
    // full heap
    if (scheduler->size == scheduler->capacity)
    {
            return (0);
    }
    index = scheduler -> size;
    scheduler->requests[index] = *request;
    scheduler ->size++;
    while (index > 0)
    {
        parent = (index - 1) / 2;

        if (!has_higher_priority(
                &scheduler->requests[index],
                &scheduler->requests[parent],
                scheduler->policy))
            break;

        swap(&scheduler->requests[index],
            &scheduler->requests[parent]);
        index = parent;
    }
    return (1);
}

t_request extract_min_request(t_scheduler *scheduler)
{
    if (scheduler->size == 0)
    {
        t_request empty_request;
        empty_request.coder = NULL;
        empty_request.arrival_time = -1;
        empty_request.deadline = -1;
        return (empty_request);
    }
    t_request min_request;
    min_request = scheduler->requests[0];
    scheduler->requests[0] = scheduler->requests[scheduler->size - 1];
    scheduler->size--;
    if (scheduler->size > 1)
    {
        heapify_down(scheduler);
    }
    return (min_request);
}
