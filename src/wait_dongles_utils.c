/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   wait_dongles_utils.c                               :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42lisboa.com    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/09 15:06:54 by lde-frei          #+#    #+#             */
/*   Updated: 2026/11/30 11:56:34 by lde-frei         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * @brief Releases the current reservation of a coder in the priority queue.
 * If the specified coder is marked as the one acquiring the dongles,
 * its reservation is cleared by setting the acquiring pointer to NULL.
 * The queue mutex protects access to the reservation status, while the
 * condition variable broadcast wakes up all waiting threads so they can
 * recheck their eligibility to acquire the dongles.
 * @param queue Pointer to the priority queue containing the reservation.
 * @param coder Pointer to the coder whose reservation will be released.
 * @returns None.
 */
void	release_reservation(t_priority_queue *queue, t_coder *coder)
{
	pthread_mutex_lock(&queue->mutex);
	if (queue->acquiring == coder)
		queue->acquiring = NULL;
	pthread_cond_broadcast(&queue->cond);
	pthread_mutex_unlock(&queue->mutex);
}

/**
 * @brief Attempts to lock both dongles and checks if their cooldown periods
 * have expired. If either dongle is still on cooldown, both mutexes are
 * unlocked and the function returns failure. Otherwise marks both busy.
 * @param first Pointer to the first dongle.
 * @param second Pointer to the second dongle.
 * @returns (1) if both dongles are successfully reserved (0)
 * otherwise.
 */
int	lock_dongles(t_dongle *first, t_dongle *second)
{
	pthread_mutex_lock(&first->mutex);
	pthread_mutex_lock(&second->mutex);
	if (first->busy || second->busy || get_time() < first->avaliable_at
		|| get_time() < second->avaliable_at)
	{
		pthread_mutex_unlock(&second->mutex);
		pthread_mutex_unlock(&first->mutex);
		return (0);
	}
	first->busy = 1;
	second->busy = 1;
	pthread_mutex_unlock(&second->mutex);
	pthread_mutex_unlock(&first->mutex);
	return (1);
}

/**
 * Checks if any higher-priority coder is waiting for the same dongles.
 * Coders using independent dongles do not block one another.
 */
int	is_first_in_queue(t_priority_queue *queue, t_coder *coder)
{
	int			i;
	int			index;
	t_coder		*other;

	index = 0;
	while (index < queue->size && queue->heap[index].coder != coder)
		index++;
	if (index == queue->size)
		return (0);
	i = 0;
	while (i < queue->size)
	{
		other = queue->heap[i].coder;
		if ((coder->left_dongle == other->right_dongle
				|| coder->right_dongle == other->left_dongle)
			&& higher_priority(queue, i, index))
			return (0);
		i++;
	}
	return (1);
}

/**
 * @brief Removes a specific coder from the priority queue and releases
 * its acquisition status if it is currently marked as the coder acquiring
 * the dongles. The queue mutex ensures that all modifications are
 * performed safely while other threads may be accessing the queue.
 * After removal, a condition variable broadcast wakes up all threads
 * waiting for changes in the queue, allowing them to check their
 * eligibility to acquire the dongles again.
 * @param queue Pointer to the priority queue from which the coder will
 * be removed.
 * @param coder Pointer to the coder being removed from the queue.
 * @returns None.
 */
void	remove_coder(t_priority_queue *queue, t_coder *coder)
{
	pthread_mutex_lock(&queue->mutex);
	remove_from_queue(queue, coder);
	if (queue->acquiring == coder)
		queue->acquiring = NULL;
	pthread_cond_broadcast(&queue->cond);
	pthread_mutex_unlock(&queue->mutex);
}

int	verify_cond(t_priority_queue *queue, t_coder *coder,
	t_dongle **first, t_dongle **second)
{
	if (is_stopped(coder->manager))
	{
		remove_from_queue(queue, coder);
		pthread_mutex_unlock(&queue->mutex);
		return (0);
	}
	if (queue->acquiring || !is_first_in_queue(queue, coder))
	{
		pthread_cond_wait(&queue->cond, &queue->mutex);
		pthread_mutex_unlock(&queue->mutex);
		return (-2);
	}
	if (!lock_dongles(*first, *second))
	{
		pthread_mutex_unlock(&queue->mutex);
		usleep(1000);
		return (-2);
	}
	queue->acquiring = coder;
	pthread_mutex_unlock(&queue->mutex);
	return (1);
}
