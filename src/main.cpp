#include "scheduler.h"

#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

int readInt(const std::string& prompt) {
    int value;
    std::cout << prompt;
    if (!(std::cin >> value)) {
        throw std::runtime_error("Invalid input. Please enter an integer.");
    }
    return value;
}

cpu::Algorithm chooseAlgorithm() {
    std::cout << "\nScheduling algorithms:\n"
              << "  1. FCFS\n"
              << "  2. SJF (Non-preemptive)\n"
              << "  3. SRTF (Preemptive SJF)\n"
              << "  4. Priority (Non-preemptive)\n"
              << "  5. Priority (Preemptive)\n"
              << "  6. Round Robin\n"
              << "  7. Compare all algorithms\n";
    const int choice = readInt("Choose an option: ");
    switch (choice) {
    case 1: return cpu::Algorithm::FCFS;
    case 2: return cpu::Algorithm::SJF;
    case 3: return cpu::Algorithm::SRTF;
    case 4: return cpu::Algorithm::PriorityNonPreemptive;
    case 5: return cpu::Algorithm::PriorityPreemptive;
    case 6: return cpu::Algorithm::RoundRobin;
    case 7: return static_cast<cpu::Algorithm>(7);
    default: throw std::runtime_error("Choose a number from 1 to 7.");
    }
}

void printResult(const cpu::ScheduleResult& result, const std::string& title) {
    std::cout << "\n" << title << "\n";
    std::cout << "Gantt chart:\n";
    for (const auto& segment : result.timeline) {
        std::cout << "[" << segment.startTime << "] "
                  << segment.processId << " [" << segment.endTime << "]";
        if (&segment != &result.timeline.back()) {
            std::cout << " -> ";
        }
    }
    std::cout << "\n\n"
              << std::left << std::setw(10) << "Process"
              << std::right << std::setw(10) << "Arrival"
              << std::setw(10) << "Burst"
              << std::setw(10) << "Priority"
              << std::setw(12) << "Complete"
              << std::setw(12) << "Turnaround"
              << std::setw(10) << "Waiting"
              << std::setw(10) << "Response" << "\n";
    for (const auto& metrics : result.processes) {
        std::cout << std::left << std::setw(10) << metrics.process.id
                  << std::right << std::setw(10) << metrics.process.arrivalTime
                  << std::setw(10) << metrics.process.burstTime
                  << std::setw(10) << metrics.process.priority
                  << std::setw(12) << metrics.completionTime
                  << std::setw(12) << metrics.turnaroundTime
                  << std::setw(10) << metrics.waitingTime
                  << std::setw(10) << metrics.responseTime << "\n";
    }
    std::cout << std::fixed << std::setprecision(2)
              << "Average waiting time: " << result.averageWaitingTime << "\n"
              << "Average turnaround time: " << result.averageTurnaroundTime << "\n";
}

} // namespace

int main() {
    try {
        std::cout << "CPU Process Scheduling Simulator\n"
                  << "Priority convention: a smaller number means higher priority.\n\n";
        const int processCount = readInt("Number of processes: ");
        if (processCount <= 0) {
            throw std::runtime_error("The number of processes must be positive.");
        }

        std::vector<cpu::Process> processes;
        processes.reserve(static_cast<std::size_t>(processCount));
        for (int i = 0; i < processCount; ++i) {
            std::cout << "\nProcess P" << i + 1 << "\n";
            const int arrival = readInt("  Arrival time: ");
            const int burst = readInt("  Burst time: ");
            const int priority = readInt("  Priority: ");
            processes.push_back(
                {"P" + std::to_string(i + 1), arrival, burst, priority});
        }

        const auto selected = chooseAlgorithm();
        std::int64_t quantum = 1;
        if (selected == cpu::Algorithm::RoundRobin ||
            static_cast<int>(selected) == 7) {
            quantum = readInt("Round Robin time quantum: ");
            if (quantum <= 0) {
                throw std::runtime_error("The time quantum must be positive.");
            }
        }

        if (static_cast<int>(selected) == 7) {
            const cpu::Algorithm algorithms[] = {
                cpu::Algorithm::FCFS,
                cpu::Algorithm::SJF,
                cpu::Algorithm::SRTF,
                cpu::Algorithm::PriorityNonPreemptive,
                cpu::Algorithm::PriorityPreemptive,
                cpu::Algorithm::RoundRobin};
            std::cout << "\nAlgorithm comparison (average times)\n"
                      << std::left << std::setw(30) << "Algorithm"
                      << std::right << std::setw(18) << "Avg waiting"
                      << std::setw(22) << "Avg turnaround" << "\n";
            for (const auto algorithm : algorithms) {
                const auto result = cpu::Scheduler::run(processes, algorithm, quantum);
                std::cout << std::left << std::setw(30) << cpu::algorithmName(algorithm)
                          << std::right << std::setw(18) << std::fixed
                          << std::setprecision(2) << result.averageWaitingTime
                          << std::setw(22) << result.averageTurnaroundTime << "\n";
            }
        } else {
            const auto result = cpu::Scheduler::run(processes, selected, quantum);
            printResult(result, cpu::algorithmName(selected));
        }
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";
        return 1;
    }
    return 0;
}
