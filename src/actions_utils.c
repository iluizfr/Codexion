/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   actions_utils.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42lisboa.com    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/03 14:33:49 by lde-frei          #+#    #+#             */
/*   Updated: 2026/11/07 18:38:40 by lde-frei         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * @brief Attempts to lock both dongles and checks if their cooldown periods
 * have expired. If either dongle is still on cooldown, both mutexes are
 * unlocked and the function returns failure.
 * @param first Pointer to the first dongle.
 * @param second Pointer to the second dongle.
 * @returns (1) if both dongles are successfully locked and available (0)
 * otherwise.
 */
static int	lock_dongles(t_dongle *first, t_dongle *second)
{
	pthread_mutex_lock(&first->mutex);
	pthread_mutex_lock(&second->mutex);
	if (get_time() < first->avaliable_at
		|| get_time() < second->avaliable_at)
	{
		pthread_mutex_unlock(&second->mutex);
		pthread_mutex_unlock(&first->mutex);
		return (0);
	}
	return (1);
}

/**
 * @brief Checks whether the given coder has the highest priority in the
 * priority queue. Since the queue is implemented as a heap, the element
 * at index 0 represents the coder with the highest priority according
 * to the selected scheduling algorithm (FIFO or EDF).
 * @param queue Pointer to the priority queue containing the waiting coders.
 * @param coder Pointer to the coder whose position is being checked.
 * @returns (1) if the coder is at the front of the queue (0) otherwise.
 */
static int	is_first_in_queue(t_priority_queue *queue, t_coder *coder)
{
	if (queue->size == 0)
		return (0);
	return (queue->heap[0].coder == coder);
}

/**
 * @brief Adds a coder to the priority queue, assigning a deadline based
 * on the time of their last compilation and the maximum allowed time
 * before burnout. The manager mutex protects access to the coder's
 * last compilation time and burnout limit, while the queue mutex
 * ensures thread-safe insertion. If the insertion fails, the queue
 * mutex is released before returning.
 * @param coder Pointer to the coder being added to the queue.
 * @param queue Pointer to the priority queue where the coder will be inserted.
 * @returns (1) if the coder is successfully added to the queue (0) if
 * the insertion fails.
 */
static int	queue_coder(t_coder *coder, t_priority_queue *queue)
{
	long	deadline;

	pthread_mutex_lock(&coder->manager->mutex);
	deadline = coder->last_compile + coder->manager->time_to_burnout;
	pthread_mutex_unlock(&coder->manager->mutex);
	pthread_mutex_lock(&queue->mutex);
	if (!enqueue(queue, coder, deadline))
	{
		pthread_mutex_unlock(&queue->mutex);
		return (0);
	}
	pthread_mutex_unlock(&queue->mutex);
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
static void	remove_coder(t_priority_queue *queue, t_coder *coder)
{
	pthread_mutex_lock(&queue->mutex);
	remove_from_queue(queue, coder);
	if (queue->acquiring == coder)
		queue->acquiring = NULL;
	pthread_cond_broadcast(&queue->cond);
	pthread_mutex_unlock(&queue->mutex);
}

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
static void	release_reservation(t_priority_queue *queue, t_coder *coder)
{
	pthread_mutex_lock(&queue->mutex);
	if (queue->acquiring == coder)
		queue->acquiring = NULL;
	pthread_cond_broadcast(&queue->cond);
	pthread_mutex_unlock(&queue->mutex);
}

int	wait_dongles(t_coder *coder, t_dongle **first, t_dongle **second)
{
	t_priority_queue	*queue;

	queue = &coder->manager->priority_queue;
	if (!queue_coder(coder, queue))
		return (0);
	while (1)
	{
		pthread_mutex_lock(&queue->mutex);
		if (is_stopped(coder->manager))
		{
			pthread_mutex_unlock(&queue->mutex);
			break ;
		}
		if (queue->acquiring || !is_first_in_queue(queue, coder))
		{
			pthread_cond_wait(&queue->cond, &queue->mutex);
			pthread_mutex_unlock(&queue->mutex);
			continue ;
		}
		queue->acquiring = coder;
		pthread_mutex_unlock(&queue->mutex);
		if (!lock_dongles(*first, *second))
		{
			release_reservation(queue, coder);
			usleep(1000);
			continue ;
		}
		if (is_stopped(coder->manager))
		{
			pthread_mutex_unlock(&(*second)->mutex);
			pthread_mutex_unlock(&(*first)->mutex);
			remove_coder(queue, coder);
			return (0);
		}
		remove_coder(queue, coder);
		return (1);
	}
	remove_coder(queue, coder);
	return (0);
}
