/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   wait_dongles.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42lisboa.com    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/03 14:33:49 by lde-frei          #+#    #+#             */
/*   Updated: 2026/11/11 21:48:23 by lde-frei         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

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

int	wait_dongles(t_coder *coder, t_dongle **first, t_dongle **second)
{
	t_priority_queue	*queue;
	int					flag;

	queue = &coder->manager->priority_queue;
	if (!queue_coder(coder, queue))
		return (0);
	while (1)
	{
		pthread_mutex_lock(&queue->mutex);
		flag = verify_cond(queue, coder, first, second);
		if (flag == -2)
			continue ;
		if (flag == 0)
			return (0);
		remove_coder(queue, coder);
		return (1);
	}
}
