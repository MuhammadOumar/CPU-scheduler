#include "Scheduler.h"
#include <iostream>
#include <iomanip>
#include <vector>
#include <unistd.h>

using namespace std;

void printResults(const vector<Process>& processes, const string& algoName) {
    cout << "\n===== " << algoName << " Results =====\n";
    cout << setw(5) << "PID" << setw(12) << "Arrival" << setw(12) << "Completion"
         << setw(12) << "Turnaround" << setw(12) << "Waiting" << setw(12) << "Response" << "\n";
    double total_tat = 0, total_wt = 0, total_rt = 0;
    int completed = 0;
    for (const auto& p : processes) {
        if (p.completion_time == -1) continue;
        int tat = p.completion_time - p.arrival_time;
        int wt = p.total_waiting_time;
        int rt = p.first_response_time - p.arrival_time;
        cout << setw(5) << p.pid << setw(12) << p.arrival_time << setw(12) << p.completion_time
             << setw(12) << tat << setw(12) << wt << setw(12) << rt << "\n";
        total_tat += tat;
        total_wt += wt;
        total_rt += rt;
        completed++;
    }
    if (completed > 0) {
        cout << "\nAverage Turnaround Time: " << total_tat / completed << "\n";
        cout << "Average Waiting Time: " << total_wt / completed << "\n";
        cout << "Average Response Time: " << total_rt / completed << "\n";
    } else {
        cout << "No process completed.\n";
    }
}

void resetProcesses(vector<Process>& processes) {
    for (auto& p : processes) {
        p.state = ProcState::READY;
        p.current_burst_index = 0;
        p.remaining_time = p.bursts.empty() ? 0 : p.bursts[0].duration;
        p.first_response_time = -1;
        p.completion_time = -1;
        p.total_waiting_time = 0;
        p.last_start_time = -1;
        p.blocked_fd = -1;
    }
}

int main() {
    system("echo 'Hello from real file' > /Users/muhammadoumar/dummy.txt");

    // Small CPU bursts (duration 1 or 2) for fast simulation
    vector<Burst> bursts0 = {
        {true, 1, IOType::NONE, ""},
        {false, 0, IOType::DISK, "/Users/muhammadoumar/dummy.txt"},
        {true, 1, IOType::NONE, ""}
    };
    vector<Burst> bursts1 = {
        {true, 1, IOType::NONE, ""},
        {false, 0, IOType::DISK, "/Users/muhammadoumar/dummy.txt"},
        {true, 1, IOType::NONE, ""},
        {true, 1, IOType::NONE, ""}
    };
    vector<Burst> bursts2 = {
        {true, 2, IOType::NONE, ""}
    };
    vector<Burst> bursts3 = {
        {true, 2, IOType::NONE, ""},
        {false, 0, IOType::DISK, "/Users/muhammadoumar/dummy.txt"},
        {true, 1, IOType::NONE, ""},
        {false, 0, IOType::DISK, "/Users/muhammadoumar/dummy.txt"},
        {true, 1, IOType::NONE, ""}
    };
    vector<Burst> bursts4 = {
        {true, 1, IOType::NONE, ""},
        {true, 1, IOType::NONE, ""},
        {true, 1, IOType::NONE, ""}
    };

    vector<Process> base;
    base.emplace_back(0, 0, bursts0, 2);
    base.emplace_back(1, 1, bursts1, 3);
    base.emplace_back(2, 2, bursts2, 1);
    base.emplace_back(3, 3, bursts3, 4);
    base.emplace_back(4, 5, bursts4, 2);

    // FCFS
    vector<Process> p_fcfs = base;
    Scheduler::fcfs(p_fcfs);
    printResults(p_fcfs, "FCFS");

    // SJF
    vector<Process> p_sjf = base;
    resetProcesses(p_sjf);
    Scheduler::sjf(p_sjf);
    printResults(p_sjf, "SJF");

    // SRTF
    vector<Process> p_srtf = base;
    resetProcesses(p_srtf);
    Scheduler::srtf(p_srtf);
    printResults(p_srtf, "SRTF");

    // Priority Preemptive
    vector<Process> p_prio = base;
    resetProcesses(p_prio);
    Scheduler::priority_preemptive(p_prio);
    printResults(p_prio, "Priority Preemptive");

    // Round Robin (quantum = 2)
    vector<Process> p_rr = base;
    resetProcesses(p_rr);
    Scheduler::round_robin(p_rr, 2);
    printResults(p_rr, "Round Robin (q=2)");

    // Multilevel Queue (RR q=2 for Q0, FCFS for Q1)
    vector<Process> p_mlq = base;
    resetProcesses(p_mlq);
    Scheduler::multilevel_queue(p_mlq, 2);
    printResults(p_mlq, "Multilevel Queue (RR+CFS)");

    return 0;
}