/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   time_calculations.c                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/19 10:01:24 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/19 10:01:28 by fadarwis         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "includes/codexion.h"
#include "includes/structs.h"
#include <time.h>
#include <unistd.h>

void	wait_until(long long deadline)
{
	long long	remaining;

	remaining = deadline - time_in_milliseconds();
	while (remaining > 0)
	{
		(void)usleep(remaining * 1000);
		remaining = deadline - time_in_milliseconds();
	}
}

long long	calculate_dongle_cooldown(t_coder *coder)
{
	long long	current_time;
	long long	left_remaining;
	long long	right_remaining;

	current_time = time_in_milliseconds();
	left_remaining = coder->left_dongle->last_release_time
		+ coder->simulation->dongle_cooldown - current_time;
	right_remaining = coder->right_dongle->last_release_time
		+ coder->simulation->dongle_cooldown - current_time;
	if (left_remaining < 0)
		left_remaining = 0;
	if (right_remaining < 0)
		right_remaining = 0;
	if (left_remaining > right_remaining)
		return (left_remaining);
	return (right_remaining);
}

static void	update_min_cooldown(long long *min_cooldown,
		t_coder *coder)
{
	long long	cooldown;

	if (!coder->left_dongle->is_taken
		&& !coder->right_dongle->is_taken)
	{
		cooldown = calculate_dongle_cooldown(coder);
		if (cooldown > 0
			&& (*min_cooldown == -1 || cooldown < *min_cooldown))
			*min_cooldown = cooldown;
	}
}

long long	get_min_cooldown(t_scheduler *scheduler)
{
	long long	min_cooldown;
	t_coder		*coder;
	int			i;

	min_cooldown = -1;
	i = 0;
	while (i < scheduler->size)
	{
		coder = scheduler->requests[i].coder;
		lock_dongles(coder);
		update_min_cooldown(&min_cooldown, coder);
		unlock_dongles(coder);
		i++;
	}
	return (min_cooldown);
}

int	get_timeout(struct timespec *timeout, long long cooldown)
{
	if (clock_gettime(CLOCK_REALTIME, timeout) != 0)
		return (0);
	timeout->tv_sec += cooldown / 1000;
	timeout->tv_nsec += (cooldown % 1000) * 1000000;
	if (timeout->tv_nsec >= 1000000000)
	{
		timeout->tv_sec++;
		timeout->tv_nsec -= 1000000000;
	}
	return (1);
}
