*This project has been created as part of the 42 curriculum by lde-fre.*

# Codexion

## Description

Codexion is a multithreading simulation written in C, designed to explore threads, mutexes, condition variables, and concurrency problems
The simulation consists of coders and dongles. Each coder needs two dongles to compile and performs three actions: compiling, debugging, and refactoring
A monitor thread detects burnout and stops the simulation when necessary. The simulation also ends when all coders complete the required number of compilations.
A priority queue implemented using a binary min-heap supports two scheduling algorithms:

- **FIFO (First In, First Out):** Prioritizes coders according to their arrival order.
- **EDF (Earliest Deadline First):** Prioritizes coders according to their burnout deadlines.

## Instructions

### Compilation

```bash
make
```

Other available commands:

- `make clean`: Removes object files.
- `make fclean`: Removes object files and the executable.
- `make re`: Recompiles the project.

### Execution

```bash
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug time_to_refactor number_of_compiles_required dongle_cooldown fifo|edf
```

All time arguments are expressed in milliseconds.

| Argument | Description |
|---|---|
| `number_of_coders` | Number of coders. |
| `time_to_burnout` | Maximum time before burnout. |
| `time_to_compile` | Compilation duration. |
| `time_to_debug` | Debugging duration. |
| `time_to_refactor` | Refactoring duration. |
| `number_of_compiles_required` | Required compilations per coder. |
| `dongle_cooldown` | Waiting time before a dongle becomes available again. |
| `fifo` or `edf` | Scheduling algorithm. |

### Examples

```bash
./codexion 5 3000 100 100 100 3 100 fifo
./codexion 5 3000 100 100 100 3 100 edf
```

## Project structure

- `parser`: Validates command-line arguments.
- `run`: Allocates memory and initializes the simulation.
- `manager_routine`: Creates and joins coder and monitor threads.
- `coder_routine`: Executes the compilation, debugging, and refactoring cycle.
- `monitor_routine`: Monitors coders and detects burnout.
- `acquire_dongles`: Determines the dongle acquisition order.
- `wait_dongles`: Coordinates dongle acquisition through the priority queue.
- `release_dongle`: Releases dongles and updates their cooldown.
- `stop_simulation`: Stops the simulation and wakes waiting threads.

## Blocking cases handled

### Deadlock prevention

A deadlock requires four conditions to occur simultaneously:

- Mutual exclusion
- Hold and wait
- No preemption
- Circular wait

Dongles are always acquired in ascending order of their IDs. This eliminates the circular wait condition for dongle acquisition, preventing this type of deadlock.

### Starvation prevention

A priority queue controls access to dongles instead of allowing unrestricted competition between threads
FIFO promotes fairness by respecting arrival order, while EDF prioritizes coders closest to their burnout deadlines. Both strategies reduce starvation risk. Coders with independent dongles
can advance without waiting for the first coder in the heap. The initial requests
are inserted at startup, with odd-numbered coders first. For odd-sized
circles, first compiles may be staggered according to compile time, cooldown
and burnout time.

### Cooldown handling

When a dongle is released, its next availability timestamp is updated according to the configured cooldown. Coders must wait until both required dongles are available and their cooldown periods have expired. Both dongles are marked busy under their mutexes. The queue mutex serializes reservations and releases.

### Precise burnout detection

The monitor continuously compares the current time with each unfinished coder's last compilation timestamp.
When the elapsed time reaches the burnout limit, the monitor marks the coder as burned, stops the simulation, and notifies waiting threads.
Timestamp-based monitoring improves detection accuracy.

### Log serialization

Normal log messages use `log_message`; `start_compile` prints the three
compilation messages together. Access to terminal output must be synchronized to prevent interleaved messages and ensure that normal actions are not logged after burnout.

### Single coder case

When there is only one coder, compilation is impossible because only one dongle exists. This case is handled separately, allowing the coder to run until burnout.

## Thread synchronization mechanisms

### Mutexes (`pthread_mutex_t`)

Mutexes protect shared resources and prevent race conditions.
They are used to coordinate access to dongles, priority queue operations, and shared simulation state. Logging also requires mutex protection.
For example, the coder updates its last compilation timestamp while the monitor reads it. Both operations must use the same appropriate mutex to prevent a data race.

### Condition variables (`pthread_cond_t`)

Condition variables allow coders to wait for dongles without continuously checking their availability.
When a dongle is released, `pthread_cond_broadcast` notifies waiting threads. Coders with priority retry unavailable dongles with a short sleep to allow cooldown to expire. Each coder then rechecks its priority, dongle availability, and simulation state.

### Event-based synchronization

Condition-variable notifications allow threads to communicate when resources become available, the queue changes, or the simulation stops.
The monitor communicates burnout through the shared stop flag and wakes waiting coders so they can terminate safely.
Finally, `pthread_join` ensures that all threads terminate before shared resources are destroyed.

## Testing

Valgrind can be used to detect memory leaks:

```bash
valgrind --leak-check=full ./codexion 5 3000 100 100 100 5 100 fifo
```

Helgrind can be used to detect race conditions, incorrect mutex usage, and synchronization issues:

```bash
valgrind --tool=helgrind ./codexion 5 3000 100 100 100 5 100 fifo
```

## Resources

- [POSIX Threads](https://man7.org/linux/man-pages/man7/pthreads.7.html)
- [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/)
- [Deadlocks and Coffman's conditions](https://en.wikipedia.org/wiki/Deadlock)
- [Binary heap](https://en.wikipedia.org/wiki/Binary_heap)
- [Priority queue](https://en.wikipedia.org/wiki/Priority_queue)
- [EDF scheduling](https://en.wikipedia.org/wiki/Earliest_deadline_first_scheduling)
- [Valgrind Helgrind documentation](https://valgrind.org/docs/manual/hg-manual.html)

### AI usage

AI was used as a learning tool to understand the functions and new concepts of the project, and to review and correct the, scheduling, logging and termination.

- Understanding threads, mutexes, condition variables, and concurrency problems
- Interpreting Helgrind reports and investigating race conditions.
