/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor_check.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/08 12:15:29 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

bool	coder_burned_out(t_coder *coder, long now)
{
	t_sim	*sim;
	long	deadline;

	sim = coder->sim;
	if (coder->compile_count >= sim->config.number_of_compiles_required)
		return (false);
	if (coder->last_compile_start == 0)
		deadline = sim->start_time + sim->config.time_to_burnout;
	else
		deadline = coder->last_compile_start + sim->config.time_to_burnout;
	return (now >= deadline);
}

bool	check_burnout(t_sim *sim)
{
	int		i;
	long	now;

	now = get_time_ms();
	i = 0;
	while (i < sim->config.number_of_coders)
	{
		if (coder_burned_out(&sim->coders[i], now))
		{
			printf("[%ld ms] Coder %d burned out\n",
				now - sim->start_time, sim->coders[i].id);
			return (true);
		}
		i++;
	}
	return (false);
}

long	next_deadline(t_sim *sim)
{
	long	nearest;
	long	deadline;
	int		i;

	nearest = 0;
	i = 0;
	while (i < sim->config.number_of_coders)
	{
		if (sim->coders[i].compile_count
			< sim->config.number_of_compiles_required)
		{
			if (sim->coders[i].last_compile_start == 0)
				deadline = sim->start_time + sim->config.time_to_burnout;
			else
				deadline = sim->coders[i].last_compile_start
					+ sim->config.time_to_burnout;
			if (nearest == 0 || deadline < nearest)
				nearest = deadline;
		}
		i++;
	}
	return (nearest);
}
