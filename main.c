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

int	allocate_init_create_assign(t_simulation *simulation, t_runtime *runtime)
{
	int	i;

	i = 0;
	while (i < simulation->total_coders)
	{
		if (!init_and_allocate_coder(&runtime->coders[i], i, simulation))
			return (0);
		runtime->initialized_coders++;
		if (pthread_create(&runtime->threads[i], NULL, take_dongle,
				runtime->coders[i]) != 0)
			return (0);
		runtime->created_threads++;
		i++;
	}
	return (1);
}

int	run_simulation(t_simulation *simulation, t_runtime *runtime,
		t_scheduler *scheduler)
{
	if (!create_scheduler_thread(scheduler, &runtime->scheduler_thread))
		return (0);
	runtime->scheduler_created = 1;
	if (!allocate_init_create_assign(simulation, runtime))
		return (0);
	runtime->monitor_data.coders = runtime->coders;
	runtime->monitor_data.simulation = simulation;
	if (pthread_create(&runtime->monitor_thread, NULL, monitor_simulation,
			&runtime->monitor_data) != 0)
		return (0);
	pthread_join(runtime->monitor_thread, NULL);
	return (1);
}

void	shutdown_simulation(t_simulation *simulation, t_scheduler *scheduler,
		t_runtime *runtime)
{
	int	i;

	pthread_mutex_lock(&scheduler->mutex);
	simulation->is_running = 0;
	pthread_cond_broadcast(&scheduler->request_cond);
	pthread_cond_broadcast(&scheduler->grant_cond);
	pthread_mutex_unlock(&scheduler->mutex);
	i = 0;
	while (i < runtime->created_threads)
	{
		pthread_join(runtime->threads[i], NULL);
		i++;
	}
	if (runtime->scheduler_created)
		pthread_join(runtime->scheduler_thread, NULL);
	free_all(runtime->coders, simulation, scheduler,
		runtime->initialized_coders);
}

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

int	main(int argc, char *argv[])
{
	t_simulation		simulation;
	t_scheduler			scheduler;
	t_scheduling_policy	policy;
	t_runtime			runtime;

	if (!validate_arguments(argc, argv, &policy))
		return (1);
	parse_arguments(&simulation, argv);
	if (!start_simulation(&simulation, &scheduler, policy))
		return (1);
	if (!init_runtime(&runtime, simulation.total_coders))
		return (free_all(NULL, &simulation, &scheduler, 0), 1);
	if (!run_simulation(&simulation, &runtime, &scheduler))
	{
		shutdown_simulation(&simulation, &scheduler, &runtime);
		free(runtime.threads);
		free(runtime.coders);
		return (1);
	}
	shutdown_simulation(&simulation, &scheduler, &runtime);
	free(runtime.threads);
	free(runtime.coders);
	return (0);
}
