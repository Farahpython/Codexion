/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   request_selection.c                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/19 10:00:18 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/19 10:00:22 by fadarwis         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "includes/codexion.h"
#include "includes/structs.h"
#include <stdio.h>
#include <stdlib.h>

static void	grant_request(t_scheduler *scheduler, t_request *request)
{
	long long	timestamp;

	request->coder->granted = 1;
	request->coder->dongles_held = 2;
	timestamp = time_in_milliseconds() - request->coder->simulation->start_time;
	printf("%lld %d has taken a dongle\n", timestamp, request->coder->id);
	printf("%lld %d has taken a dongle\n", timestamp, request->coder->id);
	pthread_cond_broadcast(&scheduler->grant_cond);
}

static int	process_request(t_scheduler *scheduler, t_request *request)
{
	int			result;
	long long	timestamp;

	if (time_in_milliseconds() >= request->deadline)
		return (-1);
	result = reserve_dongles(request->coder);
	if (result == 2)
	{
		request->coder->dongles_held = 1;
		timestamp = time_in_milliseconds()
			- request->coder->simulation->start_time;
		printf("%lld %d has taken a dongle\n", timestamp, request->coder->id);
	}
	else if (result == 1)
		grant_request(scheduler, request);
	return (result);
}

static int	restore_blocked_requests(t_scheduler *scheduler, t_request *blocked,
		int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		if (!insert_request(scheduler, &blocked[i]))
			return (0);
		i++;
	}
	return (1);
}

int	select_request(t_scheduler *scheduler, t_request *request)
{
	t_request	*blocked;
	int			blocked_count;
	int			granted_count;
	int			result;

	blocked = malloc(sizeof(t_request) * scheduler->capacity);
	if (!blocked)
		return (-1);
	blocked_count = 0;
	granted_count = 0;
	while (scheduler->size > 0)
	{
		*request = extract_min_request(scheduler);
		result = process_request(scheduler, request);
		if (result == -1)
			return (free(blocked), stop_scheduler(scheduler), -1);
		if (result == 1)
			granted_count++;
		else if (result == 0)
			blocked[blocked_count++] = *request;
	}
	if (!restore_blocked_requests(scheduler, blocked, blocked_count))
		return (free(blocked), -1);
	free(blocked);
	return (granted_count);
}
