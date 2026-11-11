/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor_routine.c                                  :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42lisboa.com    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/02 17:19:22 by lde-frei          #+#    #+#             */
/*   Updated: 2026/11/10 20:25:54 by lde-frei         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * @brief Handles a coder burnout by logging the event and waking up
 * threads waiting in the priority queue.
 * @param manager Pointer to the manager structure.
 * @param id ID of the burned-out coder. If 0, no action is performed.
 */
static void	burned(t_manager *manager, int id)
{
	if (id != 0)
	{
		log_message(manager, id, "burned out", "\33[31m");
		pthread_mutex_lock(&manager->priority_queue.mutex);
		pthread_cond_broadcast(&manager->priority_queue.cond);
		pthread_mutex_unlock(&manager->priority_queue.mutex);
	}
}

/**
 * @brief Monitors all coders and stops the simulation if a coder exceeds
 * the allowed time without compiling.
 * @param manager Pointer to the manager structure.
 * @param burned_id ID of the coder who burned out, or 0 if none was found.
 */
static void	watch_for_burnout(t_manager *manager, int burned_id)
{
	int	i;

	while (!is_stopped(manager))
	{
		burned_id = 0;
		pthread_mutex_lock(&manager->mutex);
		i = 0;
		while (i < manager->data.number_of_coders)
		{
			if (!manager->coders[i].finished
				&& has_burned(&manager->coders[i]))
			{
				burned_id = manager->coders[i].id;
				manager->coders[i].burned = 1;
				manager->stop = 1;
				break ;
			}
			i++;
		}
		pthread_mutex_unlock(&manager->mutex);
		burned(manager, burned_id);
		usleep(1000);
	}
}

/**
 * @brief Executes the monitor thread routine by initializing the
 * monitoring variables and calling watch_for_burnout() to continuously
 * check whether any coder has exceeded the allowed time without compiling.
 * @param arg Pointer to the manager structure passed to the thread.
 * @returns NULL when the monitor routine finishes execution.
 */
void	*monitor_routine(void *arg)
{
	int			burned_id;
	t_manager	*manager;

	burned_id = 0;
	manager = (t_manager *)arg;
	watch_for_burnout(manager, burned_id);
	return (NULL);
}
