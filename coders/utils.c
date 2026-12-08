/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/08 12:15:29 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <limits.h>
#include <stddef.h>
#include <time.h>

long	get_time_ms(void)
{
	struct timespec	ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ((ts.tv_sec * 1000L) + (ts.tv_nsec / 1000000L));
}

int	ft_strcmp(const char *s1, const char *s2)
{
	while (*s1 && (*s1 == *s2))
	{
		s1++;
		s2++;
	}
	return ((*(unsigned char *)s1 - *(unsigned char *)s2));
}

bool	ft_atoi_safe(const char *str, int *result)
{
	long	num;

	num = 0;
	if (!*str)
		return (false);
	while (*str >= '0' && *str <= '9')
	{
		if (num > (INT_MAX - (*str - '0')) / 10)
			return (false);
		num = num * 10 + (*str - '0');
		str++;
	}
	if (*str != '\0')
		return (false);
	*result = (int)num;
	return (true);
}

long	max(long a, long b)
{
	if (a > b)
		return (a);
	return (b);
}
