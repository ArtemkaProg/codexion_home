#include "codexion.h"

void log_event(t_coder *coder, const char *event)
{
    t_sim *sim;

    sim = coder->sim;
    printf("[%ld ms] Coder %d %s\n",
        get_time_ms() - sim->start_time,
        coder->id, event);
}