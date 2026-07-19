/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rmouren <renaud.mouren@learner.42.tech>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/06/07 13:26:14 by rmouren           #+#    #+#             */
/*   Updated: 2026/06/20 18:03:38 by rmouren          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * Prints usage information to stderr.
 * @param name The name of the executable.
 */
static void	print_usage(char *name)
{
	fprintf(stderr, "Error: invalid arguments\n");
	fprintf(stderr,
		"Usage: %s num_coders time_to_burnout"
		" time_to_compile time_to_debug time_to_refactor"
		" num_compiles_required dongle_cooldown scheduler\n",
		name);
}

/**
 * Initializes all components.
 * @param hub Hub structure.
 * @param argc Argument count.
 * @param argv Argument values.
 * @return 0 on success, -1 on failure.
 */
static int	init_all(t_hub *hub)
{
	hub->start_time = get_time_ms(0);
	hub->hub_finished = 0;
	pthread_mutex_init(&hub->log_mutex, NULL);
	pthread_mutex_init(&hub->hub_mutex, NULL);
	hub->coders = malloc(sizeof(t_coder) * hub->config.num_coders);
	if (!hub->coders)
		return (-1);
	hub->threads = malloc(sizeof(pthread_t) * hub->config.num_coders);
	if (!hub->threads)
	{
		free(hub->coders);
		return (-1);
	}
	hub->dongles = malloc(sizeof(t_dongle) * hub->config.num_coders);
	if (!hub->dongles)
	{
		free(hub->coders);
		free(hub->threads);
		return (-1);
	}
	memset(hub->dongles, 0, sizeof(t_dongle) * hub->config.num_coders);
	return (0);
}

/**
 * Cleans up the coder threads and mutexes.
 * @param hub Hub structure.
 */
static void	cleanup(t_hub *hub)
{
	int	i;

	pthread_join(hub->monitor_thread, NULL);
	i = 0;
	while (i < hub->config.num_coders)
	{
		pthread_join(hub->threads[i], NULL);
		i++;
	}
	i = 0;
	while (i < hub->config.num_coders)
	{
		pthread_cond_destroy(&hub->dongles[i].cond);
		pthread_mutex_destroy(&hub->dongles[i].mutex);
		i++;
	}
	pthread_mutex_destroy(&hub->log_mutex);
	pthread_mutex_destroy(&hub->hub_mutex);
	free(hub->dongles);
	free(hub->coders);
	free(hub->threads);
}

/**
 * Runs the coders in separate threads.
 * @param hub Hub structure.
 */
static void	run_hub(t_hub *hub)
{
	int	i;

	i = 0;
	while (i < hub->config.num_coders)
	{
		hub->dongles[i].id = i;
		hub->dongles[i].last_release_time = -hub->config.dongle_cooldown;
		pthread_mutex_init(&hub->dongles[i].mutex, NULL);
		pthread_cond_init(&hub->dongles[i].cond, NULL);
		i++;
	}
	i = 0;
	while (i < hub->config.num_coders)
	{
		hub->coders[i].id = i + 1;
		hub->coders[i].state = REFACTORING;
		hub->coders[i].config = &hub->config;
		hub->coders[i].hub = hub;
		hub->coders[i].compile_done = 0;
		hub->coders[i].last_compile_start = get_time_ms(hub->start_time);
		pthread_create(&hub->threads[i], NULL, coder_routine, &hub->coders[i]);
		i++;
	}
	pthread_create(&hub->monitor_thread, NULL, monitor_routine, hub);
}

/**
 * Main function.
 * @param argc Argument count.
 * @param argv Argument values.
 * @return 0 on success, -1 on failure.
 */
int	main(int argc, char **argv)
{
	t_hub	hub;

	if (parse_config(argc, argv, &hub) < 0)
	{
		print_usage(argv[0]);
		return (1);
	}
	if (init_all(&hub) < 0)
		return (1);
	run_hub(&hub);
	cleanup(&hub);
	return (0);
}
