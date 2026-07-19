/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: rmouren <renaud.mouren@learner.42.tech>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/06/06 18:04:42 by rmouren           #+#    #+#             */
/*   Updated: 2026/06/20 18:44:27 by rmouren          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H

# include <pthread.h>
# include <stdio.h>
# include <stdlib.h>
# include <string.h>
# include <sys/time.h>
# include <unistd.h>

# define COMPILING_MSG "is compiling"
# define DEBUGGING_MSG "is debugging"
# define REFACTORING_MSG "is refactoring"
# define TAKEN_DONGLE_MSG "has taken a dongle"
# define BURNED_OUT_MSG "burned out"

# define HEAP_CAPACITY 2

/**
 * Simulation configuration, parsed from command-line arguments.
 *
 * @param num_coders Number of coders and dongles.
 * @param time_to_burnout Max delay (ms) without starting a compile.
 * @param time_to_compile Time (ms) a coder spends compiling.
 * @param time_to_debug Time (ms) a coder spends debugging.
 * @param time_to_refactor Time (ms) a coder spends refactoring.
 * @param num_compiles_required Compiles each coder must complete.
 * @param dongle_cooldown Cooldown (ms) before a dongle can be retaken.
 * @param scheduler Policy: "fifo" or "edf".
 */
typedef struct s_config
{
	int					num_coders;
	int					time_to_burnout;
	int					time_to_compile;
	int					time_to_debug;
	int					time_to_refactor;
	int					num_compiles_required;
	int					dongle_cooldown;
	char				*scheduler;
}						t_config;

typedef enum e_coder_state
{
	COMPILING,
	DEBUGGING,
	REFACTORING,
	BURNED_OUT
}						t_coder_state;

/**
 * A scheduling request queued in a dongle's priority heap.
 *
 * @param coder_id ID of the requesting coder.
 * @param priority Priority value (lower = higher priority).
 */
typedef struct s_request
{
	int					coder_id;
	long				priority;
}						t_request;

/**
 * A USB dongle with its state, synchronization primitives, and priority queue.
 *
 * @param id Dongle index (0 to N-1).
 * @param mutex Protects dongle state, cooldown, and heap.
 * @param cond Signaled on release to wake waiters.
 * @param is_taken 1 if currently held by a coder.
 * @param last_release_time Timestamp (ms) of last release, used for cooldown.
 * @param heap Binary min-heap of requests (capacity HEAP_CAPACITY).
 * @param heap_size Current number of entries in the heap.
 */
typedef struct s_dongle
{
	int					id;
	pthread_mutex_t		mutex;
	pthread_cond_t		cond;
	int					is_taken;
	long				last_release_time;
	t_request			heap[HEAP_CAPACITY];
	int					heap_size;
}						t_dongle;

typedef struct s_coder	t_coder;

/**
 * Central hub managing coders, dongles, threads, and synchronization.
 *
 * @param config Parsed simulation parameters.
 * @param coders Array of coders.
 * @param dongles Array of dongles.
 * @param threads Array of coder thread handles.
 * @param monitor_thread Monitor thread handle.
 * @param log_mutex Serializes log output.
 * @param hub_mutex Protects shared state (states, hub_finished, counts).
 * @param start_time Simulation start timestamp (ms) for relative time.
 * @param hub_finished 1 when simulation must stop.
 */
typedef struct s_hub
{
	t_config			config;
	t_coder				*coders;
	t_dongle			*dongles;
	pthread_t			*threads;
	pthread_t			monitor_thread;
	pthread_mutex_t		log_mutex;
	pthread_mutex_t		hub_mutex;
	long				start_time;
	int					hub_finished;
}						t_hub;

/**
 * A coder thread with its state, configuration, and compile tracking.
 *
 * @param id Coder number (1 to num_coders).
 * @param state Current state (COMPILING, DEBUGGING, etc.).
 * @param config Pointer to the shared simulation config.
 * @param compile_done Number of compiles completed.
 * @param last_compile_start Timestamp (ms) of last compile start, for burnout.
 * @param thread Thread handle for this coder.
 * @param hub Pointer to the hub (shared context).
 */
typedef struct s_coder
{
	int					id;
	t_coder_state		state;
	t_config			*config;
	int					compile_done;
	long				last_compile_start;
	pthread_t			thread;
	t_hub				*hub;
}						t_coder;

void					logs(t_hub *hub, long time, int id, const char *action);
long					get_time_ms(long start_time);
void					smart_sleep(t_hub *hub, int ms);
long					compute_priority(t_coder *c, long deadline);
int						heap_is_empty(t_dongle *d);
void					heap_push(t_dongle *d, t_request req);
t_request				heap_pop(t_dongle *d);
int						parse_config(int argc, char **argv, t_hub *hub);
void					*monitor_routine(void *arg);
void					*coder_routine(void *arg);
int						take_dongle(t_coder *c, int dongle_id);
void					release_dongle(t_coder *c, int dongle_id);
int						take_both_dongles(t_coder *c, int left, int right);
void					release_both_dongles(t_coder *c, int left, int right);

#endif
