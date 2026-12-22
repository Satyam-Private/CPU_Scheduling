#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace cpu {

enum class Algorithm {
    FCFS,
    SJF,
    SRTF,
    PriorityNonPreemptive,
    PriorityPreemptive,
    RoundRobin
};

struct Process {
    std::string id;
    std::int64_t arrivalTime;
    std::int64_t burstTime;
    int priority;
};

struct ProcessMetrics {
    Process process;
    std::int64_t completionTime;
    std::int64_t turnaroundTime;
    std::int64_t waitingTime;
    std::int64_t responseTime;
};

struct GanttSegment {
    std::string processId;
    std::int64_t startTime;
    std::int64_t endTime;
};

struct ScheduleResult {
    std::vector<ProcessMetrics> processes;
    std::vector<GanttSegment> timeline;
    double averageWaitingTime;
    double averageTurnaroundTime;
};

std::string algorithmName(Algorithm algorithm);

class Scheduler {
public:
    static ScheduleResult run(
        const std::vector<Process>& processes,
        Algorithm algorithm,
        std::int64_t quantum = 1);
};

} // namespace cpu
