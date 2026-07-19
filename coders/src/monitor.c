/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rmouren <renaud.mouren@learner.42.tech>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/06/17 11:47:04 by rmouren           #+#    #+#             */
/*   Updated: 2026/06/24 13:28:08 by rmouren          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * Checks if all coders have completed their required compilations.
 * @param hub The hub instance.
 * @return 1 if all coders have completed their compilations, 0 otherwise.
 * @note Caller must hold hub_mutex.
 */
static int	check_all_compiled(t_hub *hub)
{
	int	i;

	i = 0;
	while (i < hub->config.num_coders)
	{
		if (hub->coders[i].compile_done < hub->config.num_compiles_required)
			return (0);
		i++;
	}
	hub->hub_finished = 1;
	return (1);
}

/**
 * Checks if any coder has burned out.
 * @param hub The hub instance.
 * @param current_time The current time in milliseconds.
 * @return 1 if a coder has burned out, 0 otherwise.
 * @note Caller must hold hub_mutex.
 */
static int	check_burnout(t_hub *hub, long current_time)
{
	int		i;
	long	deadline;

	i = 0;
	while (i < hub->config.num_coders)
	{
		if (hub->coders[i].state != COMPILING)
		{
			deadline = hub->coders[i].last_compile_start
				+ hub->config.time_to_burnout;
			if (current_time > deadline
				&& hub->coders[i].state != BURNED_OUT
				&& hub->coders[i].compile_done
				< hub->config.num_compiles_required)
			{
				hub->coders[i].state = BURNED_OUT;
				hub->hub_finished = 1;
				logs(hub, current_time, hub->coders[i].id, BURNED_OUT_MSG);
				return (1);
			}
		}
		i++;
	}
	return (0);
}

/**
 * Checks hub state: checks finished, burnout, or all compiled.
 * @param hub The hub instance.
 * @param current_time The current time in milliseconds.
 * @return 1 if simulation should stop, 0 otherwise.
 */
static int	check_hub(t_hub *hub, long current_time)
{
	pthread_mutex_lock(&hub->hub_mutex);
	if (!hub->hub_finished)
	{
		check_burnout(hub, current_time);
		check_all_compiled(hub);
	}
	if (hub->hub_finished)
	{
		pthread_mutex_unlock(&hub->hub_mutex);
		return (1);
	}
	pthread_mutex_unlock(&hub->hub_mutex);
	return (0);
}

/**
 * The main routine for the monitor thread.
 * @param arg The argument passed to the thread.
 * @return NULL.
 */
void	*monitor_routine(void *arg)
{
	long	current_time;
	t_hub	*hub;

	hub = (t_hub *)arg;
	while (1)
	{
		current_time = get_time_ms(hub->start_time);
		if (check_hub(hub, current_time))
			break ;
		usleep(10);
	}
	return (NULL);
}
