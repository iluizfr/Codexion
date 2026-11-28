/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: lde-frei <lde-frei@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/02 17:19:47 by lde-frei          #+#    #+#             */
/*   Updated: 2026/11/28 15:28:42 by lde-frei         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	main(int argc, char **argv)
{
	t_data	data;

	printf("========== CODEXION ==========\n");
	if (!parser(argc, argv))
		return (1);
	data = init_data(argv);
    if (verify_data(data) != 0)
    {
        return (2);
    }
	run(data);
	return (0);
}
