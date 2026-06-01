#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "Process.h"
#include <vector>

class Scheduler {
public:
    static void fcfs(std::vector<Process>& processes);
    static void sjf(std::vector<Process>& processes);
};

#endif