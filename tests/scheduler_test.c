/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   scheduler_test.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: avalchuk <avalchuk@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/08 12:15:29 by avalchuk          #+#    #+#             */
/*   Updated: 2026/12/08 12:28:27 by avalchuk         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

// #include "../coders/codexion.h"

// static int run_test(t_scheduler_type type)
// {
//     t_sim       sim;
//     t_request   request;
//     int         winner;

//     sim.config.number_of_coders = 5;
//     sim.config.scheduler = type;
//     if (!init_sim(&sim))
//         return (-1);
//     pthread_mutex_lock(&sim.scheduler.mutex);

//     request = (t_request){0};
//     request.coder_id = 1;
//     request.sequence = 10;
//     request.deadline = sim.start_time + 9000;
//     push_request(&sim, request);

//     request.coder_id = 3;
//     request.sequence = 11;
//     request.deadline = sim.start_time + 6000;
//     push_request(&sim, request);

//     process_requests(&sim);

//     winner = 0;
//     if (sim.dongles[0].owner_id == 1)
//         winner = 1;
//     else if (sim.dongles[2].owner_id == 3)
//         winner = 3;

//     pthread_mutex_unlock(&sim.scheduler.mutex);
//     clean_sim(&sim);
//     return (winner);
// }

// int main(void)
// {
//     int fifo_winner;
//     int edf_winner;

//     fifo_winner = run_test(FIFO);
//     edf_winner = run_test(EDF);

//     printf("FIFO winner: Coder %d\n", fifo_winner);
//     printf("EDF winner: Coder %d\n", edf_winner);

//     if (fifo_winner != 1 || edf_winner != 3)
//         return (1);
//     return (0);
// }