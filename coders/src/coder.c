/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   coder.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rmouren <renaud.mouren@learner.42.tech>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/06/08 16:36:33 by rmouren           #+#    #+#             */
/*   Updated: 2026/06/20 18:12:28 by rmouren          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * Performs the compilation task for a coder.
 * @param coder The coder instance.
 */
static void	do_compile(t_coder *coder)
{
	long	now;
	int		left_dongle;
	int		right_dongle;

	left_dongle = coder->id - 1;
	right_dongle = coder->id % coder->hub->config.num_coders;
	if (!take_both_dongles(coder, left_dongle, right_dongle))
		return ;
	now = get_time_ms(coder->hub->start_time);
	pthread_mutex_lock(&coder->hub->hub_mutex);
	coder->last_compile_start = now;
	pthread_mutex_unlock(&coder->hub->hub_mutex);
	logs(coder->hub, now, coder->id, COMPILING_MSG);
	smart_sleep(coder->hub, coder->config->time_to_compile);
	pthread_mutex_lock(&coder->hub->hub_mutex);
	coder->compile_done++;
	pthread_mutex_unlock(&coder->hub->hub_mutex);
	release_both_dongles(coder, left_dongle, right_dongle);
}

/**
 * Performs a generic phase (debug or refactor) for a coder.
 * @param coder The coder instance.
 * @param state The state to set (DEBUGGING or REFACTORING).
 * @param duration The duration in ms to spend in this phase.
 */
static void	do_phase(t_coder *coder, t_coder_state state, int duration)
{
	long		now;
	const char	*msg;

	pthread_mutex_lock(&coder->hub->hub_mutex);
	if (coder->hub->hub_finished)
	{
		pthread_mutex_unlock(&coder->hub->hub_mutex);
		return ;
	}
	coder->state = state;
	pthread_mutex_unlock(&coder->hub->hub_mutex);
	now = get_time_ms(coder->hub->start_time);
	if (state == DEBUGGING)
		msg = DEBUGGING_MSG;
	else
		msg = REFACTORING_MSG;
	logs(coder->hub, now, coder->id, msg);
	smart_sleep(coder->hub, duration);
}

/**
 * Handles the single-coder case (needs 2 dongles but only 1 exists).
 * @param coder The coder instance.
 * @return NULL (always).
 */
static void	*handle_single_coder(t_coder *coder)
{
	pthread_mutex_lock(&coder->hub->hub_mutex);
	coder->hub->hub_finished = 1;
	pthread_mutex_unlock(&coder->hub->hub_mutex);
	logs(coder->hub, get_time_ms(coder->hub->start_time), coder->id,
		BURNED_OUT_MSG);
	return (NULL);
}

/**
 * The main routine for a coder thread.
 * @param arg The argument passed to the thread.
 * @return NULL.
 */
void	*coder_routine(void *arg)
{
	t_coder	*coder;
	int		i;

	coder = (t_coder *)arg;
	if (coder->config->num_coders == 1)
		return (handle_single_coder(coder));
	i = 0;
	while (i < coder->config->num_compiles_required)
	{
		pthread_mutex_lock(&coder->hub->hub_mutex);
		if (coder->hub->hub_finished)
		{
			pthread_mutex_unlock(&coder->hub->hub_mutex);
			break ;
		}
		coder->state = COMPILING;
		pthread_mutex_unlock(&coder->hub->hub_mutex);
		do_compile(coder);
		do_phase(coder, DEBUGGING, coder->config->time_to_debug);
		do_phase(coder, REFACTORING, coder->config->time_to_refactor);
		i++;
	}
	return (NULL);
}
