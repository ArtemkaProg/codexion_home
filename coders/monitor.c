#include "codexion.h"

static bool coder_burned_out(t_coder *coder, long now)
{
    t_sim *sim;
    long deadline;

    if (finished_coder(coder))
        return (false);
    sim = coder->sim;
    if (coder->last_compile_start == 0)
        deadline = sim->start_time + sim->config.time_to_burnout;
    else
        deadline = coder->last_compile_start + sim->config.time_to_burnout;
    return (now >= deadline);
}