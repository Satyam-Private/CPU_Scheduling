# CPU Process Scheduling Simulator

A C++17 command-line simulator for comparing common CPU scheduling algorithms.

## Features

- FCFS and non-preemptive SJF
- Preemptive SRTF
- Non-preemptive and preemptive priority scheduling
- Round Robin with a configurable time quantum
- Gantt timeline, completion/turnaround/waiting/response times, and averages
- Comparison mode for average waiting and turnaround times across all algorithms

Lower numeric values represent higher priority. Ties are resolved by arrival time,
then by the order in which processes were entered. Process burst times must be
positive; arrival times may be zero or greater.

## Build and run

From the project directory:

```powershell
cmake -S . -B build
cmake --build build
.\build\cpu_scheduler.exe
```

The program prompts for process arrival, burst, and priority values, then asks
which algorithm to run. Comparison mode also asks for a Round Robin quantum.

## Tests

```powershell
ctest --test-dir build --output-on-failure
```
