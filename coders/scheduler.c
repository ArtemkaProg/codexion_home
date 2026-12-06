#include "codexion.h"

typedef bool (*t_cmp)(t_request *, t_request *);

static bool fifo(t_request *a, t_request *b)
{
    return (a->sequence < b->sequence);
}

static bool edf(t_request *a, t_request *b)
{
    if (a->deadline != b->deadline)
        return (a->deadline < b->deadline);
    return (a->sequence < b->sequence);
}

static t_cmp get_comparator(t_scheduler_type type)
{
    if (type == EDF)
        return (edf);
    return (fifo);
}

static void heapify_up(t_request *heap, int i, t_cmp cmp)
{
    int parent;
    t_request temp;

    while (i > 0)
    {
        parent = (i - 1) / 2;
        if (!cmp(&heap[i], &heap[parent]))
            break ;
        temp = heap[i];
        heap[i] = heap[parent];
        heap[parent] = temp;
        i = parent;
    }
}

static void heapify_down(t_request *heap, int size,
    int i, t_cmp cmp)
{
    int left;
    int right;
    int smallest;
    t_request temp;

    while (1)
    {
        left = 2 * i + 1;
        right = 2 * i + 2;
        smallest = i;
        if (left < size && cmp(&heap[left], &heap[smallest]))
            smallest = left;
        if (right < size && cmp(&heap[right], &heap[smallest]))
            smallest = right;
        if (smallest == i)
            break ;
        temp = heap[i];
        heap[i] = heap[smallest];
        heap[smallest] = temp;
        i = smallest;
    }
}

static bool give_dongles(t_sim *sim, t_request *request)
{
    t_coder *coder;
    t_dongle *left;
    t_dongle *right;
    long now;

    coder = &sim->coders[request->coder_id - 1];
    left = &sim->dongles[coder->left_dongle];
    right = &sim->dongles[coder->right_dongle];
    now = get_time_ms();

    if (left == right)
        return (false);
    if (left->owner_id != -1 || right->owner_id != -1)
        return (false);
    if (left->available_at > now || right->available_at > now)
        return (false);

    left->owner_id = coder->id;
    right->owner_id = coder->id;
    return (true);
}

void push_request(t_sim *sim, t_request request)
{
    t_scheduler *scheduler;

    scheduler = &sim->scheduler;
    scheduler->heap[scheduler->size] = request;
    scheduler->size++;
    heapify_up(scheduler->heap, scheduler->size - 1,
        get_comparator(sim->config.scheduler));
}

// static void pop_request(t_scheduler *scheduler,
//     bool (*cmp)(t_request *, t_request *))
// {
//     scheduler->size--;
//     if (scheduler->size > 0)
//     {
//         scheduler->heap[0] = scheduler->heap[scheduler->size];
//         heapify_down(scheduler->heap, scheduler->size, 0, cmp);
//     }
// }

static bool request_ready(t_sim *sim, t_request *request)
{
    t_coder  *coder;
    t_dongle *left;
    t_dongle *right;
    long     now;

    coder = &sim->coders[request->coder_id - 1];
    left = &sim->dongles[coder->left_dongle];
    right = &sim->dongles[coder->right_dongle];
    now = get_time_ms();
    if (left == right)
        return (false);
    if (left->owner_id != -1 || right->owner_id != -1)
        return (false);
    if (left->available_at > now || right->available_at > now)
        return (false);
    return (true);
}

static int find_available_request(t_sim *sim)
{
    t_scheduler *scheduler;
    t_cmp cmp;
    int best;
    int i;

    scheduler = &sim->scheduler;
    cmp = get_comparator(sim->config.scheduler);
    best = -1;
    i = 0;
    while (i < scheduler->size)
    {
        if (request_ready(sim, &scheduler->heap[i]))
        {
            if (best == -1 || cmp(&scheduler->heap[i],
                    &scheduler->heap[best]))
                best = i;
        }
        i++;
    }
    return (best);
}

static void remove_request(t_scheduler *scheduler,
    int index, t_cmp cmp)
{
    int parent;

    scheduler->size--;
    if (index == scheduler->size)
        return ;
    scheduler->heap[index] = scheduler->heap[scheduler->size];
    parent = (index - 1) / 2;
    if (index > 0 && cmp(&scheduler->heap[index],
            &scheduler->heap[parent]))
        heapify_up(scheduler->heap, index, cmp);
    else
        heapify_down(scheduler->heap, scheduler->size, index, cmp);
}

bool process_requests(t_sim *sim)
{
    t_request request;
    int index;

    index = find_available_request(sim);
    if (index == -1)
        return (false);
    request = sim->scheduler.heap[index];
    if (!give_dongles(sim, &request))
        return (false);
    printf("[%ld ms] GRANT Coder %d, seq=%ld, deadline=%ld\n",
        get_time_ms() - sim->start_time,
        request.coder_id,
        request.sequence,
        request.deadline - sim->start_time);
    remove_request(&sim->scheduler, index,
        get_comparator(sim->config.scheduler));
    pthread_cond_broadcast(&sim->scheduler.cond);
    return (true);
}