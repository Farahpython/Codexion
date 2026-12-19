*This activity has been created as part of the 42 curriculum by fadarwis.*

# Codexion

## Description

Codexion is a concurrent programming project developed as part of the 42 curriculum.

The project simulates multiple coders competing for shared resources called dongles. Each coder operates in an independent thread and must acquire two dongles before performing a compilation.

The main goal is to implement a thread-safe simulation while addressing concurrency challenges such as race conditions, deadlocks, starvation, and precise burnout detection.

The project supports two scheduling policies:

- **FIFO (First In, First Out):** Requests are processed according to their arrival order.
- **EDF (Earliest Deadline First):** Requests are prioritized according to their deadlines.

## Instructions

Compile the project using:

```bash
make
```

Remove object files:

```bash
make clean
```

Remove object files and the executable:

```bash
make fclean
```

Recompile everything:

```bash
make re
```

### Execution

The program accepts the following arguments:

```bash
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```

The scheduler must be either `fifo` or `edf`.

Example:

```bash
./codexion 5 3000 200 200 200 10 400 fifo
```

This starts a simulation with:
- 5 coders.
- 3000 ms before burnout.
- 200 ms for compilation.
- 200 ms for debugging.
- 200 ms for refactoring.
- 10 required compilations.
- 400 ms dongle cooldown.
- FIFO scheduling.

## Features

- Multithreaded simulation using POSIX threads.
- FIFO and EDF scheduling policies.
- Shared dongle management.
- Configurable dongle cooldown.
- Coder burnout monitoring.
- Thread-safe logging.
- Argument validation.
- Resource cleanup and thread joining.

## Blocking cases handled

### Deadlock prevention

The implementation uses controlled dongle acquisition and consistent locking order to prevent circular waiting.

The locking strategy helps prevent the Coffman circular-wait condition, one of the necessary conditions for deadlock.

### Starvation and scheduling

The scheduler supports FIFO and EDF policies to determine the order in which coder requests are considered.

Requests are managed centrally to coordinate access to shared dongles.

### Cooldown handling

After a dongle is released, it cannot be reused until its configured cooldown period has elapsed.

The scheduler considers the remaining cooldown when deciding when to process pending requests.

### Precise burnout detection

A monitoring thread periodically checks coder status and detects when a coder exceeds the allowed time without starting another compilation.

### Log serialization

Shared logging is protected by a mutex to prevent multiple threads from writing interleaved messages.

### Single-coder case

When only one coder exists, the left and right dongle pointers refer to the same dongle.

The implementation handles this special case separately to avoid acquiring the same mutex twice or incorrectly allowing compilation with only one dongle.

## Thread synchronization mechanisms

The project uses POSIX threading primitives to coordinate concurrent execution and protect shared resources.

### pthread_mutex_t

Mutexes provide mutual exclusion when accessing shared data.

They are used to protect:
- Scheduler request queue.
- Dongle availability and release timestamps.
- Coder state.
- Shared logging.
- Other shared simulation data.

For example, the scheduler mutex ensures that multiple coder threads cannot modify the request queue simultaneously.

### pthread_cond_t

Condition variables allow threads to wait for specific events without continuously polling shared data.

They are used for communication between:
- Coder threads and the scheduler.
- The scheduler and threads submitting requests.
- Threads waiting for resources or scheduling decisions.

A thread waiting on a condition variable releases the associated mutex while waiting and reacquires it when awakened.

### Race condition prevention

Shared resources are accessed under their corresponding mutexes.

For example:
- Dongle state is protected during acquisition and release.
- Scheduler requests are protected during insertion and extraction.
- Coder state is synchronized when updated and inspected.
- Log messages are serialized.

### Monitor communication

The monitor checks coder status using synchronized shared state.

The simulation shutdown process signals the relevant condition variables so waiting threads can wake up and terminate safely.

## Technical choices

- **Language:** C
- **Concurrency:** POSIX Threads (pthreads)
- **Synchronization:** Mutexes and condition variables
- **Scheduling:** FIFO and EDF
- **Time measurement:** `clock_gettime()` with `CLOCK_MONOTONIC`
- **Build system:** Makefile

## Resources

### Documentation and references

- [POSIX Threads Documentation](https://man7.org/linux/man-pages/man7/pthreads.7.html)
- [pthread_mutex_lock](https://man7.org/linux/man-pages/man3/pthread_mutex_lock.3p.html)
- [pthread_cond_wait](https://man7.org/linux/man-pages/man3/pthread_cond_wait.3p.html)
- [clock_gettime](https://man7.org/linux/man-pages/man3/clock_gettime.3.html)
- [Operating Systems: Three Easy Pieces](https://pages.cs.wisc.edu/~remzi/OSTEP/)
- https://www.cs.cornell.edu/courses/cs3410/2024fa/notes/threads.html
- https://www.youtube.com/watch?v=x5iUeLhhDAA
- Unix threads in C playlist - CodeVault
- https://pages.cs.wisc.edu/~remzi/OSTEP/threads-intro.pdf
- https://apoorvasn.medium.com/solving-the-dining-philosophers-problem-with-mutex-locks-and-c-programming-cee5ac8d35e7
- https://www.geeksforgeeks.org/c/c-program-to-implement-min-heap/
- https://man7.org/linux/man-pages/man3/pthread_cond_wait.3.html?utm_source=chatgpt.com

### AI Usage

AI tools, including ChatGPT, were used as supplementary learning and development resources.

They assisted with:
- Explaining concurrency concepts, mutexes, condition variables, and thread synchronization.
- Understanding FIFO and EDF scheduling.
- Debugging assistance and interpreting compiler, GDB, and Norminette errors.
- Reviewing specific implementation details and discussing potential edge cases.
- Structuring and preparing project documentation.

The implementation, testing, debugging, and final technical decisions were carried out by the student.
