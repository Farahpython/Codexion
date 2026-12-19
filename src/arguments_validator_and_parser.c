/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   arguments_validator_and_parser.c                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/16 11:38:31 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/19 10:13:15 by fadarwis         ###   ########.fr       */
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

int	int_validation(char **argv)
{
	int	i;

	i = 1;
	while (i <= 7)
	{
		if (!is_valid_number(argv[i]))
			return (0);
		i++;
	}
	if (!is_within_range(argv[1], INT_MAX) || atoi(argv[1]) <= 0)
		return (0);
	if (!validate_times(argv))
		return (0);
	if (!is_within_range(argv[6], INT_MAX) || atoi(argv[6]) <= 0)
		return (0);
	if (!is_within_range(argv[7], LLONG_MAX))
		return (0);
	return (1);
}

int	validate_arguments(int argc, char **argv, t_scheduling_policy *policy)
{
	if (argc != 9)
	{
		printf("Invalid number of arguments\n");
		return (0);
	}
	if (strcmp(argv[8], "fifo") == 0)
		*policy = FIFO;
	else if (strcmp(argv[8], "edf") == 0)
		*policy = EDF;
	else
	{
		printf("Choose between fifo and edf\n");
		return (0);
	}
	if (!int_validation(argv))
	{
		printf("Invalid Input\n");
		return (0);
	}
	return (1);
}

void	parse_arguments(t_simulation *simulation, char **argv)
{
	simulation->total_coders = atoi(argv[1]);
	simulation->time_to_burnout = atoll(argv[2]);
	simulation->time_to_compile = atoll(argv[3]);
	simulation->time_to_debug = atoll(argv[4]);
	simulation->time_to_refactor = atoll(argv[5]);
	simulation->number_of_compiles_required = atoi(argv[6]);
	simulation->dongle_cooldown = atoll(argv[7]);
}
