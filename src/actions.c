/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   actions.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42lisboa.com    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/02 17:18:56 by lde-frei          #+#    #+#             */
/*   Updated: 2026/11/30 12:13:45 by lde-frei         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * @brief Performs the refactoring action by logging the activity and
 * waiting for the configured refactoring time.
 * @param coder Pointer to the coder performing the refactoring.
 * @returns None.
 */
void	refactor(t_coder *coder)
{
	if (is_stopped(coder->manager))
		return ;
	log_message(coder->manager, coder->id, "is refactoring");
	wait_time(coder->manager, coder->manager->data.time_to_refactor);
}

/**
 * @brief Performs the debugging action by logging the activity and
 * waiting for the configured debugging time.
 * @param coder Pointer to the coder performing the debugging.
 * @returns None.
 */
void	debug(t_coder *coder)
{
	if (is_stopped(coder->manager))
		return ;
	log_message(coder->manager, coder->id, "is debugging");
	wait_time(coder->manager, coder->manager->data.time_to_debug);
}

/**
 * @brief Releases a dongle, updates its next availability time based on
 * its cooldown period and wakes up threads waiting in the priority queue.
 * @param dongle Pointer to the dongle being released.
 * @param manager Pointer to the manager containing the priority queue.
 * @returns None.
 */
void	release_dongle(t_dongle *dongle, t_manager *manager)
{
	t_priority_queue	*queue;

	queue = &manager->priority_queue;
	pthread_mutex_lock(&queue->mutex);
	pthread_mutex_lock(&dongle->mutex);
	dongle->avaliable_at = get_time() + dongle->dongle_cooldown;
	dongle->busy = 0;
	pthread_mutex_unlock(&dongle->mutex);
	pthread_cond_broadcast(&queue->cond);
	pthread_mutex_unlock(&queue->mutex);
}

/**
 * @brief Determines the order in which the coder acquires the dongles
 * based on their IDs to ensure a consistent locking order and avoid
 * potential deadlocks. Then calls wait_dongles() to acquire both
 * dongles while respecting their cooldown periods.
 * @param coder Pointer to the coder attempting to acquire the dongles.
 * @param first Pointer to the first dongle to be acquired.
 * @param second Pointer to the second dongle to be acquired.
 * @returns (1) if both dongles are successfully acquired (0) otherwise.
 * @note Dongles are always acquired in ascending order of their IDs.
 * This prevents circular waiting, since all coders follow the same
 * locking order instead of acquiring dongles in different directions.
 * Without this rule, two coders could each hold one dongle while waiting
 * for the other, resulting in a deadlock.
 */
int	acquire_dongles(t_coder *coder, t_dongle **first, t_dongle **second)
{
	if (coder->left_dongle->dongle_id < coder->right_dongle->dongle_id)
	{
		*first = coder->left_dongle;
		*second = coder->right_dongle;
	}
	else
	{
		*first = coder->right_dongle;
		*second = coder->left_dongle;
	}
	if (wait_dongles(coder, first, second))
		return (1);
	return (0);
}

/**
 * @brief Performs the compilation action by acquiring both dongles,
 * updating the coder's last compilation time and compilation count,
 * and waiting for the configured compilation duration. After compiling,
 * both dongles are released and their cooldown periods are updated.
 * If the simulation has stopped after acquiring the dongles, they are
 * unlocked and the function returns without compiling.
 * @param coder Pointer to the coder performing the compilation.
 * @param manager Pointer to the manager containing the simulation data.
 * @returns (1) if the compilation is successfully performed (0) if the
 * dongles cannot be acquired or the simulation has stopped.
 */
int	compile(t_coder *coder, t_manager *manager)
{
	t_dongle	*first;
	t_dongle	*second;
	int			started;

	if (!acquire_dongles(coder, &first, &second))
		return (0);
	started = start_compile(coder, manager);
	if (started)
		wait_time(manager, manager->data.time_to_compile);
	pthread_mutex_lock(&manager->mutex);
	if (started && !manager->stop)
	{
		coder->compile_count++;
		if (coder->compile_count == coder->compiles_required)
			coder->finished = 1;
	}
	pthread_mutex_unlock(&manager->mutex);
	release_dongle(second, manager);
	release_dongle(first, manager);
	return (started);
}
