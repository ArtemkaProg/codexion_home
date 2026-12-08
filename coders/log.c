/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   log.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/08 12:51:05 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

void	log_event(t_coder *coder, const char *event)
{
	t_sim	*sim;

	sim = coder->sim;
	printf("%ld %d %s\n",
		get_time_ms() - sim->start_time, coder->id, event);
}
