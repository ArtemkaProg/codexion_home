/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_heap.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/08 12:15:29 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	heapify_up(t_request *heap, int i,
			bool (*cmp)(t_request *, t_request *))
{
	int			parent;
	t_request	temp;

	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (!cmp(&heap[i], &heap[parent]))
			break ;
		temp = heap[i];
		heap[i] = heap[parent];
		heap[parent] = temp;
		i = parent;
	}
}

void	heapify_down(t_request *heap, int size, int i,
			bool (*cmp)(t_request *, t_request *))
{
	int			left;
	int			right;
	int			smallest;
	t_request	temp;

	while (1)
	{
		left = 2 * i + 1;
		right = 2 * i + 2;
		smallest = i;
		if (left < size && cmp(&heap[left], &heap[smallest]))
			smallest = left;
		if (right < size && cmp(&heap[right], &heap[smallest]))
			smallest = right;
		if (smallest == i)
			break ;
		temp = heap[i];
		heap[i] = heap[smallest];
		heap[smallest] = temp;
		i = smallest;
	}
}
