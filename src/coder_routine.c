/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder_routine.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42lisboa.com    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/02 17:19:03 by lde-frei          #+#    #+#             */
/*   Updated: 2026/11/07 18:47:03 by lde-frei         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * @brief Handles the special case where a coder has only one dongle
 * available. Locks the dongle, logs the acquisition and waits until
 * the simulation stops before releasing it.
 * @param coder Pointer to the coder executing the special case.
 * @returns None.
 */
static void	especial_case(t_coder *coder)
{
	pthread_mutex_lock(&coder->left_dongle->mutex);
	log_message(coder->manager, coder->id, "has taken a dongle", coder->color);
	while (!is_stopped(coder->manager))
		usleep(1000);
	pthread_mutex_unlock(&coder->left_dongle->mutex);
}

/**
 * @brief Executes the main routine of a coder thread. If there is only
 * one coder, handles the special case where only one dongle is available.
 * Otherwise, repeatedly performs compilation, debugging and refactoring
 * actions until the required number of compilations is reached or the
 * simulation stops. Finally, updates the coder's finished status if all
 * required compilations have been completed without burning out.
 * @param arg Pointer to the coder structure passed to the thread.
 * @returns NULL when the coder routine finishes execution.
 */
void	*coder_routine(void *arg)
{
	t_coder		*coder;

	coder = (t_coder *)arg;
	if (coder->manager->data.number_of_coders == 1)
		especial_case(coder);
	else
	{
		while (need_to_compile(coder, coder->compiles_required)
			&& !is_stopped(coder->manager))
		{
			if (!compile(coder, coder->manager))
				break ;
			if (is_stopped(coder->manager))
				break ;
			debug(coder);
			if (is_stopped(coder->manager))
				break ;
			refactor(coder);
		}
	}
	pthread_mutex_lock(&coder->manager->mutex);
	if (!coder->burned && coder->compile_count == coder->compiles_required)
		coder->finished = 1;
	pthread_mutex_unlock(&coder->manager->mutex);
	return (NULL);
}
