#include "codexion.h"

static struct timespec ms_to_timespec(long time_ms)
{
    struct timespec result;

    result.tv_sec = time_ms / 1000
    result.tv_nsec = (time_ms % 1000) * 1000000L
    return (result);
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
    while (process_requests(sim))
        ;
    pthread_cond_broadcast(&sim->scheduler.cond);
    pthread_mutex_unlock(&sim->scheduler.mutex);
}

bool acquire_dongles(t_coder *coder)
{
    t_sim   *sim;
    t_request request;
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
    while (process_requests(sim))
        ;
    while (!sim->stopped && !has_dongles(coder))
    {
        pthread_cond_wait(&sim->scheduler.cond,
            &sim->scheduler.mutex);
    }
    acquired = (!sim->stopped && has_dongles(coder));
    pthread_mutex_unlock(&sim->scheduler.mutex);
    return (acquired);
}

void *coder_routine(void *arg)
{
    t_coder *coder;

    coder = (t_coder *)arg;
    while (!simulation_stopped(coder->sim))
    {
        if (!acquire_dongles(coder))
            break ;
        // compile(coder);
        // release_dongles(coder);
        if (simulation_stopped(coder->sim))
            break ;
        // debug(coder);
        // refactor(coder);
    }
    return (NULL);
}
