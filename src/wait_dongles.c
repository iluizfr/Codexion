/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   wait_dongles.c                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42lisboa.com    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/03 14:33:49 by lde-frei          #+#    #+#             */
/*   Updated: 2026/11/30 13:22:04 by lde-frei         ###   ########.fr       */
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
 * First requests are already inserted by initial_queue.
 * @param coder Pointer to the coder being added to the queue.
 * @param queue Pointer to the priority queue where the coder will be inserted.
 * @returns (1) if the coder is successfully added to the queue (0) if
 * the insertion fails.
 */
static int	queue_coder(t_coder *coder, t_priority_queue *queue)
{
	long	deadline;

	if (coder->compile_count == 0)
		return (1);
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

static long	initial_step(t_data data)
{
	long	gap;
	long	half;
	long	step;
	long	period;
	long	cycle;

	gap = (long)data.time_to_compile + data.dongle_cooldown;
	half = data.number_of_coders / 2;
	step = (gap + half - 1) / half;
	period = step * data.number_of_coders;
	cycle = (long)data.time_to_compile + data.time_to_debug
		+ data.time_to_refactor;
	if (period >= data.time_to_burnout || period <= cycle)
		return (0);
	return (step);
}

/* Spread first compiles in odd circles if the timings allow it. */
static void	initial_wait(t_coder *coder)
{
	t_data	data;
	long	step;
	long	delay;
	int		rank;

	data = coder->manager->data;
	if (coder->compile_count || data.number_of_coders % 2 == 0
		|| data.number_of_coders == 1)
		return ;
	step = initial_step(data);
	if (step == 0)
		return ;
	rank = (coder->id - 1) / 2;
	if (coder->id % 2 == 0)
		rank = data.number_of_coders / 2 + coder->id / 2;
	delay = rank * step - elapsed_time(coder->manager);
	if (delay > 0)
		wait_time(coder->manager, (int)delay);
}

int	wait_dongles(t_coder *coder, t_dongle **first, t_dongle **second)
{
	t_priority_queue	*queue;
	int					flag;

	queue = &coder->manager->priority_queue;
	initial_wait(coder);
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

int	start_compile(t_coder *coder, t_manager *manager)
{
	pthread_mutex_lock(&manager->mutex);
	if (manager->stop || has_burned(coder))
	{
		pthread_mutex_unlock(&manager->mutex);
		while (!is_stopped(manager))
			usleep(1000);
		return (0);
	}
	pthread_mutex_lock(&manager->log_mutex);
	coder->last_compile = get_time();
	printf("%ld %d has taken a dongle\n", elapsed_time(manager), coder->id);
	printf("%ld %d has taken a dongle\n", elapsed_time(manager), coder->id);
	printf("%ld %d is compiling\n", elapsed_time(manager), coder->id);
	pthread_mutex_unlock(&manager->log_mutex);
	pthread_mutex_unlock(&manager->mutex);
	return (1);
}
