/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_acquire.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/08 12:47:50 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <errno.h>

static bool	wait_for_dongles(t_coder *coder)
{
	t_sim	*sim;
	int		status;

	sim = coder->sim;
	while (!sim->stopped && !has_dongles(coder))
	{
		status = wait_for_change(sim);
		if (status != 0 && status != ETIMEDOUT)
		{
			sim->stopped = true;
			pthread_cond_broadcast(&sim->scheduler.cond);
			break ;
		}
		while (!sim->stopped && process_requests(sim))
			;
	}
	return (!sim->stopped && has_dongles(coder));
}

bool	acquire_dongles(t_coder *coder)
{
	t_sim		*sim;
	t_request	request;
	bool		acquired;

	sim = coder->sim;
	pthread_mutex_lock(&sim->scheduler.mutex);
	if (sim->stopped
		|| sim->scheduler.size >= sim->scheduler.capacity)
	{
		pthread_mutex_unlock(&sim->scheduler.mutex);
		return (false);
	}
	set_request(coder, &request);
	push_request(sim, request);
	while (process_requests(sim))
		;
	acquired = wait_for_dongles(coder);
	pthread_mutex_unlock(&sim->scheduler.mutex);
	return (acquired);
}
