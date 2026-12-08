/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler.c                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/08 12:40:09 by avalchuk         ###   ########.fr       */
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
