#include <stdio.h>
#include "includes/structs.h"
#include "includes/codexion.h"
#include <stdlib.h>

void swap(t_request* request1, t_request* request2)
{
    t_request temp;
    temp = *request1;
    *request1 = *request2;
    *request2 = temp;
}

int first_in_first_out(t_request* request1, t_request* request2)
{
    if (request1->arrival_time < request2->arrival_time)
        return 1;
    else if (request1->arrival_time == request2->arrival_time)
    {
        if (request1->deadline < request2->deadline)
            return 1;
        else if (request1->deadline == request2->deadline && request1->coder->id < request2->coder->id)
            return 1;
        else
            return 0;
    }
    else
        return 0;
}

int earliest_deadline_first(t_request* request1, t_request* request2)
{
    if (request1->deadline < request2->deadline)
        return 1;
    else if (request1->deadline == request2->deadline)
    {
        if (request1->arrival_time < request2->arrival_time)
            return 1;
        else if (request1->arrival_time == request2->arrival_time && request1->coder->id < request2->coder->id)
            return 1;
        else
            return 0;
    }
    else
        return 0;
}

int has_higher_priority(t_request* request1, t_request* request2, t_scheduling_policy policy)
{
    if (policy == FIFO) // First In, First Out
    {
        return first_in_first_out(request1, request2);
    }

    else if (policy == EDF) // Earliest Deadline First
    {
        return earliest_deadline_first(request1, request2);
    }
    else
        return 0;
}

void heapify_down(t_scheduler *scheduler)
{
    int index = 0;
    int left_child, right_child, smallest;
    while (1)
    {
        left_child = 2 * index + 1;
        right_child = 2 * index + 2;
        smallest = index;
        if (left_child < scheduler->size &&
            has_higher_priority(
                &scheduler->requests[left_child],
                &scheduler->requests[smallest],
                scheduler->policy))
        {
            smallest = left_child;
        }
        if (right_child < scheduler->size &&
            has_higher_priority(
                &scheduler->requests[right_child],
                &scheduler->requests[smallest],
                scheduler->policy))
        {
            smallest = right_child;
        }
        if (smallest == index)
            break;
        swap(&scheduler->requests[index], &scheduler->requests[smallest]);
        index = smallest;
    }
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
    if (scheduler->size > 0)
    {
        heapify_down(scheduler);
    }
    return (min_request);
}


int select_request(t_scheduler *scheduler, t_request *request)
{
    t_request *blocked_requests;
    int blocked_count;
    int granted_count;
    int i;
    long long timestamp;

    blocked_requests = malloc(sizeof(t_request) * scheduler->capacity);
    if (!blocked_requests)
        return (-1);

    blocked_count = 0;
    granted_count = 0;

    while (scheduler->size > 0)
    {
        *request = extract_min_request(scheduler);

        if (reserve_dongles(request->coder))
        {
            request->coder->granted = 1;
            request->coder->dongles_held = 2;
            timestamp = timeInMilliseconds()
                - request->coder->simulation->start_time;
            printf("%lld %d has taken a dongle\n",
                timestamp, request->coder->id);
            printf("%lld %d has taken a dongle\n",
                timestamp, request->coder->id);
            granted_count++;
            pthread_cond_broadcast(&scheduler->grant_cond);
        }
        else
            blocked_requests[blocked_count++] = *request;
    }

    i = 0;
    while (i < blocked_count)
    {
        if (!insert_request(scheduler, &blocked_requests[i]))
        {
            free(blocked_requests);
            return (-1);
        }
        i++;
    }

    free(blocked_requests);
    return (granted_count);
}

