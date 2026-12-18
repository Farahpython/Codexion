/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   simulation_monitoring.c                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/16 13:52:17 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/16 14:02:34 by fadarwis         ###   ########.fr       */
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

int	is_simulation_running(t_simulation *simulation)
{
	int	is_running;

	pthread_mutex_lock(&simulation->scheduler->mutex);
	is_running = simulation->is_running;
	pthread_mutex_unlock(&simulation->scheduler->mutex);
	return (is_running);
}

int	check_coder_status(t_coder *coder, t_simulation *simulation)
{
	long long	last_compile_start;
	long long	elapsed;
	int			compile_count;

	pthread_mutex_lock(&coder->state_mutex);
	compile_count = coder->compile_count;
	last_compile_start = coder->last_compile_start;
	pthread_mutex_unlock(&coder->state_mutex);
	if (compile_count >= simulation->number_of_compiles_required)
		return (1);
	elapsed = time_in_milliseconds() - last_compile_start;
	if (elapsed >= simulation->time_to_burnout)
	{
		stop_simulation(simulation, coder->id, 1);
		return (2);
	}
	return (0);
}

int	check_all_coders(t_coder **coders, t_simulation *simulation)
{
	int	finished_coders;
	int	status;
	int	i;

	finished_coders = 0;
	i = 0;
	while (i < simulation->total_coders)
	{
		status = check_coder_status(coders[i], simulation);
		if (status == 2)
			return (2);
		if (status == 1)
			finished_coders++;
		i++;
	}
	if (finished_coders == simulation->total_coders)
		return (1);
	return (0);
}

void	stop_simulation(t_simulation *simulation, int coder_id, int burned_out)
{
	pthread_mutex_lock(&simulation->scheduler->mutex);
	if (simulation->is_running)
	{
		if (burned_out)
			log_action(simulation, coder_id, "burned out");
		simulation->is_running = 0;
		pthread_cond_broadcast(&simulation->scheduler->request_cond);
		pthread_cond_broadcast(&simulation->scheduler->grant_cond);
	}
	pthread_mutex_unlock(&simulation->scheduler->mutex);
}

void	*monitor_simulation(void *arg)
{
	int				status;
	t_monitor_data	*monitor_data;

	monitor_data = (t_monitor_data *)arg;
	while (is_simulation_running(monitor_data->simulation))
	{
		status = check_all_coders(monitor_data->coders,
				monitor_data->simulation);
		if (status == 2)
			return (NULL);
		if (status == 1)
		{
			stop_simulation(monitor_data->simulation, 0, 0);
			return (NULL);
		}
		usleep(1000);
	}
	return (NULL);
}
