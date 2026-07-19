*This project was completed as part of the common core curriculum at École 42 Marseille.*

# Codexion

---

## 📚 Navigation

**[🇬🇧 English Version](README.md)** | **[🇫🇷 Version Française](README_FR.md)**

---

![C](https://img.shields.io/badge/C-99-blue) ![POSIX Threads](https://img.shields.io/badge/POSIX%20Threads-green) ![Makefile](https://img.shields.io/badge/Makefile-orange)

## Description

Codexion simulates multiple coders competing for limited USB dongles to compile quantum code. Each coder is a POSIX thread; dongles are shared resources protected by mutexes. The simulation supports FIFO and EDF scheduling via a custom binary min-heap priority queue. It stops when all coders have compiled `number_of_compiles_required` times or one burns out.

## Architecture

```mermaid
graph LR
    %% ── Orchestration (main.c) ──
    P[parse_config] --> I[init_all]
    I --> R[run_hub]
    R --> CL[cleanup]

    %% ── Thread spawning ──
    R --> CT[Coder Routine ×N]
    R --> MT[Monitor Routine ×1]

    %% ── Module dependencies ──
    CT -->|dongle ops| HUB[hub.c]
    HUB -->|heap| Q[queue.c]
    CT -->|utils| U[utils.c]
    MT -->|monitor| M[monitor.c]

    %% ── Shared state (codexion.h) ──
    HUB --- D[t_dongle · mutex · heap]
    CT --- C[t_coder · state · compile_done]
    MT --- C
    CT --- H[t_hub · hub_mutex · hub_finished]
    MT --- H
```

## Instructions

```sh
cd coders && make
./codexion 4 800 200 200 200 5 100 fifo
./codexion 4 800 200 200 200 5 100 edf
```

Arguments:

- `number_of_coders`
- `time_to_burnout` in milliseconds
- `time_to_compile` in milliseconds
- `time_to_debug` in milliseconds
- `time_to_refactor` in milliseconds
- `number_of_compiles_required`
- `dongle_cooldown` in milliseconds
- `scheduler` (`fifo` or `edf`)

## Blocking cases handled

- **Deadlock prevention**  -  ordered dongle acquisition (min-index first, both coders grab the lower-indexed dongle before the higher one). This breaks the circular wait condition of Coffman's conditions.
- **Starvation prevention**  -  each dongle has a priority queue (binary min-heap) that serves requests by arrival time (FIFO) or by deadline (EDF). A coder cannot be bypassed once its request is queued.
- **Dongle cooldown enforcement**  -  tracked via timestamp (`last_release_time`), enforced during the acquisition wait loop. The dongle is unavailable until `last_release_time + dongle_cooldown` has passed. Initialized to `-dongle_cooldown` so the first acquisition is not blocked.
- **Precise burnout detection**  -  a dedicated monitor thread polls every 1ms, comparing each coder's `last_compile_start + time_to_burnout` against the current time. The log is displayed within 10ms of the actual burnout.
- **Log serialization**  -  all print operations are serialized through a dedicated `log_mutex`, preventing interleaved output lines.
- **Thread-safe simulation shutdown**  -  the `hub_finished` flag, protected by `hub_mutex`, is set by the monitor and checked by coders before any state change. When the flag is set, coders abort waiting and exit their cycle.

## Thread synchronization mechanisms

- **Dongle mutex** (`pthread_mutex_t` per dongle)  -  protects the dongle state (`is_taken`, `last_release_time`, the priority queue). A coder must lock this mutex to inspect or modify a dongle.
- **Hub mutex** (`hub_mutex`)  -  protects global state shared between coders and the monitor: coder states (`COMPILING`, `DEBUGGING`, etc.), `last_compile_start`, `compile_done`, and `hub_finished`.
- **Log mutex** (`log_mutex`)  -  serializes all `printf` calls so log lines never interleave. Any thread holding a dongle or hub mutex is allowed to log without violating lock ordering.
- **Binary min-heap** (per dongle)  -  implements the FIFO/EDF scheduling logic. The scheduler is reduced to a priority value: `get_time_ms(start_time)` for FIFO, `last_compile_start + time_to_burnout` for EDF. The coder with the lowest priority value sits at the root and gets the dongle.
- **Condition variable + 1ms timeout** (per dongle)  -  replaces raw polling for wait loops. A coder that cannot acquire a dongle calls `pthread_cond_timedwait` with a 1ms timeout, which atomically unlocks the dongle mutex, waits, and re-locks. The timeout avoids the cooldown-expiry wake-up problem inherent to `pthread_cond_wait`. When a dongle is released, `pthread_cond_broadcast` wakes waiters immediately instead of waiting for the next timeout.
- **Monitor thread**  -  a dedicated thread polling every 1ms. It locks `hub_mutex`, checks each coder's deadline against `gettimeofday`, and sets `hub_finished` if a burnout is detected or all compilations are met. Coders detect the flag on their next mutex acquisition and stop gracefully.

### Race condition examples

| Scenario | Prevention |
|---|---|
| Two coders take the same dongle simultaneously | Each dongle has its own mutex; `is_taken` is set atomically under the lock |
| Coder reads `hub_finished` while monitor writes it | Both access under `hub_mutex` (monitor writes, coders read before state transitions) |
| Monitor reads coder state while coder updates it | Both under `hub_mutex`  -  the monitor locks, checks, then unlocks |
| Log interleaving | All `printf` calls go through `logs()` which locks `log_mutex` |

## Resources

- [Créer et tuer des processus fils en C - Mia Combeau / CodeQuoi](https://www.codequoi.com/creer-et-tuer-des-processus-fils-en-c/)
- [Threads, mutex et programmation concurrente en C - Mia Combeau / CodeQuoi](https://www.codequoi.com/threads-mutex-et-programmation-concurrente-en-c/)
- [POSIX Threads Programming (Lawrence Livermore National Laboratory)](https://hpc-tutorials.llnl.gov/posix/)
- [Binary Heap (Wikipedia)](https://en.wikipedia.org/wiki/Binary_heap)
- [man7.org  -  pthreads(7)](https://man7.org/linux/man-pages/man7/pthreads.7.html)

### AI Usage

- **Code architecture**  -  helping for comprehension of struct definitions, thread routines, and mutex lifecycles.
- **Concepts**  -  explaining binary heaps / priority queues, mutex synchronization and condition variables.
- **Debugging**  -  explaining race conditions, deadlock scenarios, and refactoring suggestions.
- **Documentation**  -  drafting this README.
