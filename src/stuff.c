#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "includes/structs.h"
#include "includes/codexion.h"
#include <pthread.h>
#include <time.h>

int are_dongles_available(t_coder *coder)
{
	if (coder->left_dongle->is_taken == 0 && coder->right_dongle->is_taken == 0)
		return (1);
	if (calculate_dongle_cooldown(coder) > 0)
        return (0);
	else
		return (0);
}

int reserve_dongles(t_coder *coder)
{
	if (are_dongles_available(coder))
	{
		coder->left_dongle->is_taken = 1;
		coder->right_dongle->is_taken = 1;
		return (1);
	}
	else
		return (0);
}

void release_dongles(t_coder *coder)
{
    t_scheduler *scheduler = coder->simulation->scheduler;
	pthread_mutex_lock(&scheduler->mutex);
    coder->left_dongle->is_taken = 0;
    coder->right_dongle->is_taken = 0;
    coder->left_dongle->last_release_time = timeInMilliseconds();
    coder->right_dongle->last_release_time = timeInMilliseconds();
	pthread_cond_broadcast(&scheduler->request_cond);
    pthread_mutex_unlock(&scheduler->mutex);
}

void start_compiling(t_coder *coder) { 
	coder->state = COMPILING;
	coder->last_compile_start = timeInMilliseconds();
}

void start_debugging(t_coder *coder) { 
	coder->state = DEBUGGING;
	coder->last_debug_start = timeInMilliseconds();
}

void start_refactoring(t_coder *coder) { 
	coder->state = REFACTORING;
	coder->last_refactor_start = timeInMilliseconds();
}

void perform_activity(t_coder *coder, t_coder_state activity)
{
    // Perform the activity.
    if (activity == COMPILING) {
		start_compiling(coder);
	    printf("%lld %d is compiling\n", timeInMilliseconds() - coder->simulation->start_time, coder->id);
	    usleep(coder->simulation->time_to_compile * 1000);
	}
	else if (activity == DEBUGGING) {
		start_debugging(coder);
	    printf("%lld %d is debugging\n", timeInMilliseconds() - coder->simulation->start_time, coder->id);
	    usleep(coder->simulation->time_to_debug * 1000);
	} 
	else if (activity == REFACTORING) {
		start_refactoring(coder);
	    printf("%lld %d is refactoring\n", timeInMilliseconds() - coder->simulation->start_time, coder->id);
	    usleep(coder->simulation->time_to_refactor * 1000);
		}
		release_dongles(coder);
}
	
	
