#ifndef STRUCTS_H
# define STRUCTS_H
# include <pthread.h>

typedef enum e_coder_state
{
    COMPILING,
    DEBUGGING,
    REFACTORING
} t_coder_state;

typedef struct s_coder
{
    int id;
    t_coder_state state;
    int dongles_held;
    long long start_time;
    t_dongle left_dongle;
    t_dongle right_dongle;
    t_simulation *simulation;
    int total_coders;
}   t_coder;

typedef struct s_dongle
{
    pthread_mutex_t mutex;
    int is_taken;
    long long last_release_time;
}   t_dongle;

typedef struct s_simulation
{
    int total_coders;
    long long time_to_compile;
    long long time_to_debug;
    long long time_to_refactor;
    long long start_time;
}   t_simulation;

#endif
