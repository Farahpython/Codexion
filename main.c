/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/16 10:48:21 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/16 11:20:46 by fadarwis         ###   ########.fr       */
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

void	*start_scheduler(void *arg)
{
	t_scheduler		*scheduler;
	long long		cooldown;
	struct timespec	timeout;
	t_request		request;
	int				result;

	scheduler = (t_scheduler *)arg;
	while (1)
	{
		pthread_mutex_lock(&scheduler->mutex);
		while (scheduler->size == 0 && scheduler->simulation->is_running)
		{
			pthread_cond_wait(&scheduler->request_cond, &scheduler->mutex);
		}
		if (!scheduler->simulation->is_running)
		{
			pthread_mutex_unlock(&scheduler->mutex);
			break ;
		}
		result = select_request(scheduler, &request);
		if (result < 0)
		{
			scheduler->simulation->is_running = 0;
			pthread_cond_broadcast(&scheduler->grant_cond);
			pthread_cond_broadcast(&scheduler->request_cond);
			pthread_mutex_unlock(&scheduler->mutex);
			break ;
		}
		if (result == 0)
		{
			cooldown = get_min_cooldown(scheduler);
			if (cooldown > 0)
			{
				if (!get_timeout(&timeout, cooldown))
				{
					scheduler->simulation->is_running = 0;
					pthread_cond_broadcast(&scheduler->grant_cond);
					pthread_cond_broadcast(&scheduler->request_cond);
					pthread_mutex_unlock(&scheduler->mutex);
					break ;
				}
				pthread_cond_timedwait(&scheduler->request_cond,
					&scheduler->mutex, &timeout);
			}
			else
				pthread_cond_wait(&scheduler->request_cond, &scheduler->mutex);
		}
		pthread_mutex_unlock(&scheduler->mutex);
	}
	return (NULL);
}

int	start_simulation(t_simulation *simulation, t_scheduler *scheduler,
		t_scheduling_policy policy)
{
	simulation->start_time = timeInMilliseconds();
	simulation->is_running = 1;
	simulation->is_log_mutex_initialized = 0;
	if (pthread_mutex_init(&simulation->log_mutex, NULL) != 0)
	{
		return (0);
	}
	simulation->is_log_mutex_initialized = 1;
	if (!init_scheduler(scheduler, simulation->total_coders))
	{
		pthread_mutex_destroy(&simulation->log_mutex);
		simulation->is_log_mutex_initialized = 0;
		fprintf(stderr, "Failed to initialize scheduler\n");
		return (0);
	}
	simulation->scheduler = scheduler;
	scheduler->simulation = simulation;
	scheduler->policy = policy;
	simulation->dongles = NULL;
	if (!init_dongles(&simulation->dongles, simulation->total_coders,
			simulation->dongle_cooldown))
	{
		free_scheduler(scheduler);
		pthread_mutex_destroy(&simulation->log_mutex);
		simulation->is_log_mutex_initialized = 0;
		fprintf(stderr, "Failed to initialize dongles\n");
		return (0);
	}
	return (1);
}

int	create_scheduler_thread(t_scheduler *scheduler, pthread_t *scheduler_thread)
{
	if (pthread_create(scheduler_thread, NULL, start_scheduler, scheduler) != 0)
	{
		perror("Failed to create scheduler thread");
		return (0);
	}
	return (1);
}

int	allocate_init_create_assign(t_simulation *simulation, t_coder **coders,
		pthread_t *th, int total_coders, int *created_threads,
		int *initialized_coders)
{
	int	i;

	*created_threads = 0;
	*initialized_coders = 0;
	i = 0;
	while (i < total_coders)
	{
		if (!init_and_allocate_coder(&coders[i], i, simulation))
		{
			perror("Failed to allocate memory for coder");
			return (0);
		}
		(*initialized_coders)++;
		if (pthread_create(&th[i], NULL, take_dongle, coders[i]) != 0)
		{
			fprintf(stderr, "Failed to create coder thread %d\n", i);
			return (0);
		}
		(*created_threads)++;
		i++;
	}
	return (1);
}

void	shutdown_simulation(t_simulation *simulation, t_scheduler *scheduler,
		pthread_t scheduler_thread, pthread_t *th, int created_threads,
		t_coder **coders, int initialized_coders)
{
	int	i;

	pthread_mutex_lock(&scheduler->mutex);
	simulation->is_running = 0;
	pthread_cond_broadcast(&scheduler->request_cond);
	pthread_cond_broadcast(&scheduler->grant_cond);
	pthread_mutex_unlock(&scheduler->mutex);
	i = 0;
	while (i < created_threads)
	{
		pthread_join(th[i], NULL);
		i++;
	}
	pthread_join(scheduler_thread, NULL);
	free_all(coders, simulation, scheduler, initialized_coders);
}

int	main(int argc, char *argv[])
{
	t_simulation		simulation;
	t_scheduler			scheduler;
	t_scheduling_policy	policy;
	int					created_threads;
	int					initialized_coders;
	pthread_t			scheduler_thread;
	pthread_t			monitor_thread;
	t_monitor_data		monitor_data;

	if (!validate_arguments(argc, argv, &policy))
		return (1);
	parse_arguments(&simulation, argv);
	pthread_t			th[simulation.total_coders];
	t_coder				*coder_data[simulation.total_coders];
	created_threads = 0;
	initialized_coders = 0;
	if (!start_simulation(&simulation, &scheduler, policy))
	{
		fprintf(stderr, "Failed to start simulation\n");
		return (1);
	}
	if (!create_scheduler_thread(simulation.scheduler, &scheduler_thread))
	{
		free_all(NULL, &simulation, simulation.scheduler, 0);
		return (1);
	}
	if (!allocate_init_create_assign(&simulation, coder_data, th,
			simulation.total_coders, &created_threads, &initialized_coders))
	{
		shutdown_simulation(&simulation, simulation.scheduler, scheduler_thread,
			th, created_threads, coder_data, initialized_coders);
		return (1);
	}
	monitor_data.coders = coder_data;
	monitor_data.simulation = &simulation;
	if (pthread_create(&monitor_thread, NULL, monitor_simulation,
			&monitor_data) != 0)
	{
		fprintf(stderr, "Failed to create monitor thread\n");
		shutdown_simulation(&simulation, simulation.scheduler, scheduler_thread,
			th, created_threads, coder_data, initialized_coders);
		return (1);
	}
	pthread_join(monitor_thread, NULL);
	shutdown_simulation(&simulation, simulation.scheduler, scheduler_thread, th,
		created_threads, coder_data, initialized_coders);
	return (0);
}
