# Operating Systems – Project 3: Message-Based Interprocess Communication and Process Coordination

## Project Information

| Attribute | Details |
|---|---|
| Author | Nicklaus Bertich |
| Date Started | October 6, 2026 |
| Course | CMP SCI 4760 – Operating Systems |
| Development Environment | CLion |
| Target Environment | Linux |
| Programming Language | C++ |
| Build System | Makefile |
| Version Control | Git |

## Project Overview

This project extends the operating system simulator developed in Project 2 by introducing message-based interprocess communication (IPC) and coordinated process execution.

The system consists of a central operating system simulator (`oss`) and multiple child processes (`worker`) that communicate through a System V message queue.

Unlike the previous project, in which worker processes independently monitored the simulated system clock, this implementation requires workers to receive authorization from OSS before performing their execution logic.

OSS sequentially communicates with active worker processes, receives execution status information, advances the simulated system clock, and manages process termination.

Additional functionality includes randomized process lifetimes, dynamic clock advancement, message tracking, file-based logging, and system execution statistics.

## Project Purpose

The purpose of this project is to introduce coordinated process execution through message-based interprocess communication (IPC).

Building upon the simulated system clock and process management infrastructure established in previous projects, this project utilizes message queues and the `msgsnd()` and `msgrcv()` system calls to facilitate bidirectional communication between the operating system simulator and its child processes.

Additionally, the project demonstrates sequential process coordination, controlled access to shared memory, randomized process lifetimes, and dynamic simulated clock advancement based on the number of active processes.

System logging and execution statistics are incorporated to monitor process activity, track message exchanges, and evaluate system behavior. These mechanisms establish the foundation for more advanced CPU scheduling algorithms.

## Key Features

- Bidirectional interprocess communication using System V message queues.
- Sequential coordination of active worker processes.
- Centralized simulated system clock maintained in shared memory.
- Dynamic clock advancement based on the number of active processes.
- Randomized worker execution lifetimes.
- Process management using Process Control Blocks (PCBs).
- Per-process message tracking.
- Configurable concurrent process execution limits.
- Configurable process launch intervals.
- Periodic process table reporting.
- File-based system logging.
- Process execution and communication statistics.
- Signal-based termination and resource cleanup.
- Automated compilation of multiple executables using a Makefile.

## System Architecture

The project consists of two primary executables, a shared memory segment, and a System V message queue.

### OSS – Parent Process

The `oss` executable acts as the central operating system simulator and is responsible for:

- Parsing command-line arguments.
- Allocating and initializing shared memory.
- Creating and managing the message queue.
- Maintaining the simulated system clock.
- Generating randomized worker execution durations.
- Creating and launching worker processes.
- Enforcing concurrent process limits and minimum launch intervals.
- Maintaining the process table.
- Sequentially selecting worker processes for execution.
- Sending execution messages to workers.
- Receiving worker execution and termination responses.
- Updating process metadata and message counters.
- Reclaiming terminated process table entries.
- Recording system activity to a configurable log file.
- Reporting final execution statistics.
- Terminating active processes and releasing IPC resources during shutdown.

### Worker – Child Process

The `worker` executable represents an individual process operating within the simulated environment.

Each worker process is responsible for:

- Receiving its assigned execution duration from OSS.
- Attaching to the shared memory segment.
- Accessing the message queue.
- Calculating its target termination time.
- Waiting for an execution message from OSS.
- Reading the simulated system clock when instructed.
- Determining whether its assigned execution lifetime has expired.
- Returning execution status information to OSS.
- Reporting received message counts.
- Terminating when its execution lifetime expires.

Unlike Project 2, worker processes no longer continuously poll the simulated system clock. Instead, execution is coordinated through messages received from OSS.

### Message Queue – Interprocess Communication

A System V message queue facilitates communication between OSS and its worker processes.

The message queue allows OSS to control when individual worker processes perform their execution logic and receive information regarding their current execution status.

| System Call | Purpose |
|---|---|
| `msgget()` | Creates or accesses a message queue |
| `msgsnd()` | Sends a message to the message queue |
| `msgrcv()` | Receives a message from the message queue |
| `msgctl()` | Performs message queue control and removal operations |

The communication sequence follows a request-response model:

1. OSS selects an active worker process.
2. OSS sends an execution message to the selected worker.
3. The worker receives the message and examines the simulated system clock.
4. The worker determines whether its execution lifetime has expired.
5. The worker sends its execution status back to OSS.
6. OSS processes the response and updates the process table if necessary.
7. OSS continues to the next eligible worker process.

This sequential communication model reduces the potential for concurrent access conflicts involving the simulated system clock and provides the infrastructure necessary for implementing CPU scheduling algorithms.

### Shared Memory – Simulated System Clock

The simulated system clock remains accessible to OSS and all active worker processes through shared memory.

| Component | Description |
|---|---|
| Seconds | Number of elapsed simulated seconds |
| Nanoseconds | Fractional component of simulated time |

OSS maintains exclusive responsibility for advancing the clock, while worker processes examine its value during coordinated execution.

Unlike the fixed clock increment implemented in Project 2, this project introduces dynamic clock advancement based on the number of active worker processes.

The clock increment is calculated as:

```
Clock Increment = 250,000,000 ns / Number of Active Processes
```

| Active Processes | Clock Increment |
|---|---|
| 1 | 250 ms |
| 2 | 125 ms |
| 4 | 62.5 ms |
| 5 | 50 ms |
| 10 | 25 ms |
| 20 | 12.5 ms |

This approach adjusts the amount of simulated time advanced during each execution cycle according to the current number of active processes.

### Process Control Blocks (PCBs)

OSS maintains a process table containing up to 20 Process Control Blocks.

Each PCB represents an individual process within the simulated operating system and tracks information such as:

| Field | Description |
|---|---|
| Occupied | Indicates whether the process table entry is in use |
| PID | Process identifier |
| Start Seconds | Simulated seconds at process creation |
| Start Nanoseconds | Simulated nanoseconds at process creation |
| Ending Time Seconds | Estimated termination time in seconds |
| Ending Time Nanoseconds | Estimated termination time in nanoseconds |
| Messages Sent | Number of messages sent to the worker by OSS |

The addition of message tracking allows OSS to maintain communication statistics for individual worker processes.

Process table entries are reclaimed and reused following worker termination.

### Randomized Process Lifetimes

Worker execution durations are generated using the configurable upper time limit provided through the `-t` command-line argument.

Rather than assigning identical execution durations to every worker, OSS generates randomized durations within the specified range.

For example, specifying:

```
-t 4.3
```

Establishes a randomized execution duration between 1 and 4.3 simulated seconds.

The `determineEndingTime()` function incorporates random number generation to introduce variation between worker execution lifetimes and produce more representative simulation behavior.

### System Logging

OSS records system activity to both standard output and a configurable log file.

Logged information includes:

- Process creation events.
- Process table contents.
- Messages sent to worker processes.
- Messages received from worker processes.
- Worker process identifiers.
- Simulated timestamps.
- Process termination events.
- Final execution statistics.

Worker output remains separate from the OSS log file.

This logging mechanism provides a record of system behavior and allows process interactions to be analyzed following execution.

## Operating System Concepts

| Concept | Application |
|---|---|
| Process Creation | Creating child processes using `fork()` |
| Process Execution | Launching worker executables using `exec()` |
| Interprocess Communication | Facilitating communication through shared memory and message queues |
| Message Passing | Exchanging execution and status messages between processes |
| Process Synchronization | Coordinating worker execution through blocking message reception |
| Process Control Blocks | Maintaining process metadata and communication statistics |
| Sequential Process Coordination | Alternating execution opportunities among active processes |
| Simulated Time | Dynamically advancing a centralized system clock |
| Randomized Execution | Generating variable worker execution lifetimes |
| Signal Handling | Responding to interrupts and execution timeouts |
| Resource Management | Allocating and releasing shared memory and message queues |
| System Logging | Recording execution events and process interactions |
| Execution Statistics | Tracking process creation and message exchanges |

## Compilation

Compile the project by executing the following command from the project directory:

```
make
```

The Makefile generates the following executables:

- `oss` – Central operating system simulator.
- `worker` – Child process executable.

To remove generated executables and object files:

```
make clean
```

## Execution

### Command-Line Syntax

```
./oss [-h] [-n proc] [-s simul] [-t timelimit] [-i interval] [-f logfile]
```

### Command-Line Arguments

| Argument | Description |
|---|---|
| `-h` | Displays the help message |
| `-n` | Total number of worker processes to launch |
| `-s` | Maximum number of simultaneously executing worker processes |
| `-t` | Upper bound for randomized worker execution durations, in simulated seconds |
| `-i` | Minimum simulated time between process launches, in seconds |
| `-f` | Specifies the system log file |

### Example Execution

```
./oss -n 3 -s 2 -t 4.3 -i 0.6 -f log.txt
```

This configuration instructs OSS to:

- Launch a total of three worker processes.
- Allow no more than two worker processes to execute simultaneously.
- Generate randomized worker execution durations between 1 and 4.3 simulated seconds.
- Enforce a minimum simulated interval of 0.6 seconds between process launches.
- Coordinate worker execution through message-based communication.
- Record system activity in `log.txt`.
- Continue execution until all worker processes have terminated.

## Project Challenges and Solutions

### Process Table Management and Segmentation Faults

**Challenge**

During process termination, the OSS process identifier was incorrectly passed to the function responsible for locating and updating a terminated worker's Process Control Block.

The function iterated through the process table searching for a matching worker PID. Because the supplied PID belonged to OSS rather than a worker process, no matching entry existed.

The search eventually exceeded the boundaries of the process table, resulting in a segmentation fault (`SIGSEGV`).

Repeated abnormal termination also required manual cleanup of residual shared memory segments during development and testing.

**Root Cause**

An incorrect function argument caused the process table lookup to search for a process identifier that was not present within the table.

**Solution**

The issue was traced to the PID supplied to the process table management function. Correcting the function argument allowed the terminated worker's PCB to be located and updated appropriately.

This experience reinforced the importance of:

- Validating function arguments.
- Distinguishing parent and child process identifiers.
- Enforcing array boundary conditions.
- Implementing safe process table searches.
- Maintaining reliable IPC resource cleanup during abnormal termination.

### Randomized Process Execution Durations

**Challenge**

The initial random number generation implementation produced different values between separate executions of the application but assigned identical execution durations to workers within the same execution.

This limited the variability of the simulation and did not produce the intended distribution of worker execution lifetimes.

**Solution**

An alternative random number generation approach was incorporated into the `determineEndingTime()` function.

The revised implementation improved variation between individual worker execution durations and provided more representative simulation behavior.

## Testing and Validation

The following areas provide the basis for validating system functionality:

- Correct parsing of command-line arguments.
- Successful shared memory allocation and initialization.
- Successful message queue creation.
- Bidirectional communication between OSS and worker processes.
- Sequential coordination of active worker processes.
- Enforcement of concurrent process limits.
- Enforcement of minimum process launch intervals.
- Randomized worker execution durations.
- Dynamic simulated clock advancement.
- Accurate per-process message tracking.
- Correct process table updates following worker termination.
- Reuse of available process table entries.
- System log generation.
- Final execution statistics.
- Signal-based termination.
- Shared memory and message queue cleanup.

### IPC Resource Inspection

Linux provides utilities for inspecting and managing System V IPC resources.

To inspect existing shared memory segments:

```
ipcs -m
```

To inspect existing message queues:

```
ipcs -q
```

To manually remove a shared memory segment if necessary:

```
ipcrm -m <shmid>
```

To manually remove a message queue if necessary:

```
ipcrm -q <msqid>
```

These utilities are particularly useful when troubleshooting abnormal program termination or residual IPC resource allocations.

## Generative AI Disclosure

**Generative AI Used:** ChatGPT and Google Gemini

Generative AI was utilized during the original development of this project as a technical reference for random number generation in C++.

### Prompts

| Tool | Prompt |
|---|---|
| ChatGPT | I just need a simple random number generator where I can set the parameters. |
| Google Gemini | c++ random number in range |

### Summary

ChatGPT was initially consulted to review simple C++ random number generation techniques with configurable parameters. Several short code snippets were provided, from which an initial implementation was selected.

Although the initial implementation generated different values between separate application executions, it produced identical execution durations for worker processes within the same execution.

A subsequent Google search returned additional code examples through Google Gemini. An alternative approach was incorporated into the `determineEndingTime()` function, improving the variability of worker execution durations.

Generative AI assistance was limited to random number generation techniques. The process table segmentation fault was independently investigated and traced to an incorrect process identifier being passed to the process table management function.

## Academic Context

This project was developed as part of CMP SCI 4760 – Operating Systems.

It is the third project in a progressive series of operating system implementations designed to establish practical experience with Linux system calls, process management, interprocess communication, scheduling, and resource management.

Building upon the simulated system clock, shared memory, and process management infrastructure introduced in Project 2, this project establishes message-based process coordination and controlled execution.

These mechanisms provide the foundation for implementing CPU scheduling algorithms and more advanced process management techniques in subsequent projects.
