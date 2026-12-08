/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_time.c                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/08 16:12:13 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"
#include <errno.h>

struct timespec	ms_to_timespec(long time_ms)
{
	struct timespec	result;

	result.tv_sec = time_ms / 1000;
	result.tv_nsec = (time_ms % 1000) * 1000000L;
	return (result);
}

static long	request_cooldown_end(t_sim *sim, t_request *request)
{
	t_coder		*coder;
	t_dongle	*left;
	t_dongle	*right;

	coder = &sim->coders[request->coder_id - 1];
	left = &sim->dongles[coder->left_dongle];
	right = &sim->dongles[coder->right_dongle];
	if (left == right)
		return (0);
	if (left->owner_id != -1 || right->owner_id != -1)
		return (0);
	return (max(left->available_at, right->available_at));
}

long	cooldown_end(t_sim *sim)
{
	long	nearest;
	long	ready_at;
	int		i;

	nearest = 0;
	i = 0;
	while (i < sim->scheduler.size)
	{
		if (request_has_priority(sim, i))
		{
			ready_at = request_cooldown_end(sim,
					&sim->scheduler.heap[i]);
			if (ready_at != 0 && (nearest == 0 || ready_at < nearest))
				nearest = ready_at;
		}
		i++;
	}
	return (nearest);
}

int	wait_for_change(t_sim *sim)
{
	struct timespec	deadline;
	long			ready_at;

	ready_at = cooldown_end(sim);
	if (ready_at == 0)
		return (pthread_cond_wait(&sim->scheduler.cond,
				&sim->scheduler.mutex));
	deadline = ms_to_timespec(ready_at);
	return (pthread_cond_timedwait(&sim->scheduler.cond,
			&sim->scheduler.mutex, &deadline));
}

bool	wait_phase(t_sim *sim, long duration_ms)
{
	struct timespec	deadline;
	int				status;
	long			end_at;
	bool			not_stopped;

	pthread_mutex_lock(&sim->scheduler.mutex);
	end_at = get_time_ms() + duration_ms;
	deadline = ms_to_timespec(end_at);
	while (!sim->stopped && get_time_ms() < end_at)
	{
		status = pthread_cond_timedwait(&sim->scheduler.cond,
				&sim->scheduler.mutex, &deadline);
		if (status != 0 && status != ETIMEDOUT)
		{
			sim->stopped = true;
			pthread_cond_broadcast(&sim->scheduler.cond);
			break ;
		}
	}
	not_stopped = !sim->stopped;
	pthread_mutex_unlock(&sim->scheduler.mutex);
	return (not_stopped);
}
