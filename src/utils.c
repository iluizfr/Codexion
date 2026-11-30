/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42lisboa.com    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/02 17:19:42 by lde-frei          #+#    #+#             */
/*   Updated: 2026/11/30 12:14:50 by lde-frei         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * @brief Checks if the manager is stopped.
 * @param manager The struct manager.
 * @returns (1) if stopped (0) otherwise.
 */
int	is_stopped(t_manager *manager)
{
	int	stopped;

	pthread_mutex_lock(&manager->mutex);
	stopped = manager->stop;
	pthread_mutex_unlock(&manager->mutex);
	return (stopped);
}

/**
 * @brief Stops the simulation and wakes up threads
 * waiting in the priority queue.
 * @param manager The struct manager.
 * @returns None.
 */
void	stop_simulation(t_manager *manager)
{
	pthread_mutex_lock(&manager->mutex);
	manager->stop = 1;
	pthread_mutex_unlock(&manager->mutex);
	pthread_mutex_lock(&manager->priority_queue.mutex);
	pthread_cond_broadcast(&manager->priority_queue.cond);
	pthread_mutex_unlock(&manager->priority_queue.mutex);
}

/**
 * @brief Prints a formatted message to the terminal in a thread-safe manner.
 * @param manager The struct manager.
 * @param coder_id The ID of the coder.
 * @param message The message to be displayed.
 * @returns None.
 */
void	log_message(t_manager *manager, int coder_id,
		const char *message)
{
	pthread_mutex_lock(&manager->mutex);
	pthread_mutex_lock(&manager->log_mutex);
	if (!manager->stop || strcmp(message, "burned out") == 0)
		printf("%ld %d %s\n", elapsed_time(manager), coder_id, message);
	pthread_mutex_unlock(&manager->log_mutex);
	pthread_mutex_unlock(&manager->mutex);
}

/**
 * @brief Checks if the coder still needs to compile.
 * @param coder The struct coder.
 * @param compiles_required The minimum number of compilations required.
 * @returns (1) if more compilations are needed (0) otherwise.
 */
int	need_to_compile(t_coder *coder, int compiles_required)
{
	int	compile_count;

	pthread_mutex_lock(&coder->manager->mutex);
	compile_count = coder->compile_count;
	pthread_mutex_unlock(&coder->manager->mutex);
	return (compile_count < compiles_required);
}

/**
 * @brief Destroys all mutexes used in manager struct.
 * @param manager The struct manager.
 * @returns None.
 */
void	destroy_mutex(t_manager *manager)
{
	int	i;

	i = 0;
	while (i < manager->data.number_of_coders)
	{
		pthread_mutex_destroy(&manager->dongles[i].mutex);
		i++;
	}
	pthread_mutex_destroy(&manager->mutex);
	pthread_mutex_destroy(&manager->log_mutex);
}
