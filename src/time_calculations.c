#include "includes/codexion.h"
#include "includes/structs.h"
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

long long get_min_cooldown(t_scheduler *scheduler)
{
    long long min_cooldown;
    long long cooldown;
    t_coder *coder;
    int i;

    min_cooldown = -1;
    i = 0;
    while (i < scheduler->size)
    {
        coder = scheduler->requests[i].coder;

        if (coder->id % 2)
        {
            pthread_mutex_lock(&coder->right_dongle->mutex);
            if (coder->left_dongle != coder->right_dongle)
                pthread_mutex_lock(&coder->left_dongle->mutex);
        }
        else
        {
            pthread_mutex_lock(&coder->left_dongle->mutex);
            if (coder->left_dongle != coder->right_dongle)
                pthread_mutex_lock(&coder->right_dongle->mutex);
        }

        if (!coder->left_dongle->is_taken
            && !coder->right_dongle->is_taken)
        {
            cooldown = calculate_dongle_cooldown(coder);
            if (cooldown > 0
                && (min_cooldown == -1 || cooldown < min_cooldown))
                min_cooldown = cooldown;
        }

        if (coder->left_dongle != coder->right_dongle)
        {
            if (coder->id % 2)
            {
                pthread_mutex_unlock(&coder->left_dongle->mutex);
                pthread_mutex_unlock(&coder->right_dongle->mutex);
            }
            else
            {
                pthread_mutex_unlock(&coder->right_dongle->mutex);
                pthread_mutex_unlock(&coder->left_dongle->mutex);
            }
        }
        else
            pthread_mutex_unlock(&coder->left_dongle->mutex);

        i++;
    }
    return (min_cooldown);
}

int get_timeout(struct timespec *timeout, long long cooldown)
{
    if (clock_gettime(CLOCK_REALTIME, timeout) != 0)
        return (0);

    timeout->tv_sec += cooldown / 1000;
    timeout->tv_nsec += (cooldown % 1000) * 1000000;

    if (timeout->tv_nsec >= 1000000000)
    {
        timeout->tv_sec++;
        timeout->tv_nsec -= 1000000000;
    }
    return (1);
}