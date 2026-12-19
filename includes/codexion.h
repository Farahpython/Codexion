/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   codexion.h                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: fadarwis <fadarwis@learner.42.tech>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/19 09:50:26 by fadarwis          #+#    #+#             */
/*   Updated: 2026/12/19 09:50:46 by fadarwis         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CODEXION_H
# define CODEXION_H
# include "structs.h"
# include <limits.h>
# include <string.h>

int			allocate_init_create_assign(t_simulation *simulation,
				t_runtime *runtime);

int			run_simulation(t_simulation *simulation, t_runtime *runtime,
				t_scheduler *scheduler);

void		shutdown_simulation(t_simulation *simulation,
				t_scheduler *scheduler, t_runtime *runtime);

int			init_scheduler(t_scheduler *scheduler, int total_coders);
int			init_dongles(t_dongle **dongles, int total_coders,
				long long dongle_cooldown);
void		init_request(t_request *request, t_coder *coder);
int			init_and_allocate_coder(t_coder **coder, int id,
				t_simulation *simulation);
int			init_runtime(t_runtime *runtime, int total_coders);
void		free_all(t_coder **coders, t_simulation *simulation,
				t_scheduler *scheduler, int total_coders);
void		*take_dongle(void *arg);
int			submit_request(t_scheduler *scheduler, t_request *request);
int			select_request(t_scheduler *scheduler, t_request *request);
void		perform_activity(t_coder *coder, t_coder_state state);
void		unlock_dongles(t_coder *coder);
void		lock_dongles(t_coder *coder);
void		release_dongles(t_coder *coder);
long long	calculate_dongle_cooldown(t_coder *coder);

// Central controller
void		*start_scheduler(void *arg);
void		stop_scheduler(t_scheduler *scheduler);
void		wait_for_request(t_scheduler *scheduler);
int			create_scheduler_thread(t_scheduler *scheduler,
				pthread_t *scheduler_thread);

int			insert_request(t_scheduler *scheduler, t_request *request);
void		free_scheduler(t_scheduler *scheduler);
long long	time_in_milliseconds(void);
int			has_higher_priority(t_request *request1, t_request *request2,
				t_scheduling_policy policy);
void		swap(t_request *a, t_request *b);
t_request	extract_min_request(t_scheduler *scheduler);
void		heapify_down(t_scheduler *scheduler);
void		start_compiling(t_coder *coder);
void		start_debugging(t_coder *coder);
void		start_refactoring(t_coder *coder);
// Simulation start
int			start_simulation(t_simulation *simulation, t_scheduler *scheduler,
				t_scheduling_policy policy);
int			setup_dongles(t_simulation *simulation, t_scheduler *scheduler);
int			setup_scheduler(t_simulation *simulation, t_scheduler *scheduler,
				t_scheduling_policy policy);
int			init_log_mutex(t_simulation *simulation);

int			reserve_dongles(t_coder *coder);
int			get_timeout(struct timespec *timeout, long long cooldown);
long long	get_min_cooldown(t_scheduler *scheduler);
void		wait_until(long long deadline);

// // Performance cycle
void		log_action(t_simulation *simulation, int coder_id,
				const char *message);
int			perform_coder_cycle(t_coder *coder);
// Simulation monitoring
int			is_simulation_running(t_simulation *simulation);
int			check_coder_status(t_coder *coder, t_simulation *simulation);
void		stop_simulation(t_simulation *simulation, int coder_id,
				int burned_out);
void		*monitor_simulation(void *arg);
int			check_all_coders(t_coder **coders, t_simulation *simulation);

// Argument Handling (validation and parsing)
void		parse_arguments(t_simulation *simulation, char **argv);
int			is_within_range(char *str, long long max);
int			int_validation(char **argv);
int			validate_arguments(int argc, char **argv,
				t_scheduling_policy *policy);
int			validate_times(char **argv);
int			is_valid_number(char *str);
#endif
