#include "codexion.h"
#include <errno.h>

static struct timespec ms_to_timespec(long time_ms)
{
    struct timespec result;

    result.tv_sec = time_ms / 1000;
    result.tv_nsec = (time_ms % 1000) * 1000000L;
    return (result);
}

static long request_cooldown_end(t_sim *sim, t_request *request)
{
    t_coder *coder;
    t_dongle *left;
    t_dongle *right;

    coder = &sim->coders[request->coder_id - 1];
    left = &sim->dongles[coder->left_dongle];
    right = &sim->dongles[coder->right_dongle];
    if (left == right)
        return (0);
    if (left->owner_id != -1 || right->owner_id != -1)
        return (0);
    return (max(left->available_at, right->available_at));
}

static long cooldown_end(t_sim *sim)
{
    long nearest;
    long ready_at;
    int i;

    nearest = 0;
    i = 0;
    while (i < sim->scheduler.size)
    {
        ready_at = request_cooldown_end(sim,
                &sim->scheduler.heap[i]);
        if (ready_at != 0
            && (nearest == 0 || ready_at < nearest))
            nearest = ready_at;
        i++;
    }
    return (nearest);
}

static int wait_for_change(t_sim *sim)
{
    struct timespec deadline;
    long ready_at;

    ready_at = cooldown_end(sim);
    if (ready_at == 0)
        return (pthread_cond_wait(&sim->scheduler.cond,
            &sim->scheduler.mutex));
    deadline = ms_to_timespec(ready_at);
    return (pthread_cond_timedwait(&sim->scheduler.cond,
        &sim->scheduler.mutex, &deadline));
}

static bool wait_phase(t_sim *sim, long duration_ms)
{
    struct timespec deadline;
    int status;
    long end_at;
    bool not_stopped;

    pthread_mutex_lock(&sim->scheduler.mutex);
    end_at = get_time_ms() + duration_ms;
    deadline = ms_to_timespec(end_at);
    while (!sim->stopped && get_time_ms() < end_at)
    {
        status = pthread_cond_timedwait(&sim->scheduler.cond,
            &sim->scheduler.mutex, &deadline);
        if (status != 0 && status != ETIMEDOUT)
        {
            sim->stopped = true;
            pthread_cond_broadcast(&sim->scheduler.cond);
            break ;
        }
    }
    not_stopped = !sim->stopped;
    pthread_mutex_unlock(&sim->scheduler.mutex);
    return (not_stopped);
}

static bool simulation_stopped(t_sim *sim)
{
    bool stopped;

    pthread_mutex_lock(&sim->scheduler.mutex);
    stopped = sim->stopped;
    pthread_mutex_unlock(&sim->scheduler.mutex);
    return (stopped);
}

static void set_request(t_coder *coder, t_request *request)
{
    t_sim   *sim;

    sim = coder->sim;
    request->coder_id = coder->id;
    request->arrival_time = get_time_ms();

    if (coder->last_compile_start == 0)
        request->deadline = sim->start_time
            + sim->config.time_to_burnout;
    else
        request->deadline = coder->last_compile_start
            + sim->config.time_to_burnout;

    request->sequence = sim->scheduler.next_sequence++;
}

static bool has_dongles(t_coder *coder)
{
    t_dongle *left;
    t_dongle *right;
    t_sim *sim;
    bool has_dongles;

    sim = coder->sim;
    left = &sim->dongles[coder->left_dongle];
    right = &sim->dongles[coder->right_dongle];
    has_dongles = (left->owner_id == coder->id &&
            right->owner_id == coder->id);
    return (has_dongles);
}

static void release_dongles(t_coder *coder)
{
    t_sim *sim;
    t_dongle *left;
    t_dongle *right;
    long available;

    sim = coder->sim;
    pthread_mutex_lock(&sim->scheduler.mutex);
    left = &sim->dongles[coder->left_dongle];
    right = &sim->dongles[coder->right_dongle];
    left->owner_id = -1;
    right->owner_id = -1;
    available = get_time_ms() + sim->config.dongle_cooldown;
    left->available_at = available;
    right->available_at = available;
    log_event(coder, "released dongles");
    while (!sim->stopped && process_requests(sim))
        ;
    pthread_cond_broadcast(&sim->scheduler.cond);
    pthread_mutex_unlock(&sim->scheduler.mutex);
}

bool acquire_dongles(t_coder *coder)
{
    t_sim   *sim;
    t_request request;
    int status;
    bool acquired;

    sim = coder->sim;
    pthread_mutex_lock(&sim->scheduler.mutex);

    if (sim->stopped ||
        sim->scheduler.size >= sim->scheduler.capacity)
    {
        pthread_mutex_unlock(&sim->scheduler.mutex);
        return (false);
    }
    set_request(coder, &request);
    push_request(sim, request);
    printf("[%ld ms] REQUEST Coder %d, seq=%ld, deadline=%ld\n",
        get_time_ms() - sim->start_time,
        request.coder_id,
        request.sequence,
        request.deadline - sim->start_time);
    while (process_requests(sim))
        ;
    while (!sim->stopped && !has_dongles(coder))
    {
        status = wait_for_change(sim);
        if (status != 0 && status != ETIMEDOUT)
        {
            sim->stopped = true;
            pthread_cond_broadcast(&sim->scheduler.cond);
            break ;
        }
        while (!sim->stopped && process_requests(sim))
            ;
    }
    acquired = (!sim->stopped && has_dongles(coder));
    pthread_mutex_unlock(&sim->scheduler.mutex);
    return (acquired);
}

static bool compile(t_coder *coder)
{
    t_sim *sim;

    sim = coder->sim;
    pthread_mutex_lock(&sim->scheduler.mutex);
    if (sim->stopped)
    {
        pthread_mutex_unlock(&sim->scheduler.mutex);
        return (false);
    }
    coder->last_compile_start = get_time_ms();
    pthread_cond_broadcast(&sim->scheduler.cond);
    coder->last_compile_start = get_time_ms();
    log_event(coder, "started compiling");
    pthread_cond_broadcast(&sim->scheduler.cond);
    pthread_mutex_unlock(&sim->scheduler.mutex);
    if (!wait_phase(sim, sim->config.time_to_compile))
        return (false);
    pthread_mutex_lock(&sim->scheduler.mutex);
    coder->compile_count++;
    pthread_cond_broadcast(&sim->scheduler.cond);
    pthread_mutex_unlock(&sim->scheduler.mutex);
    return (true);
}

static bool coder_finished(t_coder *coder)
{
    t_sim *sim;
    bool finished;

    sim = coder->sim;
    pthread_mutex_lock(&sim->scheduler.mutex);
    finished = coder->compile_count >= sim->config.number_of_compiles_required;
    pthread_mutex_unlock(&sim->scheduler.mutex);
    return (finished);
}

void *coder_routine(void *arg)
{
    t_coder *coder;
    bool compiled;

    coder = (t_coder *)arg;
    while (!simulation_stopped(coder->sim))
    {
        if (!acquire_dongles(coder))
            break ;
        compiled = compile(coder);
        release_dongles(coder);
        if (!compiled)
            break ;
        if (coder_finished(coder))
            break ;
        if (!wait_phase(coder->sim, coder->sim->config.time_to_debug))
            break ;
        if (!wait_phase(coder->sim, coder->sim->config.time_to_refactor))
            break ;
    }
    return (NULL);
}
