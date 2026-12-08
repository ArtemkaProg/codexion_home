/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/08 12:15:29 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <errno.h>

static struct timespec	get_deadline(long ms)
{
	struct timespec	deadline;

	deadline.tv_sec = ms / 1000;
	deadline.tv_nsec = (ms % 1000) * 1000000L;
	return (deadline);
}

static bool	monitor_step(t_sim *sim)
{
	struct timespec	deadline;
	long			nearest;
	int				status;

	if (check_burnout(sim))
	{
		sim->stopped = true;
		pthread_cond_broadcast(&sim->scheduler.cond);
		return (false);
	}
	nearest = next_deadline(sim);
	if (nearest == 0)
		return (false);
	deadline = get_deadline(nearest);
	status = pthread_cond_timedwait(&sim->scheduler.cond,
			&sim->scheduler.mutex, &deadline);
	if (status != 0 && status != ETIMEDOUT)
	{
		sim->stopped = true;
		pthread_cond_broadcast(&sim->scheduler.cond);
		return (false);
	}
	return (true);
}

void	*monitor_routine(void *arg)
{
	t_sim	*sim;

	sim = (t_sim *)arg;
	pthread_mutex_lock(&sim->scheduler.mutex);
	while (!sim->stopped && monitor_step(sim))
		;
	pthread_mutex_unlock(&sim->scheduler.mutex);
	return (NULL);
}
