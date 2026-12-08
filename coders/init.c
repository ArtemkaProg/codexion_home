/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/08 12:15:29 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	init_coders_dongles(t_sim *sim)
{
	int	i;

	i = 0;
	while (i < sim->config.number_of_coders)
	{
		sim->coders[i].id = i + 1;
		sim->coders[i].last_compile_start = 0;
		sim->coders[i].compile_count = 0;
		sim->coders[i].left_dongle = i;
		sim->coders[i].right_dongle = i + 1;
		if (sim->coders[i].right_dongle == sim->config.number_of_coders)
			sim->coders[i].right_dongle = 0;
		sim->coders[i].sim = sim;
		sim->dongles[i].owner_id = -1;
		sim->dongles[i].available_at = 0;
		i++;
	}
}

static bool	init_cond(t_sim *sim)
{
	pthread_condattr_t	attr;
	int					status;

	if (pthread_condattr_init(&attr) != 0)
		return (false);
	if (pthread_condattr_setclock(&attr, CLOCK_MONOTONIC) != 0)
		return (pthread_condattr_destroy(&attr), false);
	status = pthread_cond_init(&sim->scheduler.cond, &attr);
	pthread_condattr_destroy(&attr);
	return (status == 0);
}

static bool	init_scheduler(t_sim *sim)
{
	sim->scheduler.heap = malloc(sizeof(t_request)
			* sim->config.number_of_coders);
	if (!sim->scheduler.heap)
		return (false);
	sim->scheduler.size = 0;
	sim->scheduler.capacity = sim->config.number_of_coders;
	sim->scheduler.next_sequence = 0;
	if (pthread_mutex_init(&sim->scheduler.mutex, NULL) != 0)
	{
		free(sim->scheduler.heap);
		return (false);
	}
	if (!init_cond(sim))
	{
		pthread_mutex_destroy(&sim->scheduler.mutex);
		free(sim->scheduler.heap);
		return (false);
	}
	return (true);
}

bool	init_sim(t_sim *sim)
{
	sim->coders = malloc(sizeof(t_coder) * sim->config.number_of_coders);
	if (!sim->coders)
		return (false);
	sim->dongles = malloc(sizeof(t_dongle) * sim->config.number_of_coders);
	if (!sim->dongles)
		return (free(sim->coders), false);
	init_coders_dongles(sim);
	if (!init_scheduler(sim))
		return (free_sim_arrays(sim), false);
	sim->start_time = get_time_ms();
	sim->stopped = false;
	return (true);
}
