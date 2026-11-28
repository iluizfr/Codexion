/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   priority_queue_utils.c                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/07 19:41:34 by lde-frei          #+#    #+#             */
/*   Updated: 2026/11/28 14:51:09 by lde-frei         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * @brief Compares two requests to determine which has higher priority.
 * @param queue Pointer to the priority queue.
 * @param a Index of the first request in the heap.
 * @param b Index of the second request in the heap.
 * @returns 1 if request a has higher priority, otherwise 0.
 * @note In EDF mode, the request with the earliest deadline has priority.
 * If deadlines are equal, or FIFO mode is active, insertion order is used.
 */
int	higher_priority(t_priority_queue *queue, int a, int b)
{
	if (queue->edf)
	{
		if (queue->heap[a].deadline != queue->heap[b].deadline)
			return (queue->heap[a].deadline < queue->heap[b].deadline);
	}
	return (queue->heap[a].order < queue->heap[b].order);
}

/**
 * @brief Swaps the contents of two request structures.
 * @param a Pointer to the first request.
 * @param b Pointer to the second request.
 */
void	swap(t_request *a, t_request *b)
{
	t_request	temp;

	temp = *a;
	*a = *b;
	*b = temp;
}

/**
 * @brief Restores the heap property by moving an element towards the root.
 * @param queue Pointer to the priority queue.
 * @param index Index of the element to move.
 * @note After an insertion, the new element may have higher priority than
 * its parent. This function repeatedly swaps it with its parent until the
 * heap property is restored or the element reaches the root.
 */
void	heapify_up(t_priority_queue *queue, int index)
{
	int	parent;

	while (index > 0)
	{
		parent = (index - 1) / 2;
		if (!higher_priority(queue, index, parent))
			break ;
		swap(&queue->heap[index], &queue->heap[parent]);
		index = parent;
	}
}

/**
 * @brief Restores the heap property by moving an element towards the leaves.
 * @param queue Pointer to the priority queue.
 * @param index Index of the element to move.
 * @note After removing the root, the last element is moved to the root.
 * This function compares it with its children and swaps it with the
 * higher-priority child until the heap property is restored.
 */
void	heapify_down(t_priority_queue *queue, int index)
{
	int	left;
	int	right;
	int	smallest;

	while (1)
	{
		left = 2 * index + 1;
		right = 2 * index + 2;
		smallest = index;
		if (left < queue->size && higher_priority(queue, left, smallest))
			smallest = left;
		if (right < queue->size && higher_priority(queue, right, smallest))
			smallest = right;
		if (smallest == index)
			break ;
		swap(&queue->heap[index], &queue->heap[smallest]);
		index = smallest;
	}
}
