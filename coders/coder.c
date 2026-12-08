/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/08 13:28:17 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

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
	log_event(coder, "is compiling");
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

static bool	run_phase(t_coder *coder, const char *event, long duration)
{
	t_sim	*sim;

	sim = coder->sim;
	pthread_mutex_lock(&sim->scheduler.mutex);
	if (sim->stopped)
	{
		pthread_mutex_unlock(&sim->scheduler.mutex);
		return (false);
	}
	log_event(coder, event);
	pthread_mutex_unlock(&sim->scheduler.mutex);
	return (wait_phase(sim, duration));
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
		if (!run_phase(coder, "is debugging",
				coder->sim->config.time_to_debug))
			break ;
		if (!run_phase(coder, "is refactoring",
				coder->sim->config.time_to_refactor))
			break ;
	}
	return (NULL);
}
