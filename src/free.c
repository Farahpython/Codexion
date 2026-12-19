/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   free.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/19 09:57:50 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/19 09:57:57 by fadarwis         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "includes/codexion.h"
#include <stdlib.h>

void	free_coders(t_coder **coders, int total_coders)
{
	int	i;

	if (!coders)
		return ;
	i = 0;
	while (i < total_coders)
	{
		if (coders[i])
		{
			pthread_mutex_destroy(&coders[i]->state_mutex);
			free(coders[i]);
		}
		i++;
	}
}

void	free_dongles(t_dongle *dongles, int total_coders)
{
	int	i;

	if (!dongles)
		return ;
	i = 0;
	while (i < total_coders)
	{
		pthread_mutex_destroy(&dongles[i].mutex);
		i++;
	}
	free(dongles);
}

void	free_scheduler(t_scheduler *scheduler)
{
	pthread_mutex_destroy(&scheduler->mutex);
	pthread_cond_destroy(&scheduler->request_cond);
	pthread_cond_destroy(&scheduler->grant_cond);
	free(scheduler->requests);
}

void	free_all(t_coder **coders, t_simulation *simulation,
		t_scheduler *scheduler, int total_coders)
{
	free_coders(coders, total_coders);
	free_dongles(simulation->dongles, simulation->total_coders);
	free_scheduler(scheduler);
	if (simulation->is_log_mutex_initialized)
	{
		pthread_mutex_destroy(&simulation->log_mutex);
	}
}
