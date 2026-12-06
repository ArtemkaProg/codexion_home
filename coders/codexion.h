#ifndef CODEXION_H
# define CODEXION_H

# include <stdio.h>
# include <stdlib.h>
# include <ctype.h>
# include <pthread.h>
# include <time.h>

# define bool int
# define true 1
# define false 0

typedef enum e_scheduler
{
    FIFO,
    EDF,
    CUSTOM
}   t_scheduler_type;

typedef struct s_dongle
{
    int     owner_id;
    long    available_at;
} t_dongle;

typedef struct s_coder
{
    int             id;
    pthread_t       thread;
    long            last_compile_start;
    int             compile_count;
    int             left_dongle;
    int             right_dongle;
    struct s_sim    *sim;
}   t_coder;

typedef struct s_request
{
    int     coder_id;
    long    arrival_time;
    long    deadline;
    long    sequence;
}   t_request;

typedef struct s_scheduler
{
    t_request       *heap;
    int             size;
    int             capacity;
    long        next_sequence;
    pthread_mutex_t mutex;
    pthread_cond_t cond;
}   t_scheduler;

typedef struct s_config
{
    int number_of_coders;
    int time_to_burnout;
    int time_to_compile;
    int time_to_debug;
    int time_to_refactor;
    int number_of_compiles_required;
    int dongle_cooldown;
    t_scheduler_type scheduler;
} t_config;

typedef struct s_sim
{
    t_config        config;
    t_coder         *coders;
    t_dongle        *dongles;
    t_scheduler     scheduler;
    pthread_t       monitor;
    long            start_time;
    int             stopped;
}   t_sim;

long    max(long a, long b);
bool    ft_strcmp(const char *s1, const char *s2);
bool    ft_atoi_safe(const char *str, int *result);
bool    parse_config(int argc, char **args, t_config *config);
bool    init_sim(t_sim *sim);
long    get_time_ms(void);
void    clean_sim(t_sim *sim);
void    free_sim_arrays(t_sim *sim);
void    *coder_routine(void *arg);
bool    acquire_dongles(t_coder *coder);
void    push_request(t_sim *sim, t_request request);
bool    process_requests(t_sim *sim);
void    *monitor_routine(void *arg);
void    log_event(t_coder *coder, const char *event);

#endif
