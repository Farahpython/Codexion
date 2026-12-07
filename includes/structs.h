#ifndef STRUCTS_H
# define STRUCTS_H
# include <pthread.h>

typedef enum e_scheduling_policy
{
    FIFO,
    EDF
}   t_scheduling_policy;

typedef struct s_scheduler
{
    t_scheduling_policy policy;
    t_request *requests;
    int size;
    int capacity;
}   t_scheduler;

typedef enum e_coder_state
{
    COMPILING,
    DEBUGGING,
    REFACTORING
} t_coder_state;

typedef struct s_request
{
    t_coder *coder;
    long long arrival_time;
    long long deadline;
}   t_request;

typedef struct s_coder
{
    int id;
    int dongles_held;
    t_coder_state state;
    t_dongle left_dongle;
    t_dongle right_dongle;
    t_simulation *simulation;
    int granted;
}   t_coder;

typedef struct s_dongle
{
    int is_taken;
    pthread_mutex_t mutex;
    long long last_release_time;
}   t_dongle;

typedef struct s_scheduler
{
    t_scheduling_policy policy;
    t_request *requests;
    int size;
    int capacity;
    pthread_mutex_t mutex;
    pthread_cond_t cond;
}   t_scheduler;

typedef struct s_simulation
{
    int total_coders;
    long long start_time;
    long long time_to_compile;
    long long time_to_debug;
    long long time_to_refactor;
}   t_simulation;

#endif
