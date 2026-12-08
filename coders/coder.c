/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/08 12:15:29 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <errno.h>

static bool	compile(t_coder *coder)
{
	t_sim	*sim;

	sim = coder->sim;
	pthread_mutex_lock(&sim->scheduler.mutex);
	if (sim->stopped)
	{
		pthread_mutex_unlock(&sim->scheduler.mutex);
		return (false);
	}
	coder->last_compile_start = get_time_ms();
	pthread_cond_broadcast(&sim->scheduler.cond);
	log_event(coder, "started compiling");
	pthread_mutex_unlock(&sim->scheduler.mutex);
	if (!wait_phase(sim, sim->config.time_to_compile))
		return (false);
	pthread_mutex_lock(&sim->scheduler.mutex);
	coder->compile_count++;
	pthread_cond_broadcast(&sim->scheduler.cond);
	pthread_mutex_unlock(&sim->scheduler.mutex);
	return (true);
}

static bool	coder_finished(t_coder *coder)
{
	t_sim	*sim;
	bool	finished;

	sim = coder->sim;
	pthread_mutex_lock(&sim->scheduler.mutex);
	finished = coder->compile_count >= sim->config.number_of_compiles_required;
	pthread_mutex_unlock(&sim->scheduler.mutex);
	return (finished);
}

void	*coder_routine(void *arg)
{
	t_coder	*coder;
	bool	compiled;

	coder = (t_coder *)arg;
	while (!simulation_stopped(coder->sim))
	{
		if (!acquire_dongles(coder))
			break ;
		compiled = compile(coder);
		release_dongles(coder);
		if (!compiled)
			break ;
		if (coder_finished(coder))
			break ;
		if (!wait_phase(coder->sim, coder->sim->config.time_to_debug))
			break ;
		if (!wait_phase(coder->sim, coder->sim->config.time_to_refactor))
			break ;
	}
	return (NULL);
}
