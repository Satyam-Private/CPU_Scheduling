#include "scheduler.h"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void requireNear(double actual, double expected, const std::string& message) {
    require(std::fabs(actual - expected) < 1e-9, message);
}

void testFcfsAndIdleTime() {
    const std::vector<cpu::Process> processes = {
        {"P1", 2, 3, 1}, {"P2", 3, 2, 2}};
    const auto result = cpu::Scheduler::run(processes, cpu::Algorithm::FCFS);

    require(result.timeline.size() == 3, "FCFS should include idle time and both jobs.");
    require(result.timeline[0].processId == "IDLE", "CPU should be idle before arrival.");
    require(result.processes[0].completionTime == 5, "P1 completion time is incorrect.");
    require(result.processes[1].completionTime == 7, "P2 completion time is incorrect.");
    require(result.processes[1].waitingTime == 2, "P2 waiting time is incorrect.");
    requireNear(result.averageTurnaroundTime, 3.5, "FCFS average turnaround is incorrect.");
}

void testPreemptiveScheduling() {
    const std::vector<cpu::Process> processes = {
        {"P1", 0, 8, 2}, {"P2", 1, 4, 1}};
    const auto result = cpu::Scheduler::run(processes, cpu::Algorithm::SRTF);

    require(result.processes[0].completionTime == 12, "SRTF P1 completion is incorrect.");
    require(result.processes[1].completionTime == 5, "SRTF P2 completion is incorrect.");
    require(result.processes[1].responseTime == 0, "SRTF response time is incorrect.");
    require(result.timeline.size() == 3, "SRTF should show its preemption.");
}

void testNonPreemptiveSelection() {
    const std::vector<cpu::Process> processes = {
        {"P1", 0, 6, 1}, {"P2", 0, 2, 3}, {"P3", 0, 1, 2}};
    const auto sjf = cpu::Scheduler::run(processes, cpu::Algorithm::SJF);
    const auto priority =
        cpu::Scheduler::run(processes, cpu::Algorithm::PriorityNonPreemptive);

    require(sjf.timeline[0].processId == "P3" &&
                sjf.timeline[1].processId == "P2",
            "SJF should choose the shortest available bursts.");
    require(priority.timeline[0].processId == "P1" &&
                priority.timeline[1].processId == "P3",
            "Priority scheduling should prefer the smallest priority value.");
}

void testPriorityAndRoundRobin() {
    const std::vector<cpu::Process> processes = {
        {"P1", 0, 5, 2}, {"P2", 1, 2, 1}};
    const auto priority =
        cpu::Scheduler::run(processes, cpu::Algorithm::PriorityPreemptive);
    require(priority.processes[1].completionTime == 3,
            "Higher-priority process should preempt.");

    const auto roundRobin =
        cpu::Scheduler::run(processes, cpu::Algorithm::RoundRobin, 2);
    require(roundRobin.processes[1].completionTime == 4,
            "Round Robin completion time is incorrect.");
    require(roundRobin.processes[0].completionTime == 7,
            "Round Robin re-queue behavior is incorrect.");
}

void testInvalidInput() {
    bool threw = false;
    try {
        cpu::Scheduler::run({{"P1", 0, 0, 1}}, cpu::Algorithm::FCFS);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    require(threw, "Zero burst time must be rejected.");
}

} // namespace

int main() {
    try {
        testFcfsAndIdleTime();
        testPreemptiveScheduling();
        testNonPreemptiveSelection();
        testPriorityAndRoundRobin();
        testInvalidInput();
    } catch (const std::exception& error) {
        std::cerr << "Test failure: " << error.what() << "\n";
        return 1;
    }
    std::cout << "All scheduler tests passed.\n";
    return 0;
}
