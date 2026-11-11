/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42lisboa.com    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/02 17:19:13 by lde-frei          #+#    #+#             */
/*   Updated: 2026/11/09 13:29:42 by lde-frei         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * @brief Initializes the simulation data by reading the command-line
 * arguments and assigning their values to the corresponding fields
 * of the t_data structure.
 * @param argv Array containing the command-line arguments.
 * @returns A fully initialized t_data structure.
 */
t_data	init_data(char **argv)
{
	t_data	data;

	data.number_of_coders = atoi(argv[1]);
	data.time_to_burnout = atoi(argv[2]);
	data.time_to_compile = atoi(argv[3]);
	data.time_to_debug = atoi(argv[4]);
	data.time_to_refactor = atoi(argv[5]);
	data.number_of_compiles_required = atoi(argv[6]);
	data.dongle_cooldown = atoi(argv[7]);
	data.scheduler = argv[8];
	return (data);
}

/**
 * @brief Initializes all dongles by assigning their IDs, cooldown periods
 * and initial availability times. Also initializes the mutex associated
 * with each dongle to ensure thread-safe access.
 * @param dongles Array of dongles to be initialized.
 * @param n_coders Number of coders, which also determines the number of dongles.
 * @param cooldown Cooldown period assigned to each dongle, in milliseconds.
 * @returns None.
 */
void	init_dongles(t_dongle *dongles, int n_coders, int cooldown)
{
	int	i;

	i = 0;
	while (i < n_coders)
	{
		dongles[i].dongle_id = i + 1;
		dongles[i].dongle_cooldown = cooldown;
		dongles[i].avaliable_at = 0;
		pthread_mutex_init(&dongles[i].mutex, NULL);
		i++;
	}
}

/* Returns the color for the coder */
static char	*colors(int index)
{
	if (index == 0)
		return ("\033[31m");
	if (index == 1)
		return ("\033[32m");
	if (index == 2)
		return ("\033[33m");
	if (index == 3)
		return ("\033[34m");
	if (index == 4)
		return ("\033[35m");
	if (index == 5)
		return ("\033[36m");
	if (index == 6)
		return ("\033[91m");
	if (index == 7)
		return ("\033[92m");
	if (index == 8)
		return ("\033[93m");
	return ("\033[94m");
}

/**
 * @brief Initializes each coder with its ID, compilation counters,
 * completion and burnout status, required compilations, assigned color
 * and a reference to the manager. Also assigns the left and right
 * dongles to each coder, ensuring that every coder shares the correct
 * pair of adjacent dongles with their neighbors.
 * @param n_coders Total number of coders to initialize.
 * @param dongles Array of initialized dongles assigned to the coders.
 * @param compiles_required Number of compilations each coder must complete.
 * @param manager Pointer to the manager containing the coders and
 * simulation data.
 * @returns None.
 */
void	init_coders(int n_coders, t_dongle *dongles,
					int compiles_required, t_manager *manager)
{
	int	i;

	i = 0;
	while (i < n_coders)
	{
		if (i == 0)
			manager->coders[i].left_dongle = &dongles[n_coders - 1];
		else
			manager->coders[i].left_dongle = &dongles[i - 1];
		manager->coders[i].finished = 0;
		manager->coders[i].id = i + 1;
		manager->coders[i].compile_count = 0;
		manager->coders[i].right_dongle = &dongles[i];
		manager->coders[i].compiles_required = compiles_required;
		manager->coders[i].manager = manager;
		manager->coders[i].last_compile = manager->start_time;
		manager->coders[i].color = colors(i % n_coders);
		manager->coders[i].burned = 0;
		i++;
	}
}

int	init_manager(t_manager *manager, t_data data,
	t_coder *coders, t_dongle *dongles)
{
	manager->stop = 0;
	manager->data = data;
	manager->n_compiles = 0;
	manager->coders = coders;
	manager->dongles = dongles;
	manager->start_time = get_time();
	pthread_mutex_init(&manager->mutex, NULL);
	pthread_mutex_init(&manager->log_mutex, NULL);
	manager->time_to_burnout = data.time_to_burnout;
	if (!init_priority_queue(&manager->priority_queue,
			data.number_of_coders, data.scheduler))
	{
		pthread_mutex_destroy(&manager->mutex);
		pthread_mutex_destroy(&manager->log_mutex);
		free(coders);
		free(dongles);
		return (0);
	}
	return (1);
}
