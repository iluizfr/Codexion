/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   manager_routine.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/02 17:19:18 by lde-frei          #+#    #+#             */
/*   Updated: 2026/11/10 20:45:41 by lde-frei         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * @brief Creates a thread for each coder and starts its execution using
 * coder_routine(). If thread creation fails, stops the simulation and
 * exits the loop. Tracks the number of successfully created threads
 * so they can be joined later.
 * @param manager Pointer to the manager containing the coders and
 * simulation data.
 * @returns Number of successfully created coder threads.
 */
static int	create_coders(t_manager *manager)
{
	int	i;
	int	created_coders;

	i = 0;
	created_coders = 0;
	while (i < manager->data.number_of_coders)
	{
		if (pthread_create(&manager->coders[i].thread, NULL,
				coder_routine, &manager->coders[i]) != 0)
		{
			stop_simulation(manager);
			break ;
		}
		created_coders++;
		i++;
	}
	return (created_coders);
}

/* All coders request their first dongles at simulation start. */
static void	initial_queue(t_manager *manager)
{
	int	i;
	int	n;

	i = 0;
	n = manager->data.number_of_coders;
	if (n == 1)
		return ;
	while (i < n)
	{
		enqueue(&manager->priority_queue, &manager->coders[i],
			manager->start_time + manager->time_to_burnout);
		i += 2;
	}
	i = 1;
	while (i < n)
	{
		enqueue(&manager->priority_queue, &manager->coders[i],
			manager->start_time + manager->time_to_burnout);
		i += 2;
	}
}

/**
 * @brief Manages the simulation lifecycle by creating the monitor thread
 * and coder threads and waiting for all created coders to finish.
 * If monitor thread creation fails,
 * stops the simulation, destroys the initialized mutexes and returns.
 * After all coders finish, stops the simulation, joins the monitor
 * thread and releases the priority queue and mutex resources.
 * @param manager Pointer to the manager containing the simulation data
 * and thread references.
 * @returns None.
 */
void	manager_routine(t_manager *manager)
{
	int	i;
	int	created_coders;

	i = 0;
	initial_queue(manager);
	if (pthread_create(&manager->monitor_thread,
			NULL, monitor_routine, manager) != 0)
	{
		stop_simulation(manager);
		destroy_priority_queue(&manager->priority_queue);
		destroy_mutex(manager);
		return ;
	}
	created_coders = create_coders(manager);
	while (i < created_coders)
		pthread_join(manager->coders[i++].thread, NULL);
	stop_simulation(manager);
	pthread_join(manager->monitor_thread, NULL);
	destroy_priority_queue(&manager->priority_queue);
	destroy_mutex(manager);
}
