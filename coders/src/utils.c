/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   utils.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rmouren <renaud.mouren@learner.42.tech>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/06/16 14:35:50 by rmouren           #+#    #+#             */
/*   Updated: 2026/06/23 21:59:36 by rmouren          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * Returns the current time in milliseconds since start_time.
 * @param start_time The reference start time in milliseconds.
 * @return Current time in milliseconds since start_time.
 */
long	get_time_ms(long start_time)
{
	struct timeval	tv;

	gettimeofday(&tv, NULL);
	return ((tv.tv_sec * 1000 + tv.tv_usec / 1000) - start_time);
}

/**
 * Sleeps for ms milliseconds, checking hub_finished every 1ms.
 * @param hub The hub instance.
 * @param ms The duration to sleep in milliseconds.
 */
void	smart_sleep(t_hub *hub, int ms)
{
	long	start;
	long	elapsed;

	start = get_time_ms(hub->start_time);
	while (1)
	{
		elapsed = get_time_ms(hub->start_time) - start;
		if (elapsed >= ms)
			break ;
		pthread_mutex_lock(&hub->hub_mutex);
		if (hub->hub_finished)
		{
			pthread_mutex_unlock(&hub->hub_mutex);
			return ;
		}
		pthread_mutex_unlock(&hub->hub_mutex);
		usleep(1000);
	}
}

/**
 * Logs an event with a timestamp.
 * @param hub The hub instance.
 * @param current_time The current time in milliseconds.
 * @param coder_id The ID of the coder.
 * @param event The event message to log.
 */
void	logs(t_hub *hub, long current_time, int coder_id, const char *event)
{
	pthread_mutex_lock(&hub->log_mutex);
	printf("%ld %d %s\n", current_time, coder_id, event);
	pthread_mutex_unlock(&hub->log_mutex);
}

/**
 * Computes the priority based on scheduler type.
 * @param c The coder instance (for scheduler config).
 * @param deadline The deadline for EDF (ignored for FIFO).
 * @return The priority value (lower = higher priority).
 */
long	compute_priority(t_coder *c, long deadline)
{
	if (strcmp(c->hub->config.scheduler, "fifo") == 0)
		return (get_time_ms(c->hub->start_time));
	return (deadline);
}
