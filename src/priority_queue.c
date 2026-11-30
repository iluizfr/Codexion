/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   priority_queue.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42lisboa.com    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/04 13:43:04 by lde-frei          #+#    #+#             */
/*   Updated: 2026/11/30 12:16:43 by lde-frei         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * @brief Adds a new request to the priority queue.
 * @param queue Pointer to the priority queue.
 * @param coder Pointer to the coder making the request.
 * @param deadline Deadline used to determine priority in EDF mode.
 * @returns 1 if the request is successfully added, or 0 if the queue is full.
 * @note Assigns an insertion order to the request and restores the heap
 * property using heap_up(). Wakes up threads waiting on the condition
 * variable after inserting the request.
 */
int	enqueue(t_priority_queue *queue, t_coder *coder, long deadline)
{
	int	index;

	if (queue->size >= queue->capacity)
		return (0);
	index = queue->size;
	queue->heap[index].coder = coder;
	queue->heap[index].deadline = deadline;
	queue->heap[index].order = queue->next_order++;
	queue->size++;
	heap_up(queue, index);
	pthread_cond_broadcast(&queue->cond);
	return (1);
}

/**
 * @brief Removes a specific coder's request from the priority queue.
 * @param queue Pointer to the priority queue.
 * @param coder Pointer to the coder whose request should be removed.
 * @returns 1 if the request is found and removed, or 0 if it is not found.
 * @note Replaces the removed request with the last heap element. Then,
 * restores the heap property by moving the replacement up or down,
 * depending on its priority relative to its parent.
 */
int	remove_from_queue(t_priority_queue *queue, t_coder *coder)
{
	int	i;

	i = 0;
	while (i < queue->size && queue->heap[i].coder != coder)
		i++;
	if (i == queue->size)
		return (0);
	queue->size--;
	if (i < queue->size)
	{
		queue->heap[i] = queue->heap[queue->size];
		if (i > 0 && higher_priority(queue, i, (i - 1) / 2))
			heap_up(queue, i);
		else
			heap_down(queue, i);
	}
	pthread_cond_broadcast(&queue->cond);
	return (1);
}

/**
 * @brief Destroys the priority queue and releases its resources.
 * @param queue Pointer to the priority queue.
 * @note Destroys the condition variable and mutex, frees the heap memory,
 * and resets the queue's heap pointer, size, and capacity.
 */
void	destroy_priority_queue(t_priority_queue *queue)
{
	pthread_cond_destroy(&queue->cond);
	pthread_mutex_destroy(&queue->mutex);
	free(queue->heap);
	queue->heap = NULL;
	queue->size = 0;
	queue->capacity = 0;
}
