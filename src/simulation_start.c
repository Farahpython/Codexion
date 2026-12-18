/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation_start.c                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/16 14:59:41 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/16 15:01:55 by fadarwis         ###   ########.fr       */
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

long long	time_in_milliseconds(void)
{
	struct timespec	time;

	clock_gettime(CLOCK_MONOTONIC, &time);
	return ((((long long)time.tv_sec) * 1000)
		+ (time.tv_nsec / 1000000));
}

int	init_log_mutex(t_simulation *simulation)
{
	if (pthread_mutex_init(&simulation->log_mutex, NULL) != 0)
		return (0);
	simulation->is_log_mutex_initialized = 1;
	return (1);
}

int	setup_scheduler(t_simulation *simulation, t_scheduler *scheduler,
		t_scheduling_policy policy)
{
	if (!init_scheduler(scheduler, simulation->total_coders))
		return (0);
	simulation->scheduler = scheduler;
	scheduler->simulation = simulation;
	scheduler->policy = policy;
	return (1);
}

int	setup_dongles(t_simulation *simulation, t_scheduler *scheduler)
{
	simulation->dongles = NULL;
	if (!init_dongles(&simulation->dongles, simulation->total_coders,
			simulation->dongle_cooldown))
	{
		free_scheduler(scheduler);
		return (0);
	}
	return (1);
}

int	start_simulation(t_simulation *simulation, t_scheduler *scheduler,
		t_scheduling_policy policy)
{
	simulation->start_time = time_in_milliseconds();
	simulation->is_running = 1;
	simulation->is_log_mutex_initialized = 0;
	if (!init_log_mutex(simulation))
		return (0);
	if (!setup_scheduler(simulation, scheduler, policy))
	{
		pthread_mutex_destroy(&simulation->log_mutex);
		simulation->is_log_mutex_initialized = 0;
		return (0);
	}
	if (!setup_dongles(simulation, scheduler))
	{
		pthread_mutex_destroy(&simulation->log_mutex);
		simulation->is_log_mutex_initialized = 0;
		return (0);
	}
	return (1);
}
