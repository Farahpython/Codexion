#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "includes/codexion.h"
#include "includes/structs.h"
#include <pthread.h>
#include <time.h>
#include <string.h>
#include <limits.h>

void *monitor_simulation(void *arg)
{
    t_monitor_data *monitor_data = (t_monitor_data *)arg;
    t_coder         **coders;
    t_simulation    *simulation;
    long long       last_compile_start;
    long long       elapsed;
    int             finished_coders;
    int             compile_count;
    int             i;

    coders = monitor_data->coders;
    simulation = monitor_data->simulation;
    while (1)
    {
        pthread_mutex_lock(&simulation->scheduler->mutex);
        if (!simulation->is_running)
        {
            pthread_mutex_unlock(&simulation->scheduler->mutex);
            break;
        }
        pthread_mutex_unlock(&simulation->scheduler->mutex);
        finished_coders = 0;
        i = 0;
        while (i < simulation->total_coders)
        {
            pthread_mutex_lock(&coders[i]->state_mutex);
            compile_count = coders[i]->compile_count;
            if (compile_count >= simulation->number_of_compiles_required)
            {
                finished_coders++;
                pthread_mutex_unlock(&coders[i]->state_mutex);
                i++;
                continue;
            }
            last_compile_start = coders[i]->last_compile_start;
            pthread_mutex_unlock(&coders[i]->state_mutex);
            elapsed = timeInMilliseconds() - last_compile_start;
            if (elapsed >= simulation->time_to_burnout)
            {
                pthread_mutex_lock(&simulation->scheduler->mutex);
                if (simulation->is_running)
                {
                    log_action(simulation, coders[i]->id, "burned out");
                    simulation->is_running = 0;
                    pthread_cond_broadcast(&simulation->scheduler->request_cond);
                    pthread_cond_broadcast(&simulation->scheduler->grant_cond);
                }
                pthread_mutex_unlock(&simulation->scheduler->mutex);
                return (NULL);
            }
            i++;
        }
        if (finished_coders == simulation->total_coders)
        {
            pthread_mutex_lock(&simulation->scheduler->mutex);
            simulation->is_running = 0;
            pthread_cond_broadcast(&simulation->scheduler->request_cond);
            pthread_cond_broadcast(&simulation->scheduler->grant_cond);
            pthread_mutex_unlock(&simulation->scheduler->mutex);
            return (NULL);
        }
        usleep(1000);
    }
    return (NULL);
}

void log_action(t_simulation *simulation, int coder_id, const char *message)
{
    long long timestamp;
    if (!simulation->is_log_mutex_initialized)
        return;
    pthread_mutex_lock(&simulation->log_mutex);
    timestamp = timeInMilliseconds() - simulation->start_time;
    printf("%lld %d %s\n", timestamp, coder_id, message);
    pthread_mutex_unlock(&simulation->log_mutex);

}

int has_more_compiles(t_coder *coder)
{
    int compile_count;

    pthread_mutex_lock(&coder->state_mutex);
    compile_count = coder->compile_count;
    pthread_mutex_unlock(&coder->state_mutex);

    return (compile_count < coder->simulation->number_of_compiles_required);
}

void *take_dongle(void *arg)
{
   
    t_request request;
    t_coder *coder = (t_coder *)arg;
    t_scheduler *scheduler = coder->simulation->scheduler;
    int is_running;
    while (has_more_compiles(coder))
    {
        init_request(&request, coder);
        if (!submit_request(scheduler, &request))
        {
            printf("Failed to submit request for coder %d\n", coder->id);
            return (NULL);
        }
        pthread_mutex_lock(&scheduler->mutex);
        while (coder->granted == 0 && coder->simulation->is_running)
            pthread_cond_wait(&scheduler->grant_cond, &scheduler->mutex);

        if (!coder->simulation->is_running)
        {
            pthread_mutex_unlock(&scheduler->mutex);
            return (NULL);
        }

        coder->granted = 0;
        pthread_mutex_unlock(&scheduler->mutex);
        perform_activity(coder, COMPILING);
        pthread_mutex_lock(&scheduler->mutex);
        is_running = coder->simulation->is_running;
        pthread_mutex_unlock(&scheduler->mutex);
        if (!is_running)
            return (NULL);
        perform_activity(coder, DEBUGGING);
        pthread_mutex_lock(&scheduler->mutex);
        is_running = coder->simulation->is_running;
        pthread_mutex_unlock(&scheduler->mutex);
        
        if (!is_running)
            return (NULL);
        perform_activity(coder, REFACTORING);
        pthread_mutex_lock(&coder->state_mutex);
        coder->compile_count++;
        pthread_mutex_unlock(&coder->state_mutex);
    }
    return (NULL);
}


void *start_scheduler(void *arg)
{
    t_scheduler *scheduler = (t_scheduler *)arg;
    // continuously processes requests until the simulation stops
    long long cooldown;
    struct timespec timeout;
    while (1)
    {
        t_request request;
        pthread_mutex_lock(&scheduler->mutex);
        while (scheduler->size == 0 && scheduler->simulation->is_running)
        {
            pthread_cond_wait(&scheduler->request_cond,
                              &scheduler->mutex);
        }
        if (!scheduler->simulation->is_running)
        {
            pthread_mutex_unlock(&scheduler->mutex);
            break;
        }
        int result;
        result = select_request(scheduler, &request);
        if (result < 0)
        {
            scheduler->simulation->is_running = 0;
            pthread_cond_broadcast(&scheduler->grant_cond);
            pthread_cond_broadcast(&scheduler->request_cond);
            pthread_mutex_unlock(&scheduler->mutex);
            break;
        }
        if (result == 0)
        {
            cooldown = get_min_cooldown(scheduler);
            if (cooldown > 0)
            {
                if (!get_timeout(&timeout, cooldown))
            {
                scheduler->simulation->is_running = 0;
                pthread_cond_broadcast(&scheduler->grant_cond);
                pthread_cond_broadcast(&scheduler->request_cond);
                pthread_mutex_unlock(&scheduler->mutex);
                break;
            }
            pthread_cond_timedwait(&scheduler->request_cond,
                                   &scheduler->mutex, &timeout);
            }
        else
            pthread_cond_wait(&scheduler->request_cond,
                            &scheduler->mutex); 
        }
        
        pthread_mutex_unlock(&scheduler->mutex);
    }
    return (NULL);
}

int start_simulation(t_simulation *simulation, t_scheduler *scheduler, t_scheduling_policy policy)
{
    simulation->start_time = timeInMilliseconds();
    simulation->is_running = 1;
    simulation->is_log_mutex_initialized = 0;
    if (pthread_mutex_init(&simulation->log_mutex, NULL) != 0)
    {
        return (0);
    }
    simulation->is_log_mutex_initialized = 1;
    if (!init_scheduler(scheduler, simulation->total_coders)) {
        pthread_mutex_destroy(&simulation->log_mutex);
        simulation->is_log_mutex_initialized = 0;
        fprintf(stderr, "Failed to initialize scheduler\n");
        return (0);
    }
    simulation->scheduler = scheduler;
    scheduler->simulation = simulation;
    scheduler->policy = policy;
    simulation->dongles = NULL;
    if (!init_dongles(&simulation->dongles, simulation->total_coders, simulation->dongle_cooldown)) {
        free_scheduler(scheduler);
        pthread_mutex_destroy(&simulation->log_mutex);
        simulation->is_log_mutex_initialized = 0;
        fprintf(stderr, "Failed to initialize dongles\n");
        return (0);
    }
    return (1);
}

int create_scheduler_thread(t_scheduler *scheduler, pthread_t *scheduler_thread)
{
    // Create the scheduler thread
    if (pthread_create(scheduler_thread, NULL,
                   start_scheduler, scheduler) != 0)
    {
        perror("Failed to create scheduler thread");
        return (0);
    }
    return (1);
}


int allocate_init_create_assign(t_simulation *simulation,
    t_coder **coders, pthread_t *th, int total_coders,
    int *created_threads, int *initialized_coders)
{
    int i;

    *created_threads = 0;
    *initialized_coders = 0;
    i = 0;
    while (i < total_coders)
    {
        if (!init_and_allocate_coder(&coders[i], i, simulation))
        {
            perror("Failed to allocate memory for coder");
            return (0);
        }
        (*initialized_coders)++;

        if (pthread_create(&th[i], NULL, take_dongle,
                coders[i]) != 0)
        {
            fprintf(stderr, "Failed to create coder thread %d\n", i);
            return (0);
        }
        (*created_threads)++;
        i++;
    }
    
    return (1);
}


void shutdown_simulation(t_simulation *simulation,
    t_scheduler *scheduler, pthread_t scheduler_thread,
    pthread_t *th, int created_threads,
    t_coder **coders, int initialized_coders)
{
    int i;

    pthread_mutex_lock(&scheduler->mutex);
    simulation->is_running = 0;
    pthread_cond_broadcast(&scheduler->request_cond);
    pthread_cond_broadcast(&scheduler->grant_cond);
    pthread_mutex_unlock(&scheduler->mutex);

    i = 0;
    while (i < created_threads)
    {
        pthread_join(th[i], NULL);
        i++;
    }
    pthread_join(scheduler_thread, NULL);
    free_all(coders, simulation, scheduler, initialized_coders);
}


void parse_arguments(t_simulation *simulation, char **argv)
{
    simulation->total_coders = atoi(argv[1]);
    simulation->time_to_burnout = atoll(argv[2]);
    simulation->time_to_compile = atoll(argv[3]);
    simulation->time_to_debug = atoll(argv[4]);
    simulation->time_to_refactor = atoll(argv[5]);
    simulation->number_of_compiles_required = atoi(argv[6]);
    simulation->dongle_cooldown = atoll(argv[7]);
}

int is_within_range(char *str, long long max)
{
    long long value;
    int digit;
    int i;

    value = 0;
    i = 0;
    while (str[i] != '\0')
    {
        digit = str[i] - '0';
        if (value > (max - digit) / 10)
            return (0);
        value = value * 10 + digit;
        i++;
    }
    return (1);
}

int int_validation(char **argv)
{
    int i;
    int j;

    i = 1;
    while (i <= 7)
    {
        if (argv[i][0] == '\0')
            return (0);
        j = 0;
        while (argv[i][j] != '\0')
        {
            if (argv[i][j] < '0' || argv[i][j] > '9')
                return (0);
            j++;
        }
        i++;
    }
   if (!is_within_range(argv[1], INT_MAX) || atoi(argv[1]) <= 0)
        return (0);
    i = 2;
    while (i <= 5)
    {
        if (!is_within_range(argv[i], LLONG_MAX) || atoll(argv[i]) <= 0)
            return (0);
        i++;
    }
    if (!is_within_range(argv[6], INT_MAX) || atoi(argv[6]) <= 0)
        return (0);

    if (!is_within_range(argv[7], LLONG_MAX))
        return (0);
    return (1);
}

int validate_arguments(int argc, char **argv,
    t_scheduling_policy *policy)
{
    if (argc != 9)
        return (0);
    if (strcmp(argv[8], "fifo") == 0)
        *policy = FIFO;
    else if (strcmp(argv[8], "edf") == 0)
        *policy = EDF;
    else
        return (0);
    if (!int_validation(argv))
        return (0);
    return (1);
}
    
int main(int argc, char *argv[])
{
    t_simulation simulation;
    t_scheduler scheduler;
    t_scheduling_policy policy;

    if (!validate_arguments(argc, argv, &policy))
        return (1);
    parse_arguments(&simulation, argv);
    
    int created_threads;
    int initialized_coders;
    pthread_t scheduler_thread;
    pthread_t th[simulation.total_coders];
    t_coder *coder_data[simulation.total_coders];
    pthread_t monitor_thread;
    t_monitor_data monitor_data;
    
    created_threads = 0;
    initialized_coders = 0;
  

    if (!start_simulation(&simulation, &scheduler, policy))
    {
        fprintf(stderr, "Failed to start simulation\n");
        return (1);
    }

    if (!create_scheduler_thread(simulation.scheduler,
            &scheduler_thread))
    {
        free_all(NULL, &simulation, simulation.scheduler, 0);
        return (1);
    }

    if (!allocate_init_create_assign(&simulation, coder_data, th,
            simulation.total_coders, &created_threads, &initialized_coders))
    {
        shutdown_simulation(&simulation, simulation.scheduler,
            scheduler_thread, th, created_threads,
            coder_data, initialized_coders);
        return (1);
    }

    monitor_data.coders = coder_data;
    monitor_data.simulation = &simulation;
    if (pthread_create(&monitor_thread, NULL,
            monitor_simulation, &monitor_data) != 0)
    {
        fprintf(stderr, "Failed to create monitor thread\n");
        shutdown_simulation(&simulation, simulation.scheduler,
            scheduler_thread, th, created_threads,
            coder_data, initialized_coders);
        return (1);
    }

    pthread_join(monitor_thread, NULL);

    shutdown_simulation(&simulation, simulation.scheduler,
        scheduler_thread, th, created_threads,
        coder_data, initialized_coders);

    return (0);
}
