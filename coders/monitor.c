#include "codexion.h"
#include <errno.h>

static bool coder_burned_out(t_coder *coder, long now)
{
    t_sim *sim;
    long deadline;

    sim = coder->sim;
    if (coder->compile_count >= coder->sim->config.number_of_compiles_required)
        return (false);
    if (coder->last_compile_start == 0)
        deadline = sim->start_time + sim->config.time_to_burnout;
    else
        deadline = coder->last_compile_start + sim->config.time_to_burnout;
    return (now >= deadline);
}

static bool check_burnout(t_sim *sim)
{
    int i;
    long now;

    now = get_time_ms();
    i = 0;
    while (i < sim->config.number_of_coders)
    {
        if (coder_burned_out(&sim->coders[i], now))
        {
            printf("[%ld ms] Coder %d burned out\n",
                now - sim->start_time, sim->coders[i].id);
            return (true);
        }
        i++;
    }
    return (false);
}

static long next_deadline(t_sim *sim)
{
    long nearest;
    long deadline;
    int i;

    nearest = 0;
    i = 0;
    while (i < sim->config.number_of_coders)
    {
        if (sim->coders[i].compile_count
            < sim->config.number_of_compiles_required)
        {
            if (sim->coders[i].last_compile_start == 0)
                deadline = sim->start_time
                    + sim->config.time_to_burnout;
            else
                deadline = sim->coders[i].last_compile_start
                    + sim->config.time_to_burnout;

            if (nearest == 0 || deadline < nearest)
                nearest = deadline;
        }
        i++;
    }
    return (nearest);
}

static struct timespec get_deadline(long ms)
{
    struct timespec deadline;

    deadline.tv_sec = ms / 1000;
    deadline.tv_nsec = (ms % 1000) * 1000000L;
    return (deadline);
}

static bool monitor_step(t_sim *sim)
{
    struct timespec deadline;
    long nearest;
    int status;

    if (check_burnout(sim))
    {
        sim->stopped = true;
        pthread_cond_broadcast(&sim->scheduler.cond);
        return (false);
    }
    nearest = next_deadline(sim);
    if (nearest == 0)
        return (false);
    deadline = get_deadline(nearest);
    status = pthread_cond_timedwait(&sim->scheduler.cond,
            &sim->scheduler.mutex, &deadline);
    if (status != 0 && status != ETIMEDOUT)
    {
        sim->stopped = true;
        pthread_cond_broadcast(&sim->scheduler.cond);
        return (false);
    }
    return (true);
}

void *monitor_routine(void *arg)
{
    t_sim *sim;

    sim = (t_sim *)arg;
    pthread_mutex_lock(&sim->scheduler.mutex);
    while (!sim->stopped && monitor_step(sim))
        ;
    pthread_mutex_unlock(&sim->scheduler.mutex);
    return (NULL);
}
