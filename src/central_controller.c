/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   central_controller.c                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/16 14:46:46 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/16 14:48:37 by fadarwis         ###   ########.fr       */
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

int	create_scheduler_thread(t_scheduler *scheduler, pthread_t *scheduler_thread)
{
	if (pthread_create(scheduler_thread, NULL, start_scheduler, scheduler) != 0)
	{
		perror("Failed to create scheduler thread");
		return (0);
	}
	return (1);
}

void	stop_scheduler(t_scheduler *scheduler)
{
	scheduler->simulation->is_running = 0;
	pthread_cond_broadcast(&scheduler->grant_cond);
	pthread_cond_broadcast(&scheduler->request_cond);
}

void	wait_for_request(t_scheduler *scheduler)
{
	long long		cooldown;
	struct timespec	timeout;

	cooldown = get_min_cooldown(scheduler);
	if (cooldown > 0)
	{
		if (!get_timeout(&timeout, cooldown))
		{
			stop_scheduler(scheduler);
			return ;
		}
		pthread_cond_timedwait(&scheduler->request_cond, &scheduler->mutex,
			&timeout);
	}
	else
		pthread_cond_wait(&scheduler->request_cond, &scheduler->mutex);
}

void	*start_scheduler(void *arg)
{
	t_scheduler	*scheduler;
	t_request	request;
	int			result;

	scheduler = (t_scheduler *)arg;
	while (1)
	{
		pthread_mutex_lock(&scheduler->mutex);
		while (scheduler->size == 0 && scheduler->simulation->is_running)
			pthread_cond_wait(&scheduler->request_cond, &scheduler->mutex);
		if (!scheduler->simulation->is_running)
		{
			pthread_mutex_unlock(&scheduler->mutex);
			break ;
		}
		result = select_request(scheduler, &request);
		if (result < 0)
			stop_scheduler(scheduler);
		else if (result == 0)
			wait_for_request(scheduler);
		pthread_mutex_unlock(&scheduler->mutex);
		if (result < 0)
			break ;
	}
	return (NULL);
}
