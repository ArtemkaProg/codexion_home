*This activity has been created as part of the 42 curriculum by avalchuk.*

# Codexion

A concurrent programming simulation in C where coders compete for a limited number of USB dongles. Codexion explores POSIX threads, synchronization, priority scheduling, resource contention, and deadline monitoring.

## Description

Each coder runs in a separate thread and alternates between **compiling**, **debugging**, and **refactoring**. Compiling requires two neighboring dongles. There is one dongle between every pair of coders, arranged in a ring, so neighboring coders cannot compile simultaneously.

A dongle is temporarily unavailable after release because of a configurable cooldown. If a coder fails to **start** another compile before its burnout deadline, the monitor stops the simulation. The simulation also ends once every coder has completed the required number of compiles.

The project implements two scheduling policies:

- **FIFO (First In, First Out):** uses the sequence in which requests arrive. Older conflicting requests take precedence.
- **EDF (Earliest Deadline First):** prioritizes requests by `last_compile_start + time_to_burnout`, using arrival order as a tie-breaker. The scheduler evaluates resource availability so independent ready requests can proceed concurrently.

Pending requests are kept in a **binary min-heap**. Request selection also checks whether the required dongles are currently available.

## Instructions

### Build

Requirements: a POSIX-compatible environment, a C compiler, `make`, and pthread support. Developed and tested on Linux.

```bash
make          
make clean    
make fclean   
make re       
```

The Makefile uses `-Wall -Wextra -Werror -pthread`.

### Run

```bash
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

| Argument | Meaning |
| --- | --- |
| `number_of_coders` | Number of coder threads and dongles |
| `time_to_burnout` | Maximum time, in milliseconds, since the simulation began or the coder's last compile started |
| `time_to_compile` | Duration of compiling while holding both dongles (ms) |
| `time_to_debug` | Duration of debugging (ms) |
| `time_to_refactor` | Duration of refactoring (ms) |
| `number_of_compiles_required` | Completed compiles required from each coder |
| `dongle_cooldown` | Time after release before a dongle can be reused (ms) |
| `scheduler` | `fifo` or `edf` |

All numeric arguments must be positive integers, except `dongle_cooldown`, which can be zero.

Examples:

```bash
./codexion 5 5000 200 100 100 3 50 fifo
./codexion 5 5000 200 100 100 3 50 edf
```

Each event has the format `timestamp_ms coder_id action`. Actions include `has taken a dongle`, `is compiling`, `is debugging`, `is refactoring`, and `burned out`. The exact order can vary between runs because thread scheduling is nondeterministic.

## Implementation overview

- **Coder threads:** request dongles, compile, release dongles, then debug and refactor.
- **Scheduler:** stores requests in a heap and arbitrates resource acquisition using FIFO or EDF ordering.
- **Dongles:** store their current owner and next available timestamp.
- **Monitor thread:** checks burnout deadlines and signals termination.
- **Shared synchronization:** coordinates scheduler requests, dongle ownership, simulation state, and event output.

Key files:

```text
Makefile
coders/
  codexion.h             Data structures and declarations
  main.c                 Program entry point and thread lifecycle
  parse.c                Argument validation
  init.c, clean.c        Setup and cleanup
  coder*.c               Coder lifecycle, timing, acquisition, and release
  scheduler.c            FIFO/EDF comparators and request priority
  scheduler_heap.c       Binary heap operations
  scheduler_request.c    Selecting, granting, and removing requests
  monitor*.c             Burnout checks and monitor loop
  log.c                  Timestamped event output
  utils.c                Shared helpers
```

## Blocking cases handled

**Deadlock prevention.** A coder is granted **both** dongles in one scheduler-controlled operation, only when both are free and their cooldowns have expired. A coder does not hold one dongle while waiting for the other. This avoids the hold-and-wait situation that can lead to circular waiting in the dining-philosophers problem (one of Coffman's deadlock conditions).

**Starvation and fairness.** FIFO gives older conflicting requests precedence. EDF considers the earliest burnout deadlines among eligible requests. Allowing non-conflicting ready requests to proceed avoids unnecessary resource idling. Scheduling cannot make infeasible timing parameters feasible, so stress tests and deadline behavior still matter.

**Cooldown.** Each dongle records an `available_at` timestamp when released. The scheduler refuses to allocate it before this time, even if it is unowned.

**Burnout detection.** A separate monitor tracks each unfinished coder's deadline and uses timed waits rather than relying solely on periodic polling. On burnout, the simulation is stopped and waiting threads are signaled.

**Single-coder case.** With only one coder, two distinct dongles cannot be obtained; the coder cannot start compiling and eventually burns out.

**Log serialization.** Event messages are emitted while the shared scheduler mutex is held, preventing interleaved output from concurrent threads.

## Thread synchronization mechanisms

The implementation uses a `pthread_mutex_t` in the scheduler to protect shared state, including the pending-request heap, dongle ownership and availability, coder progress, and the simulation's stop flag. A `pthread_cond_t` allows threads to sleep and be notified of changes without continuously spinning.

- **Atomic allocation:** the scheduler checks both dongles and sets their owners while holding the mutex. Two coders cannot be granted the same dongle by concurrent scheduler operations.
- **Release and wakeup:** a coder releases both dongles, updates cooldown timestamps, processes newly eligible requests, and broadcasts to waiting threads.
- **Monitor communication:** changes to compile progress and simulation state notify the monitor through the condition variable. The monitor broadcasts on termination so waiting coders can exit.
- **Timed waiting:** condition-variable timed waits are used for deadlines and cooldown-related wakeups; waiting atomically releases and then reacquires the mutex.

## Testing

During development, the project was checked with compilation warnings enabled, Norminette, burnout scenarios, and repeated high-contention runs. One EDF stress scenario with **101 coders**, **3 required compiles**, and **zero cooldown** completed with **303 compile-start events** in each of five consecutive runs.

Example reproducible checks:

```bash
make re
norminette coders/
timeout 20s ./codexion 101 5000 200 100 100 3 0 edf
```

Successful stress runs are evidence of progress, not a proof that every interleaving is race-free or that all feasible scheduling scenarios avoid starvation.

## Resources

- [Linux `pthreads(7)` manual](https://man7.org/linux/man-pages/man7/pthreads.7.html) — POSIX threading concepts.
- [POSIX mutex operations](https://man7.org/linux/man-pages/man3/pthread_mutex_lock.3p.html) — mutual exclusion.
- [POSIX condition variables](https://man7.org/linux/man-pages/man3/pthread_cond_wait.3p.html) — waiting, signaling, and timed waits.
- [Dining philosophers problem](https://en.wikipedia.org/wiki/Dining_philosophers_problem) — classic resource-contention example.
- [Priority queue](https://en.wikipedia.org/wiki/Priority_queue) — heap-based request scheduling.

**AI usage:** AI assistance, including ChatGPT, was used to clarify concurrency concepts, discuss scheduler design trade-offs, review code paths, suggest debugging approaches and stress tests, and help draft this README. Proposed changes and test results were evaluated against the project's code and local execution.
