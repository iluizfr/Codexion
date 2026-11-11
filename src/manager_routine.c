/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   manager_routine.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42lisboa.com    +#+  +:+       +#+        */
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

/**
 * @brief Analyzes and displays the simulation results, including the
 * number of coders who completed all required compilations, the total
 * elapsed time and the ID of any coder who burned out. Uses the manager
 * mutex to ensure safe access to the coders' status.
 * @param manager Pointer to the manager containing the simulation data.
 * @returns None.
 */
static void	analyze(t_manager *manager)
{
	int	i;
	int	count;
	int	burned_id;

	i = 0;
	count = 0;
	burned_id = 0;
	pthread_mutex_lock(&manager->mutex);
	while (i < manager->data.number_of_coders)
	{
		if (manager->coders[i].finished)
			count++;
		if (manager->coders[i].burned)
			burned_id = manager->coders[i].id;
		i++;
	}
	printf("========== RESULTS ==========\n");
	printf("Coders finished: %d/%d\n", count, manager->data.number_of_coders);
	printf("Elapsed time: %ldms, %.1fs\n",
		get_time() - manager->start_time,
		(get_time() - manager->start_time) / 1000.0);
	if (burned_id)
		printf("Coder burned id: %d\n", burned_id);
	pthread_mutex_unlock(&manager->mutex);
}

/**
 * @brief Manages the simulation lifecycle by creating the monitor thread
 * and coder threads, waiting for all created coders to finish and
 * analyzing the simulation results. If monitor thread creation fails,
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
	if (pthread_create(&manager->monitor_thread,
			NULL, monitor_routine, manager) != 0)
	{
		stop_simulation(manager);
		destroy_mutex(manager);
		return ;
	}
	created_coders = create_coders(manager);
	while (i < created_coders)
		pthread_join(manager->coders[i++].thread, NULL);
	analyze(manager);
	stop_simulation(manager);
	pthread_join(manager->monitor_thread, NULL);
	destroy_priority_queue(&manager->priority_queue);
	destroy_mutex(manager);
}
