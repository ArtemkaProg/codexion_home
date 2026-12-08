/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   clean.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/08 12:15:29 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	free_sim_arrays(t_sim *sim)
{
	free(sim->coders);
	free(sim->dongles);
}

void	clean_sim(t_sim *sim)
{
	pthread_mutex_destroy(&sim->scheduler.mutex);
	pthread_cond_destroy(&sim->scheduler.cond);
	free(sim->scheduler.heap);
	free_sim_arrays(sim);
}
