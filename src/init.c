#include "includes/codexion.h"
#include "includes/structs.h"
#include <stdlib.h>

int	init_runtime(t_runtime *runtime, int total_coders)
{
	runtime->threads = malloc(sizeof(pthread_t) * total_coders);
	if (!runtime->threads)
		return (0);
	runtime->coders = malloc(sizeof(t_coder *) * total_coders);
	if (!runtime->coders)
	{
		free(runtime->threads);
		return (0);
	}
	runtime->created_threads = 0;
	runtime->initialized_coders = 0;
	runtime->scheduler_created = 0;
	return (1);
}

int	init_scheduler(t_scheduler *scheduler, int total_coders)
{
	scheduler->size = 0;
	scheduler->capacity = total_coders;
	scheduler->requests = malloc(sizeof(t_request) * scheduler->capacity);
	if (!scheduler->requests)
		return (0);
	if (pthread_mutex_init(&scheduler->mutex, NULL) != 0)
	{
		free(scheduler->requests);
		scheduler->requests = NULL;
		return (0);
	}
	if (pthread_cond_init(&scheduler->request_cond, NULL) != 0)
	{
		pthread_mutex_destroy(&scheduler->mutex);
		free(scheduler->requests);
		scheduler->requests = NULL;
		return (0);
	}
	if (pthread_cond_init(&scheduler->grant_cond, NULL) != 0)
	{
		pthread_cond_destroy(&scheduler->request_cond);
		pthread_mutex_destroy(&scheduler->mutex);
		free(scheduler->requests);
		scheduler->requests = NULL;
		return (0);
	}
	return (1);
}

void	init_request(t_request *request, t_coder *coder)
{
	request->coder = coder;
	request->arrival_time = timeInMilliseconds();
	pthread_mutex_lock(&coder->state_mutex);
	request->deadline = coder->last_compile_start
		+ coder->simulation->time_to_burnout;
	pthread_mutex_unlock(&coder->state_mutex);
}

int	init_dongles(t_dongle **dongles, int total_coders,
		long long dongle_cooldown)
{
	int	i;

	*dongles = malloc(sizeof(t_dongle) * total_coders);
	if (!*dongles)
		return (0);
	i = 0;
	while (i < total_coders)
	{
		(*dongles)[i].is_taken = 0;
		(*dongles)[i].last_release_time = timeInMilliseconds()
			- dongle_cooldown;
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

int	init_and_allocate_coder(t_coder **coder, int id, t_simulation *simulation)
{
	*coder = malloc(sizeof(t_coder));
	if (!*coder)
		return (0);
	(*coder)->id = id;
	(*coder)->granted = 0;
	(*coder)->dongles_held = 0;
	(*coder)->state = COMPILING;
	(*coder)->simulation = simulation;
	(*coder)->last_compile_start = simulation->start_time;
	(*coder)->last_debug_start = simulation->start_time;
	(*coder)->last_refactor_start = simulation->start_time;
	(*coder)->compile_count = 0;
	(*coder)->left_dongle = &simulation->dongles[id];
	(*coder)->right_dongle = &simulation->dongles[(id + 1)
		% simulation->total_coders];
	if (pthread_mutex_init(&(*coder)->state_mutex, NULL) != 0)
	{
		free(*coder);
		*coder = NULL;
		return (0);
	}
	return (1);
}