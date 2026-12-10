/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_request.c                                :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/10 12:32:35 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static bool	give_dongles(t_sim *sim, t_request *request)
{
	t_coder		*coder;
	t_dongle	*left;
	t_dongle	*right;
	long		now;

	coder = &sim->coders[request->coder_id - 1];
	left = &sim->dongles[coder->left_dongle];
	right = &sim->dongles[coder->right_dongle];
	now = get_time_ms();
	if (left == right)
		return (false);
	if (left->owner_id != -1 || right->owner_id != -1)
		return (false);
	if (left->available_at > now || right->available_at > now)
		return (false);
	left->owner_id = coder->id;
	right->owner_id = coder->id;
	printf("%ld %d has taken a dongle\n",
		get_time_ms() - sim->start_time, request->coder_id);
	printf("%ld %d has taken a dongle\n",
		get_time_ms() - sim->start_time, request->coder_id);
	return (true);
}

static bool	request_ready(t_sim *sim, t_request *request)
{
	t_coder		*coder;
	t_dongle	*left;
	t_dongle	*right;
	long		now;

	coder = &sim->coders[request->coder_id - 1];
	left = &sim->dongles[coder->left_dongle];
	right = &sim->dongles[coder->right_dongle];
	now = get_time_ms();
	if (left == right)
		return (false);
	if (left->owner_id != -1 || right->owner_id != -1)
		return (false);
	if (left->available_at > now || right->available_at > now)
		return (false);
	return (true);
}

static int	find_available_request(t_sim *sim)
{
	bool		(*cmp)(t_request *, t_request *);
	int			i;
	int			best;
	t_scheduler	*scheduler;

	scheduler = &sim->scheduler;
	cmp = fifo_request;
	if (sim->config.scheduler == EDF)
		cmp = edf_request;
	best = -1;
	i = 0;
	while (i < scheduler->size)
	{
		if (request_ready(sim, &scheduler->heap[i])
			&& (sim->config.scheduler == EDF
				|| request_has_priority(sim, i)))
		{
			if (best == -1
				|| cmp(&scheduler->heap[i], &scheduler->heap[best]))
				best = i;
		}
		i++;
	}
	return (best);
}

static void	remove_request(t_scheduler *scheduler, int index,
			bool (*cmp)(t_request *, t_request *))
{
	int	parent;

	scheduler->size--;
	if (index == scheduler->size)
		return ;
	scheduler->heap[index] = scheduler->heap[scheduler->size];
	parent = (index - 1) / 2;
	if (index > 0
		&& cmp(&scheduler->heap[index], &scheduler->heap[parent]))
		heapify_up(scheduler->heap, index, cmp);
	else
		heapify_down(scheduler->heap, scheduler->size, index, cmp);
}

bool	process_requests(t_sim *sim)
{
	t_request	request;
	int			index;
	bool		(*cmp)(t_request *, t_request *);

	index = find_available_request(sim);
	if (index == -1)
		return (false);
	request = sim->scheduler.heap[index];
	if (!give_dongles(sim, &request))
		return (false);
	cmp = fifo_request;
	if (sim->config.scheduler == EDF)
		cmp = edf_request;
	remove_request(&sim->scheduler, index, cmp);
	pthread_cond_broadcast(&sim->scheduler.cond);
	return (true);
}
