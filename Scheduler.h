#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "Process.h"
#include <vector>
#include <string>

class Scheduler {
public:
    // Existing algorithms
    static void fcfs(std::vector<Process>& processes);
    static void sjf(std::vector<Process>& processes);

    // New algorithms
    static void srtf(std::vector<Process>& processes);                     // Shortest Remaining Time First (preemptive)
    static void priority_preemptive(std::vector<Process>& processes);     // Priority Scheduling (preemptive, lower number = higher priority)
    static void round_robin(std::vector<Process>& processes, int quantum); // Round Robin with given time quantum
    static void multilevel_queue(std::vector<Process>& processes, int quantum_rr); // Multilevel Queue (Q0: RR, Q1: FCFS, strict priority)
};

#endif // SCHEDULER_H