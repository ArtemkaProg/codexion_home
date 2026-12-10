/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/10 12:20:09 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

bool	fifo_request(t_request *a, t_request *b)
{
	return (a->sequence < b->sequence);
}

bool	edf_request(t_request *a, t_request *b)
{
	if (a->deadline != b->deadline)
		return (a->deadline < b->deadline);
	return (a->sequence < b->sequence);
}

// static bool	edf_has_priority(t_sim *sim, int index)
// {
// 	t_request	*heap;
// 	t_coder		*first;
// 	t_coder		*current;

// 	if (index == 0)
// 		return (true);
// 	heap = sim->scheduler.heap;
// 	first = &sim->coders[heap[0].coder_id - 1];
// 	current = &sim->coders[heap[index].coder_id - 1];
// 	return (first->left_dongle == current->left_dongle
// 		|| first->left_dongle == current->right_dongle
// 		|| first->right_dongle == current->left_dongle
// 		|| first->right_dongle == current->right_dongle);
// }

bool	requests_conflict(t_coder *a, t_coder *b)
{
	return (a->left_dongle == b->left_dongle
		|| a->left_dongle == b->right_dongle
		|| a->right_dongle == b->left_dongle
		|| a->right_dongle == b->right_dongle);
}

bool	request_has_priority(t_sim *sim, int index)
{
	t_request	*heap;
	bool		(*cmp)(t_request *, t_request *);
	int			i;

	heap = sim->scheduler.heap;
	cmp = fifo_request;
	if (sim->config.scheduler == EDF)
		cmp = edf_request;
	i = 0;
	while (i < sim->scheduler.size)
	{
		if (i != index && cmp(&heap[i], &heap[index]))
		{
			if (requests_conflict(
					&sim->coders[heap[i].coder_id - 1],
					&sim->coders[heap[index].coder_id - 1]))
				return (false);
		}
		i++;
	}
	return (true);
}

void	push_request(t_sim *sim, t_request request)
{
	t_scheduler	*scheduler;
	bool		(*cmp)(t_request *, t_request *);

	scheduler = &sim->scheduler;
	scheduler->heap[scheduler->size] = request;
	scheduler->size++;
	cmp = fifo_request;
	if (sim->config.scheduler == EDF)
		cmp = edf_request;
	heapify_up(scheduler->heap, scheduler->size - 1, cmp);
}
