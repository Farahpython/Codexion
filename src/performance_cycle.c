/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   performance_cycle.c                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/16 14:14:17 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/16 14:17:26 by fadarwis         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "includes/codexion.h"
#include "includes/structs.h"
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

void	log_action(t_simulation *simulation, int coder_id, const char *message)
{
	long long	timestamp;

	if (!simulation->is_log_mutex_initialized)
		return ;
	pthread_mutex_lock(&simulation->log_mutex);
	timestamp = time_in_milliseconds() - simulation->start_time;
	printf("%lld %d %s\n", timestamp, coder_id, message);
	pthread_mutex_unlock(&simulation->log_mutex);
}

int	has_more_compiles(t_coder *coder)
{
	int	compile_count;

	pthread_mutex_lock(&coder->state_mutex);
	compile_count = coder->compile_count;
	pthread_mutex_unlock(&coder->state_mutex);
	return (compile_count < coder->simulation->number_of_compiles_required);
}

void	perform_activity(t_coder *coder, t_coder_state activity)
{
	long long	deadline;

	if (activity == COMPILING)
	{
		start_compiling(coder);
		deadline = coder->last_compile_start
			+ coder->simulation->time_to_compile;
		log_action(coder->simulation, coder->id, "is compiling");
		usleep(coder->simulation->time_to_compile * 1000);
		wait_until(deadline);
		release_dongles(coder);
	}
	else if (activity == DEBUGGING)
	{
		start_debugging(coder);
		log_action(coder->simulation, coder->id, "is debugging");
		usleep(coder->simulation->time_to_debug * 1000);
	}
	else if (activity == REFACTORING)
	{
		start_refactoring(coder);
		log_action(coder->simulation, coder->id, "is refactoring");
		usleep(coder->simulation->time_to_refactor * 1000);
	}
}

int	perform_coder_cycle(t_coder *coder)
{
	perform_activity(coder, COMPILING);
	if (!is_simulation_running(coder->simulation))
		return (0);
	perform_activity(coder, DEBUGGING);
	if (!is_simulation_running(coder->simulation))
		return (0);
	perform_activity(coder, REFACTORING);
	pthread_mutex_lock(&coder->state_mutex);
	coder->compile_count++;
	pthread_mutex_unlock(&coder->state_mutex);
	return (1);
}

void	*take_dongle(void *arg)
{
	t_request	request;
	t_coder		*coder;
	t_scheduler	*scheduler;

	coder = (t_coder *)arg;
	scheduler = coder->simulation->scheduler;
	while (has_more_compiles(coder))
	{
		init_request(&request, coder);
		if (!submit_request(scheduler, &request))
			return (NULL);
		pthread_mutex_lock(&scheduler->mutex);
		while (!coder->granted && coder->simulation->is_running)
			pthread_cond_wait(&scheduler->grant_cond, &scheduler->mutex);
		if (!coder->simulation->is_running)
		{
			pthread_mutex_unlock(&scheduler->mutex);
			return (NULL);
		}
		coder->granted = 0;
		pthread_mutex_unlock(&scheduler->mutex);
		if (!perform_coder_cycle(coder))
			return (NULL);
	}
	return (NULL);
}
