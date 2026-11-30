/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   time.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/02 17:19:38 by lde-frei          #+#    #+#             */
/*   Updated: 2026/11/28 15:25:33 by lde-frei         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

// Time management functions.

/**
 * @brief Returns the time in ms.
 */
long	get_time(void)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return (tv.tv_sec * 1000 + tv.tv_usec / 1000);
}

/**
 * 	@brief Returns the elapsed time since the beginning
 *		   of the program.
 *	@param manager struct who has the starting time.
 */
long	elapsed_time(t_manager *manager)
{
	return (get_time() - manager->start_time);
}

/**
 * @brief Check if a coder burns out.
 * @param coder The coder.
 * @return It returns (1) if burned, (0) otherwise.
 */
int	has_burned(t_coder *coder)
{
	long	current_time;

	current_time = get_time();
	if (current_time - coder->last_compile >= coder->manager->time_to_burnout)
		return (1);
	return (0);
}

int	verify_data(t_data data)
{
	if (data.number_of_coders == 0)
	{
		printf("At least one coder is required\n");
		return (1);
	}
	return (0);
}

void	wait_time(t_manager *manager, int time)
{
	long	start;

	start = get_time();
	while (!is_stopped(manager) && get_time() - start < time)
		usleep(500);
}
