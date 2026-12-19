/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_operations.c                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/19 10:00:50 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/19 10:00:55 by fadarwis         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "includes/codexion.h"
#include "includes/structs.h"
#include <stdio.h>
#include <stdlib.h>

void	swap(t_request *request1, t_request *request2)
{
	t_request	temp;

	temp = *request1;
	*request1 = *request2;
	*request2 = temp;
}

static int	get_smallest(t_scheduler *scheduler, int index)
{
	int	left;
	int	right;
	int	smallest;

	left = 2 * index + 1;
	right = 2 * index + 2;
	smallest = index;
	if (left < scheduler->size
		&& has_higher_priority(&scheduler->requests[left],
			&scheduler->requests[smallest], scheduler->policy))
		smallest = left;
	if (right < scheduler->size
		&& has_higher_priority(&scheduler->requests[right],
			&scheduler->requests[smallest], scheduler->policy))
		smallest = right;
	return (smallest);
}

void	heapify_down(t_scheduler *scheduler)
{
	int	index;
	int	smallest;

	index = 0;
	while (1)
	{
		smallest = get_smallest(scheduler, index);
		if (smallest == index)
			break ;
		swap(&scheduler->requests[index],
			&scheduler->requests[smallest]);
		index = smallest;
	}
}

t_request	extract_min_request(t_scheduler *scheduler)
{
	t_request	empty_request;
	t_request	min_request;

	if (scheduler->size == 0)
	{
		empty_request.coder = NULL;
		empty_request.arrival_time = -1;
		empty_request.deadline = -1;
		return (empty_request);
	}
	min_request = scheduler->requests[0];
	scheduler->requests[0] = scheduler->requests[scheduler->size - 1];
	scheduler->size--;
	if (scheduler->size > 0)
	{
		heapify_down(scheduler);
	}
	return (min_request);
}
