/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   parser.c                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rmouren <renaud.mouren@learner.42.tech>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/06/07 17:58:00 by rmouren           #+#    #+#             */
/*   Updated: 2026/06/20 18:54:17 by rmouren          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * Parses a string as an integer and validates it.
 * @param str The string to parse.
 * @param value Pointer to store the parsed integer.
 * @return 0 on success, -1 on failure (invalid integer).
 */
static int	parse_int(const char *str, int *value)
{
	int	i;

	i = 0;
	if (!str || !str[i])
		return (-1);
	while (str[i] >= '0' && str[i] <= '9')
		i++;
	if (str[i] != '\0')
		return (-1);
	*value = atoi(str);
	return (0);
}

/**
 * Parses a string as a scheduler name and validates it.
 * @param str The string to parse.
 * @param sched Pointer to store the parsed scheduler name.
 * @return 0 on success, -1 on failure (invalid scheduler).
 */
static int	parse_scheduler(const char *str, char **sched)
{
	if (strcmp(str, "fifo") == 0)
		*sched = "fifo";
	else if (strcmp(str, "edf") == 0)
		*sched = "edf";
	else
		return (-1);
	return (0);
}

/**
 * Validates the 8 arguments and fills t_config.
 * @param argc The argument count.
 * @param argv The arguments array.
 * @param hub The hub structure to fill.
 * @return 0 on success, -1 on any validation error.
 */
int	parse_config(int argc, char **argv, t_hub *hub)
{
	int	err;

	if (argc != 9)
		return (-1);
	err = 0;
	err += parse_int(argv[1], &hub->config.num_coders);
	err += parse_int(argv[2], &hub->config.time_to_burnout);
	err += parse_int(argv[3], &hub->config.time_to_compile);
	err += parse_int(argv[4], &hub->config.time_to_debug);
	err += parse_int(argv[5], &hub->config.time_to_refactor);
	err += parse_int(argv[6], &hub->config.num_compiles_required);
	err += parse_int(argv[7], &hub->config.dongle_cooldown);
	err += parse_scheduler(argv[8], &hub->config.scheduler);
	if (err < 0 || hub->config.num_coders < 1
		|| hub->config.num_compiles_required < 1)
		return (-1);
	return (0);
}
