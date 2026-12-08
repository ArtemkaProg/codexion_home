/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_state.c                                      :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/08 12:15:29 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

bool	simulation_stopped(t_sim *sim)
{
	bool	stopped;

	pthread_mutex_lock(&sim->scheduler.mutex);
	stopped = sim->stopped;
	pthread_mutex_unlock(&sim->scheduler.mutex);
	return (stopped);
}

void	set_request(t_coder *coder, t_request *request)
{
	t_sim	*sim;

	sim = coder->sim;
	request->coder_id = coder->id;
	request->arrival_time = get_time_ms();
	if (coder->last_compile_start == 0)
		request->deadline = sim->start_time + sim->config.time_to_burnout;
	else
		request->deadline = coder->last_compile_start
			+ sim->config.time_to_burnout;
	request->sequence = sim->scheduler.next_sequence++;
}

bool	has_dongles(t_coder *coder)
{
	t_dongle	*left;
	t_dongle	*right;
	t_sim		*sim;
	bool		has;

	sim = coder->sim;
	left = &sim->dongles[coder->left_dongle];
	right = &sim->dongles[coder->right_dongle];
	has = left->owner_id == coder->id && right->owner_id == coder->id;
	return (has);
}

void	release_dongles(t_coder *coder)
{
	t_sim		*sim;
	t_dongle	*left;
	t_dongle	*right;
	long		available;

	sim = coder->sim;
	pthread_mutex_lock(&sim->scheduler.mutex);
	left = &sim->dongles[coder->left_dongle];
	right = &sim->dongles[coder->right_dongle];
	left->owner_id = -1;
	right->owner_id = -1;
	available = get_time_ms() + sim->config.dongle_cooldown;
	left->available_at = available;
	right->available_at = available;
	log_event(coder, "released dongles");
	while (!sim->stopped && process_requests(sim))
		;
	pthread_cond_broadcast(&sim->scheduler.cond);
	pthread_mutex_unlock(&sim->scheduler.mutex);
}
