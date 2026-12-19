/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   structs.h                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/19 09:51:31 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/19 09:51:39 by fadarwis         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef STRUCTS_H
# define STRUCTS_H
# include <pthread.h>

typedef struct s_coder			t_coder;
typedef struct s_dongle			t_dongle;
typedef struct s_simulation		t_simulation;
typedef struct s_scheduler		t_scheduler;
typedef struct s_request		t_request;
typedef struct s_monitor_data	t_monitor_data;
typedef struct s_runtime		t_runtime;

typedef enum e_scheduling_policy
{
	FIFO,
	EDF
}								t_scheduling_policy;

typedef enum e_coder_state
{
	COMPILING,
	DEBUGGING,
	REFACTORING
}								t_coder_state;

typedef struct s_request
{
	t_coder						*coder;
	long long					arrival_time;
	long long					deadline;
}								t_request;

struct							s_coder
{
	int							id;
	int							granted;
	int							dongles_held;
	t_coder_state				state;
	t_dongle					*left_dongle;
	t_dongle					*right_dongle;
	t_simulation				*simulation;
	int							compile_count;
	long long					last_compile_start;
	long long					last_debug_start;
	long long					last_refactor_start;
	pthread_mutex_t				state_mutex;
};

struct							s_dongle
{
	int							is_taken;
	pthread_mutex_t				mutex;
	long long					last_release_time;
};

struct							s_scheduler
{
	t_scheduling_policy			policy;
	t_request					*requests;
	int							size;
	int							capacity;
	pthread_mutex_t				mutex;
	pthread_cond_t				request_cond;
	pthread_cond_t				grant_cond;
	t_simulation				*simulation;
};

struct							s_simulation
{
	int							total_coders;
	long long					start_time;
	int							is_running;
	long long					time_to_burnout;
	long long					time_to_compile;
	long long					time_to_debug;
	long long					time_to_refactor;
	int							number_of_compiles_required;
	long long					dongle_cooldown;
	t_scheduler					*scheduler;
	t_dongle					*dongles;
	pthread_mutex_t				log_mutex;
	int							is_log_mutex_initialized;
};

struct							s_monitor_data
{
	t_coder						**coders;
	t_simulation				*simulation;
};

typedef struct s_runtime
{
	pthread_t					scheduler_thread;
	pthread_t					*threads;
	t_coder						**coders;
	int							created_threads;
	int							initialized_coders;
	int							scheduler_created;
	pthread_t					monitor_thread;
	t_monitor_data				monitor_data;
}								t_runtime;

#endif
