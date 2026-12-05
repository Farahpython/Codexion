#include <stdio.h>

void swap(t_request* request1, t_request* request2)
{
    t_request temp;
    temp = *request1;
    *request1 = *request2;
    *request2 = temp;
}

void insert_request(t_scheduler *scheduler, t_request* request)
{
    int index;
    int parent;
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
