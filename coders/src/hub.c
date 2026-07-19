/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   hub.c                                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rmouren <renaud.mouren@learner.42.tech>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/06/18 12:00:00 by rmouren           #+#    #+#             */
/*   Updated: 2026/06/23 16:47:45 by rmouren          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * Waits until the coder is at the top of the dongle queue
 * and the dongle is free and its cooldown has passed.
 * Uses pthread_cond_timedwait with a 1ms timeout.
 * @param d The dongle to wait for.
 * @param c The coder waiting.
 */
static void	wait_for_dongle(t_dongle *d, t_coder *c)
{
	struct timeval	tv;
	struct timespec	ts;

	while (!c->hub->hub_finished && (heap_is_empty(d)
			|| d->heap[0].coder_id != c->id || d->is_taken
			|| get_time_ms(c->hub->start_time) < d->last_release_time
			+ c->config->dongle_cooldown))
	{
		gettimeofday(&tv, NULL);
		ts.tv_sec = tv.tv_sec + (tv.tv_usec + 1000) / 1000000;
		ts.tv_nsec = ((tv.tv_usec + 1000) % 1000000) * 1000;
		pthread_cond_timedwait(&d->cond, &d->mutex, &ts);
	}
}

/**
 * Takes a dongle using scheduler queue (heap).
 * @param c The coder instance.
 * @param dongle_id The ID of the dongle to take.
 * @return 1 on success, 0 if hub_finished.
 */
int	take_dongle(t_coder *c, int dongle_id)
{
	t_dongle	*d;
	t_request	req;

	d = &c->hub->dongles[dongle_id];
	req.coder_id = c->id;
	req.priority = compute_priority(c, c->last_compile_start
			+ c->config->time_to_burnout);
	pthread_mutex_lock(&d->mutex);
	heap_push(d, req);
	wait_for_dongle(d, c);
	if (c->hub->hub_finished)
		return (pthread_mutex_unlock(&d->mutex), 0);
	heap_pop(d);
	d->is_taken = 1;
	logs(c->hub, get_time_ms(c->hub->start_time), c->id, TAKEN_DONGLE_MSG);
	pthread_mutex_unlock(&d->mutex);
	return (1);
}

/**
 * Releases a dongle with cooldown timestamp and
 * broadcasts the condition variable to wake waiters.
 * @param c The coder instance.
 * @param dongle_id The ID of the dongle to release.
 */
void	release_dongle(t_coder *c, int dongle_id)
{
	t_dongle	*d;

	d = &c->hub->dongles[dongle_id];
	pthread_mutex_lock(&d->mutex);
	d->last_release_time = get_time_ms(c->hub->start_time);
	d->is_taken = 0;
	pthread_cond_broadcast(&d->cond);
	pthread_mutex_unlock(&d->mutex);
}

/**
 * Takes two dongles in order of their index to avoid deadlock.
 * @param c The coder instance.
 * @param left Left dongle index.
 * @param right Right dongle index.
 * @return 1 on success, 0 if hub_finished.
 */
int	take_both_dongles(t_coder *c, int left, int right)
{
	int	tmp;

	if (left > right)
	{
		tmp = left;
		left = right;
		right = tmp;
	}
	if (!take_dongle(c, left))
		return (0);
	if (!take_dongle(c, right))
	{
		release_dongle(c, left);
		return (0);
	}
	return (1);
}

/**
 * Releases two dongles.
 * @param c The coder instance.
 * @param left Left dongle index.
 * @param right Right dongle index.
 */
void	release_both_dongles(t_coder *c, int left, int right)
{
	release_dongle(c, left);
	if (left != right)
		release_dongle(c, right);
}
