/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   queue.c                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rmouren <renaud.mouren@learner.42.tech>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/06/17 20:30:30 by rmouren           #+#    #+#             */
/*   Updated: 2026/06/23 16:47:45 by rmouren          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/**
 * Moves the element at index i up until min-heap order is restored.
 * @param heap: The heap array.
 * @param i: The index to sift up.
 */
static void	sift_up(t_request *heap, int i)
{
	int			parent;
	t_request	tmp;

	while (i > 0)
	{
		parent = (i - 1) / 2;
		if (heap[parent].priority <= heap[i].priority)
			break ;
		tmp = heap[parent];
		heap[parent] = heap[i];
		heap[i] = tmp;
		i = parent;
	}
}

/**
 * Moves the element at index i down until min-heap order is restored.
 * @param heap: The heap array.
 * @param size: The current number of elements in the heap.
 * @param i: The index to sift down.
 */
static void	sift_down(t_request *heap, int size, int i)
{
	int			child;
	t_request	tmp;

	child = 2 * i + 1;
	while (child < size)
	{
		if (child + 1 < size)
		{
			if (heap[child + 1].priority <= heap[child].priority)
				child++;
		}
		if (heap[i].priority <= heap[child].priority)
			break ;
		tmp = heap[i];
		heap[i] = heap[child];
		heap[child] = tmp;
		i = child;
		child = 2 * i + 1;
	}
}

/**
 * Pushes a request into the min-heap and restores order.
 * @param d: The dongle with the heap.
 * @param req: The request to push.
 */
void	heap_push(t_dongle *d, t_request req)
{
	d->heap[d->heap_size] = req;
	sift_up(d->heap, d->heap_size);
	d->heap_size++;
}

/**
 * Pops the root (highest priority) from the min-heap and restores order.
 * @param d: The dongle with the heap.
 * @return The request with the smallest priority value.
 */
t_request	heap_pop(t_dongle *d)
{
	t_request	root;

	root = d->heap[0];
	d->heap_size--;
	d->heap[0] = d->heap[d->heap_size];
	sift_down(d->heap, d->heap_size, 0);
	return (root);
}

/**
 * Checks if the heap is empty.
 * @param d: The dongle with the heap.
 * @return 1 if empty, 0 otherwise.
 */
int	heap_is_empty(t_dongle *d)
{
	return (d->heap_size == 0);
}
