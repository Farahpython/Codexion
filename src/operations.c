/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   stuff.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/19 09:52:26 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/19 09:52:51 by fadarwis         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "includes/codexion.h"
#include "includes/structs.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

int	are_dongles_available(t_coder *coder)
{
	if (coder->left_dongle->is_taken || coder->right_dongle->is_taken)
		return (0);
	if (calculate_dongle_cooldown(coder) > 0)
		return (0);
	return (1);
}

int	reserve_dongles(t_coder *coder)
{
	if (coder->left_dongle == coder->right_dongle)
	{
		if (coder->left_dongle->is_taken)
			return (0);
		if (calculate_dongle_cooldown(coder) > 0)
			return (0);
		coder->left_dongle->is_taken = 1;
		return (2);
	}
	if (!are_dongles_available(coder))
		return (0);
	coder->left_dongle->is_taken = 1;
	coder->right_dongle->is_taken = 1;
	return (1);
}

void	start_compiling(t_coder *coder)
{
	pthread_mutex_lock(&coder->state_mutex);
	coder->state = COMPILING;
	coder->last_compile_start = time_in_milliseconds();
	pthread_mutex_unlock(&coder->state_mutex);
}

void	start_debugging(t_coder *coder)
{
	pthread_mutex_lock(&coder->state_mutex);
	coder->state = DEBUGGING;
	coder->last_debug_start = time_in_milliseconds();
	pthread_mutex_unlock(&coder->state_mutex);
}

void	start_refactoring(t_coder *coder)
{
	pthread_mutex_lock(&coder->state_mutex);
	coder->state = REFACTORING;
	coder->last_refactor_start = time_in_milliseconds();
	pthread_mutex_unlock(&coder->state_mutex);
}
