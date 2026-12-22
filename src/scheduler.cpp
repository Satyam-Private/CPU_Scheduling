#include "scheduler.h"

#include <algorithm>
#include <queue>
#include <stdexcept>
#include <unordered_set>

namespace cpu {
namespace {

struct RuntimeProcess {
    std::int64_t remaining;
    std::int64_t firstStart = -1;
    std::int64_t completion = -1;
};

bool isPreemptive(Algorithm algorithm) {
    return algorithm == Algorithm::SRTF ||
           algorithm == Algorithm::PriorityPreemptive;
}

void appendSegment(
    std::vector<GanttSegment>& timeline,
    const std::string& processId,
    std::int64_t start,
    std::int64_t end) {
    if (start == end) {
        return;
    }
    if (!timeline.empty() &&
        timeline.back().processId == processId &&
        timeline.back().endTime == start) {
        timeline.back().endTime = end;
        return;
    }
    timeline.push_back({processId, start, end});
}

} // namespace

std::string algorithmName(Algorithm algorithm) {
    switch (algorithm) {
    case Algorithm::FCFS: return "FCFS";
    case Algorithm::SJF: return "SJF (Non-preemptive)";
    case Algorithm::SRTF: return "SRTF";
    case Algorithm::PriorityNonPreemptive: return "Priority (Non-preemptive)";
    case Algorithm::PriorityPreemptive: return "Priority (Preemptive)";
    case Algorithm::RoundRobin: return "Round Robin";
    }
    throw std::invalid_argument("Unknown scheduling algorithm.");
}

ScheduleResult Scheduler::run(
    const std::vector<Process>& processes,
    Algorithm algorithm,
    std::int64_t quantum) {
    if (processes.empty()) {
        throw std::invalid_argument("At least one process is required.");
    }
    if (algorithm == Algorithm::RoundRobin && quantum <= 0) {
        throw std::invalid_argument("The Round Robin quantum must be positive.");
    }

    std::unordered_set<std::string> ids;
    for (const auto& process : processes) {
        if (process.id.empty() || !ids.insert(process.id).second) {
            throw std::invalid_argument("Process IDs must be non-empty and unique.");
        }
        if (process.arrivalTime < 0 || process.burstTime <= 0) {
            throw std::invalid_argument(
                "Arrival times must be non-negative and burst times must be positive.");
        }
    }

    std::vector<RuntimeProcess> runtime;
    runtime.reserve(processes.size());
    for (const auto& process : processes) {
        runtime.push_back({process.burstTime});
    }

    std::vector<GanttSegment> timeline;
    std::int64_t time = 0;
    std::size_t completed = 0;

    if (algorithm == Algorithm::RoundRobin) {
        std::vector<std::size_t> arrivalOrder(processes.size());
        for (std::size_t i = 0; i < processes.size(); ++i) {
            arrivalOrder[i] = i;
        }
        std::sort(arrivalOrder.begin(), arrivalOrder.end(),
                  [&processes](std::size_t left, std::size_t right) {
                      if (processes[left].arrivalTime != processes[right].arrivalTime) {
                          return processes[left].arrivalTime < processes[right].arrivalTime;
                      }
                      return left < right;
                  });

        std::queue<std::size_t> ready;
        std::size_t nextArrival = 0;
        while (completed < processes.size()) {
            while (nextArrival < arrivalOrder.size() &&
                   processes[arrivalOrder[nextArrival]].arrivalTime <= time) {
                ready.push(arrivalOrder[nextArrival++]);
            }
            if (ready.empty()) {
                const auto nextTime = processes[arrivalOrder[nextArrival]].arrivalTime;
                appendSegment(timeline, "IDLE", time, nextTime);
                time = nextTime;
                continue;
            }

            const auto index = ready.front();
            ready.pop();
            auto& current = runtime[index];
            if (current.firstStart < 0) {
                current.firstStart = time;
            }

            const auto duration = std::min(quantum, current.remaining);
            const auto endTime = time + duration;
            appendSegment(timeline, processes[index].id, time, endTime);
            time = endTime;
            current.remaining -= duration;

            while (nextArrival < arrivalOrder.size() &&
                   processes[arrivalOrder[nextArrival]].arrivalTime <= time) {
                ready.push(arrivalOrder[nextArrival++]);
            }
            if (current.remaining == 0) {
                current.completion = time;
                ++completed;
            } else {
                ready.push(index);
            }
        }
    } else {
        while (completed < processes.size()) {
            std::size_t selected = processes.size();
            for (std::size_t i = 0; i < processes.size(); ++i) {
                if (runtime[i].remaining <= 0 || processes[i].arrivalTime > time) {
                    continue;
                }
                if (selected == processes.size()) {
                    selected = i;
                    continue;
                }

                const auto& candidate = processes[i];
                const auto& incumbent = processes[selected];
                bool preferred = false;
                if (algorithm == Algorithm::FCFS) {
                    preferred = candidate.arrivalTime < incumbent.arrivalTime;
                } else if (algorithm == Algorithm::SJF) {
                    preferred = candidate.burstTime < incumbent.burstTime;
                } else if (algorithm == Algorithm::SRTF) {
                    preferred = runtime[i].remaining < runtime[selected].remaining;
                } else {
                    preferred = candidate.priority < incumbent.priority;
                }

                if (preferred ||
                    ((!preferred) &&
                     ((algorithm == Algorithm::FCFS &&
                       candidate.arrivalTime == incumbent.arrivalTime) ||
                      (algorithm == Algorithm::SJF &&
                       candidate.burstTime == incumbent.burstTime) ||
                      (algorithm == Algorithm::SRTF &&
                       runtime[i].remaining == runtime[selected].remaining) ||
                      ((algorithm == Algorithm::PriorityNonPreemptive ||
                        algorithm == Algorithm::PriorityPreemptive) &&
                       candidate.priority == incumbent.priority)) &&
                     (candidate.arrivalTime < incumbent.arrivalTime ||
                      (candidate.arrivalTime == incumbent.arrivalTime && i < selected)))) {
                    selected = i;
                }
            }

            if (selected == processes.size()) {
                std::int64_t nextArrival = -1;
                for (std::size_t i = 0; i < processes.size(); ++i) {
                    if (runtime[i].remaining > 0 &&
                        (nextArrival < 0 || processes[i].arrivalTime < nextArrival)) {
                        nextArrival = processes[i].arrivalTime;
                    }
                }
                appendSegment(timeline, "IDLE", time, nextArrival);
                time = nextArrival;
                continue;
            }

            auto& current = runtime[selected];
            if (current.firstStart < 0) {
                current.firstStart = time;
            }

            auto duration = current.remaining;
            if (isPreemptive(algorithm)) {
                std::int64_t nextArrival = -1;
                for (const auto& process : processes) {
                    if (process.arrivalTime > time &&
                        (nextArrival < 0 || process.arrivalTime < nextArrival)) {
                        nextArrival = process.arrivalTime;
                    }
                }
                if (nextArrival >= 0) {
                    duration = std::min(duration, nextArrival - time);
                }
            }

            const auto endTime = time + duration;
            appendSegment(timeline, processes[selected].id, time, endTime);
            time = endTime;
            current.remaining -= duration;
            if (current.remaining == 0) {
                current.completion = time;
                ++completed;
            }
        }
    }

    ScheduleResult result{{}, std::move(timeline), 0.0, 0.0};
    result.processes.reserve(processes.size());
    std::int64_t totalWaiting = 0;
    std::int64_t totalTurnaround = 0;
    for (std::size_t i = 0; i < processes.size(); ++i) {
        const auto turnaround = runtime[i].completion - processes[i].arrivalTime;
        const auto waiting = turnaround - processes[i].burstTime;
        const auto response = runtime[i].firstStart - processes[i].arrivalTime;
        result.processes.push_back(
            {processes[i], runtime[i].completion, turnaround, waiting, response});
        totalWaiting += waiting;
        totalTurnaround += turnaround;
    }
    result.averageWaitingTime =
        static_cast<double>(totalWaiting) / static_cast<double>(processes.size());
    result.averageTurnaroundTime =
        static_cast<double>(totalTurnaround) / static_cast<double>(processes.size());
    return result;
}

} // namespace cpu
