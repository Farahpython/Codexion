/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   policies.c                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/19 09:59:32 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/19 09:59:39 by fadarwis         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "includes/codexion.h"
#include "includes/structs.h"

int	first_in_first_out(t_request *request1, t_request *request2)
{
	if (request1->arrival_time < request2->arrival_time)
		return (1);
	else if (request1->arrival_time == request2->arrival_time)
	{
		if (request1->deadline < request2->deadline)
			return (1);
		else if (request1->deadline == request2->deadline
			&& request1->coder->id < request2->coder->id)
			return (1);
		else
			return (0);
	}
	else
		return (0);
}

int	earliest_deadline_first(t_request *request1, t_request *request2)
{
	if (request1->deadline < request2->deadline)
		return (1);
	else if (request1->deadline == request2->deadline)
	{
		if (request1->arrival_time < request2->arrival_time)
			return (1);
		else if (request1->arrival_time == request2->arrival_time
			&& request1->coder->id < request2->coder->id)
			return (1);
		else
			return (0);
	}
	else
		return (0);
}

int	has_higher_priority(t_request *request1, t_request *request2,
		t_scheduling_policy policy)
{
	if (policy == FIFO)
	{
		return (first_in_first_out(request1, request2));
	}
	else if (policy == EDF)
	{
		return (earliest_deadline_first(request1, request2));
	}
	else
		return (0);
}
