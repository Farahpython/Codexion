/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   int_validation_helpers.c                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/16 13:37:46 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/16 13:37:54 by fadarwis         ###   ########.fr       */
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

int	is_within_range(char *str, long long max)
{
	long long	value;
	int			digit;
	int			i;

	value = 0;
	i = 0;
	while (str[i] != '\0')
	{
		digit = str[i] - '0';
		if (value > (max - digit) / 10)
			return (0);
		value = value * 10 + digit;
		i++;
	}
	return (1);
}

int	validate_times(char **argv)
{
	int	i;

	i = 2;
	while (i <= 5)
	{
		if (!is_within_range(argv[i], LLONG_MAX) || atoll(argv[i]) <= 0)
			return (0);
		i++;
	}
	return (1);
}

int	is_valid_number(char *str)
{
	int	j;

	if (str[0] == '\0')
		return (0);
	j = 0;
	while (str[j] != '\0')
	{
		if (str[j] < '0' || str[j] > '9')
			return (0);
		j++;
	}
	return (1);
}
