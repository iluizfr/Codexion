*This project was created as part of the 42 curriculum by lde-fre.*
# Codexion

## INTRODUCTION

The objective of this project is to master threads and mutexes in C, while handling race conditions, deadlocks, and synchronization issues.

The simulation consists of *coders* and *dongles*. Each coder needs two dongles to compile.

The `main` file, located at the root of the project, first calls the `parser` function, which checks whether the arguments provided through the command line are valid.

After validation, `main` initializes the required data and calls the `run` function.

## PROJECT STRUCTURE

### Initialization

The `run` function allocates memory for the coders and dongles, calls their initialization functions, and then starts the manager routine.

**init.c:** Contains the functions responsible for initializing the coders, dongles, and manager structures with their default values.

### Manager Routine

The manager routine is responsible for creating the monitor thread and all coder threads. It also joins all threads to ensure that the simulation finishes properly.

The `pthread_join` function makes the main thread wait until the threads it created have finished their execution.

The main functions involved in `manager_routine.c` are:

- `monitor_routine`
- `stop_simulation`
- `destroy_mutex`
- `create_coders`
- `analyze`
- `destroy_priority_queue`

**monitor_routine:** This thread continuously monitors the coders to check whether any of them has burned out. It iterates through the list of coders and checks whether the time since their last compilation exceeds the allowed time.

If a coder burns out, the monitor activates the `stop` flag in the manager structure and marks the corresponding coder as burned.

**stop_simulation:** Activates the `stop` flag in the manager structure, allowing all threads to terminate their execution. It also broadcasts to waiting threads so they can wake up and check the simulation state.

**destroy_mutex:** Destroys the mutexes associated with the dongles and manager.

**create_coders:** Creates the coder threads and returns the number of successfully created threads. If thread creation fails, it activates the `stop` flag in the manager structure.

**analyze:** Displays the simulation results in the terminal, including how many coders successfully completed the required number of compilations, the elapsed time, and the ID of the coder that burned out, if applicable.

**destroy_priority_queue:** Destroys the condition variable and mutex associated with the priority queue, frees the memory allocated for the heap, and resets the structure values.

## CODER ROUTINE

The simulation runs through the coder threads until all coders have completed their required number of compilations or the manager stops the simulation.

**coder_routine:** First, it checks whether there is only one coder. If so, it handles this as a special case.

Why? Because with only one coder, there is only one dongle available, making compilation impossible since two dongles are required. The subject does not clearly specify how this particular case should be handled, so I decided to let the coder run until it burns out.

In all other cases, the coder executes a loop until it completes the required number of compilations or the manager detects a burnout.

Inside this loop, three main actions are performed:

- `compile`
- `debug`
- `refactor`

After the loop finishes, the routine checks whether the coder has burned out or successfully completed the required number of compilations. If the coder reaches the required amount, its `finished` flag is activated.

## CODER ACTIONS

The three actions performed by each coder are `compile`, `debug`, and `refactor`.

**compile:** Returns `1` if the compilation succeeds and `0` otherwise.

A compilation can fail if the coder cannot acquire the two required dongles. To handle this, the function first attempts to acquire them using `acquire_dongles`.

**debug:** Simulates the debugging process by making the coder wait for the configured debugging time.

**refactor:** Simulates the refactoring process by making the coder wait for the configured refactoring time.

## DONGLE MANAGEMENT

**acquire_dongles:** This function is responsible for acquiring the two dongles required for compilation.

It uses an important rule to prevent deadlocks: dongles must always be acquired in ascending order of their IDs, regardless of whether they are located on the coder's left or right side.

Why does this prevent deadlocks?

A deadlock could occur if every coder acquired one dongle and waited for another one. Since all coders would be waiting for a resource held by another coder, none of them could continue.

By always acquiring the dongle with the smaller ID first, we establish a global ordering of resource acquisition. This prevents circular waiting and eliminates this type of deadlock.

After determining the correct acquisition order, `acquire_dongles` calls `wait_dongles`.

**wait_dongles:** Handles the synchronization required before a coder can acquire its dongles.

Instead of allowing coders to compete randomly for available dongles, this function uses a priority queue to determine which coder should have access to them.

A coder must wait until it reaches the front of the queue and both required dongles are available.

The queue uses a condition variable to put waiting threads to sleep. When dongles are released or the queue changes, waiting threads are notified and can check whether they are allowed to proceed.

**release_dongle:** Releases a dongle after compilation and updates its availability time according to the configured cooldown.

It also broadcasts to the priority queue's condition variable, allowing waiting coders to check whether they can acquire their dongles.

## PRIORITY QUEUE

The project implements a priority queue using a binary min-heap to manage access to dongles.

This queue supports two scheduling algorithms:

**FIFO (First In, First Out):**

Coders are served according to the order in which they enter the queue. The coder that requests the dongles first gets priority.

**EDF (Earliest Deadline First):**

Coders are prioritized according to their deadlines. The deadline is calculated using their last compilation time plus the allowed time before burnout.

The coder with the earliest deadline receives priority.

The priority queue is protected by a mutex to prevent concurrent modifications, and a condition variable is used to synchronize waiting threads.

The heap automatically maintains its priority order whenever elements are inserted or removed.

## BURNOUT DETECTION

A coder burns out when the time since its last successful compilation exceeds the configured `time_to_burnout`.

The monitor thread continuously checks this condition for every coder that has not finished its required compilations.

Once a burnout is detected, the simulation is stopped, and the corresponding coder is marked as burned.

## SIMULATION FLOW

The overall execution follows these steps:

1. Parse and validate the command-line arguments.
2. Initialize the manager, coders, and dongles.
3. Allocate the required memory.
4. Initialize the priority queue.
5. Create the monitor thread.
6. Create all coder threads.
7. Run the simulation using the selected scheduling algorithm.
8. Monitor coders for burnout.
9. Stop the simulation when a coder burns out or all coders finish.
10. Join the threads and release the allocated resources.
11. Display the final simulation results.

## COMMAND-LINE ARGUMENTS

The program expects the following arguments:

```bash
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug time_to_refactor number_of_compiles_required dongle_cooldown fifo|edf
```

| Argument | Description |
|---|---|
| `number_of_coders` | Number of coders participating in the simulation. |
| `time_to_burnout` | Maximum time allowed between successful compilations. |
| `time_to_compile` | Time required to compile. |
| `time_to_debug` | Time required to debug. |
| `time_to_refactor` | Time required to refactor. |
| `number_of_compiles_required` | Number of successful compilations required for each coder. |
| `dongle_cooldown` | Time a dongle must remain unavailable after being released. |
| `fifo\|edf` | Scheduling algorithm used by the priority queue. |

## COMPILATION

Compile the project using:

```bash
make
```

To clean the object files:

```bash
make clean
```

To remove all generated files:

```bash
make fclean
```

To recompile everything:

```bash
make re
```

## TESTING

The project can be tested with different numbers of coders, timing configurations, and scheduling algorithms.

Example using FIFO:

```bash
./codexion 5 700 100 100 100 3 100 "fifo"
```

Example using EDF:

```bash
./codexion 5 700 100 100 100 3 100 "edf"
```

To check for memory and thread synchronization issues, Valgrind Helgrind can be used:

```bash
valgrind --tool=helgrind ./codexion 5 3000 100 100 100 5 100 "fifo"
```

Helgrind helps detect potential race conditions, incorrect mutex usage, and other thread synchronization problems.