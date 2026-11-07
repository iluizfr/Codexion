/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   priority_queue.c                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42lisboa.com    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/04 13:43:04 by lde-frei          #+#    #+#             */
/*   Updated: 2026/11/07 19:45:14 by lde-frei         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * @brief Initializes the priority queue and its synchronization mechanisms.
 * @param queue Pointer to the priority queue to initialize.
 * @param capacity Maximum number of requests the queue can hold.
 * @param scheduler Scheduler mode, either "fifo" or "edf".
 * @returns 1 on successful initialization, or 0 if initialization fails.
 * @note Allocates memory for the heap, initializes its fields, and creates
 * the mutex and condition variable used to synchronize access between threads.
 * If either synchronization mechanism fails to initialize, previously
 * allocated resources are released.
 */
int	init_priority_queue(t_priority_queue *queue, int capacity, char *scheduler)
{
	if (capacity <= 0)
		return (0);
	queue->heap = malloc(sizeof(t_request) * capacity);
	if (!queue->heap)
		return (0);
	queue->size = 0;
	queue->acquiring = NULL;
	queue->capacity = capacity;
	queue->next_order = 0;
	queue->edf = (strcmp(scheduler, "edf") == 0);
	if (pthread_mutex_init(&queue->mutex, NULL) != 0)
	{
		free(queue->heap);
		return (0);
	}
	if (pthread_cond_init(&queue->cond, NULL) != 0)
	{
		pthread_mutex_destroy(&queue->mutex);
		free(queue->heap);
		return (0);
	}
	return (1);
}

/**
 * @brief Adds a new request to the priority queue.
 * @param queue Pointer to the priority queue.
 * @param coder Pointer to the coder making the request.
 * @param deadline Deadline used to determine priority in EDF mode.
 * @returns 1 if the request is successfully added, or 0 if the queue is full.
 * @note Assigns an insertion order to the request and restores the heap
 * property using heapify_up(). Wakes up threads waiting on the condition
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
	heapify_up(queue, index);
	pthread_cond_broadcast(&queue->cond);
	return (1);
}

/**
 * @brief Removes and returns the highest-priority request from the queue.
 * @param queue Pointer to the priority queue.
 * @returns Pointer to the coder whose request had the highest priority,
 * or NULL if the queue is empty.
 * @note Replaces the root with the last element and calls heapify_down()
 * to restore the heap property. Broadcasts the condition variable to
 * wake up threads waiting for queue changes.
 */
t_coder	*dequeue(t_priority_queue *queue)
{
	t_coder	*coder;

	if (queue->size == 0)
		return (NULL);
	coder = queue->heap[0].coder;
	queue->size--;
	if (queue->size > 0)
	{
		queue->heap[0] = queue->heap[queue->size];
		heapify_down(queue, 0);
	}
	pthread_cond_broadcast(&queue->cond);
	return (coder);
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
			heapify_up(queue, i);
		else
			heapify_down(queue, i);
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
