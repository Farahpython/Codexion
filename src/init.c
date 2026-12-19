/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/19 09:58:32 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/19 09:58:36 by fadarwis         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "includes/codexion.h"
#include "includes/structs.h"
#include <stdlib.h>

static int	init_scheduler_sync(t_scheduler *scheduler)
{
	if (pthread_mutex_init(&scheduler->mutex, NULL) != 0)
		return (0);
	if (pthread_cond_init(&scheduler->request_cond, NULL) != 0)
		return (pthread_mutex_destroy(&scheduler->mutex), 0);
	if (pthread_cond_init(&scheduler->grant_cond, NULL) != 0)
	{
		pthread_cond_destroy(&scheduler->request_cond);
		pthread_mutex_destroy(&scheduler->mutex);
		return (0);
	}
	return (1);
}

int	init_scheduler(t_scheduler *scheduler, int total_coders)
{
	scheduler->size = 0;
	scheduler->capacity = total_coders;
	scheduler->requests = malloc(sizeof(t_request) * total_coders);
	if (!scheduler->requests)
		return (0);
	if (!init_scheduler_sync(scheduler))
	{
		free(scheduler->requests);
		scheduler->requests = NULL;
		return (0);
	}
	return (1);
}

void	init_request(t_request *request, t_coder *coder)
{
	request->coder = coder;
	request->arrival_time = time_in_milliseconds();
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
		(*dongles)[i].last_release_time = time_in_milliseconds()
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
