/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_thread_operations.c                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/19 09:54:58 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/19 09:55:03 by fadarwis         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "includes/codexion.h"
#include "includes/structs.h"
#include <stdio.h>

int	insert_request(t_scheduler *scheduler, t_request *request)
{
	int	index;
	int	parent;

	if (scheduler->size == scheduler->capacity)
	{
		return (0);
	}
	index = scheduler->size;
	scheduler->requests[index] = *request;
	scheduler->size++;
	while (index > 0)
	{
		parent = (index - 1) / 2;
		if (!has_higher_priority(&scheduler->requests[index],
				&scheduler->requests[parent], scheduler->policy))
			break ;
		swap(&scheduler->requests[index], &scheduler->requests[parent]);
		index = parent;
	}
	return (1);
}

// Coder thread submits a request to the scheduler.
int	submit_request(t_scheduler *scheduler, t_request *request)
{
	pthread_mutex_lock(&scheduler->mutex);
	if (!scheduler->simulation->is_running)
	{
		pthread_mutex_unlock(&scheduler->mutex);
		return (0);
	}
	if (insert_request(scheduler, request))
	{
		pthread_cond_signal(&scheduler->request_cond);
		pthread_mutex_unlock(&scheduler->mutex);
		return (1);
	}
	pthread_mutex_unlock(&scheduler->mutex);
	return (0);
}
