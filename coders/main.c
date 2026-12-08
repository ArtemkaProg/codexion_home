/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/08 12:20:39 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	join_coders(t_sim *sim, int count)
{
	int	i;

	i = 0;
	while (i < count)
	{
		pthread_join(sim->coders[i].thread, NULL);
		i++;
	}
}

static bool	launch_coders(t_sim *sim, int *created)
{
	int	i;

	*created = 0;
	i = 0;
	while (i < sim->config.number_of_coders)
	{
		if (pthread_create(&sim->coders[i].thread, NULL, coder_routine,
				&sim->coders[i]) != 0)
		{
			printf("Error: Failed to create coder %d\n", i + 1);
			return (false);
		}
		(*created)++;
		i++;
	}
	return (true);
}

static bool	launch_monitor(t_sim *sim)
{
	if (pthread_create(&sim->monitor, NULL, monitor_routine, sim) != 0)
	{
		printf("Error: Failed to create monitor thread\n");
		return (false);
	}
	return (true);
}

static bool	run_sim(t_sim *sim)
{
	int		created;
	int		i;
	bool	success;

	if (!launch_monitor(sim))
		return (false);
	success = launch_coders(sim, &created);
	if (!success)
	{
		pthread_mutex_lock(&sim->scheduler.mutex);
		sim->stopped = true;
		pthread_cond_broadcast(&sim->scheduler.cond);
		pthread_mutex_unlock(&sim->scheduler.mutex);
	}
	join_coders(sim, created);
	i = 0;
	while (i < sim->config.number_of_coders)
	{
		printf("Coder %d: %d compiles\n", sim->coders[i].id,
			sim->coders[i].compile_count);
		i++;
	}
	pthread_join(sim->monitor, NULL);
	return (success);
}

int	main(int argc, char **args)
{
	t_sim	sim;

	if (!parse_config(argc, args, &sim.config))
		return (1);
	if (!init_sim(&sim))
	{
		printf("Error: Failed to initialize simulation\n");
		return (1);
	}
	if (!run_sim(&sim))
	{
		clean_sim(&sim);
		return (1);
	}
	printf("Number of coders: %d\n", sim.config.number_of_coders);
	printf("Start time: %ld ms\n", get_time_ms() - sim.start_time);
	clean_sim(&sim);
	return (0);
}
