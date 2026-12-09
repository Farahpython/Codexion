#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "includes/structs.h"
#include "includes/codexion.h"
#include <pthread.h>
#include <time.h>

void perform_activity(t_coder *coder, t_coder_state activity)
{
	// Acquire the dongles.
    if (coder -> id % 2)
	{
		pthread_mutex_lock(&coder->right_dongle->mutex);
		printf("%lld %d has taken a dongle\n", timeInMilliseconds() - coder -> simulation->start_time, coder->id);
		pthread_mutex_lock(&coder->left_dongle->mutex);
		printf("%lld %d has taken a dongle\n", timeInMilliseconds() - coder -> simulation->start_time, coder->id);
    }
	else
	{
		pthread_mutex_lock(&coder->left_dongle->mutex);
		printf("%lld %d has taken a dongle\n", timeInMilliseconds() - coder -> simulation->start_time, coder->id);
		pthread_mutex_lock(&coder->right_dongle->mutex);
		printf("%lld %d has taken a dongle\n", timeInMilliseconds() - coder -> simulation->start_time, coder->id);
    }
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
		pthread_mutex_unlock(&coder->left_dongle->mutex);
		pthread_mutex_unlock(&coder->right_dongle->mutex);	
	}
	
	
