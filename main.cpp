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

int main() {
    // Create a real dummy file for disk I/O
    system("echo 'Hello from real file' > /Users/muhammadoumar/dummy.txt");

    // Process 0: CPU 5, DISK read, CPU 3
    vector<Burst> bursts0 = {
        {true, 5, IOType::NONE, ""},
        {false, 0, IOType::DISK, "/Users/muhammadoumar/dummy.txt"},
        {true, 3, IOType::NONE, ""}
    };

    // Process 1: CPU 4, DISK read (instead of NETWORK), CPU 2,
    //           short CPU (instead of TERMINAL), CPU 1
    vector<Burst> bursts1 = {
        {true, 4, IOType::NONE, ""},
        {false, 0, IOType::DISK, "/Users/muhammadoumar/dummy.txt"},  // real disk I/O
        {true, 2, IOType::NONE, ""},
        {true, 1, IOType::NONE, ""},   // short CPU burst instead of terminal I/O
        {true, 1, IOType::NONE, ""}
    };

    // Process 2: pure CPU (no I/O)
    vector<Burst> bursts2 = {
        {true, 2, IOType::NONE, ""}
    };

    // Process 3: CPU 8, DISK read, CPU 2, DISK read (instead of NETWORK), CPU 1
    vector<Burst> bursts3 = {
        {true, 8, IOType::NONE, ""},
        {false, 0, IOType::DISK, "/Users/muhammadoumar/dummy.txt"},
        {true, 2, IOType::NONE, ""},
        {false, 0, IOType::DISK, "/Users/muhammadoumar/dummy.txt"},  // real disk I/O
        {true, 1, IOType::NONE, ""}
    };

    // Process 4: CPU 3, short CPU (instead of TERMINAL), CPU 4
    vector<Burst> bursts4 = {
        {true, 3, IOType::NONE, ""},
        {true, 1, IOType::NONE, ""},   // short CPU burst instead of terminal I/O
        {true, 4, IOType::NONE, ""}
    };

    vector<Process> processes_fcfs;
    processes_fcfs.push_back(Process(0, 0, bursts0));
    processes_fcfs.push_back(Process(1, 1, bursts1));
    processes_fcfs.push_back(Process(2, 2, bursts2));
    processes_fcfs.push_back(Process(3, 3, bursts3));
    processes_fcfs.push_back(Process(4, 5, bursts4));

    vector<Process> processes_sjf = processes_fcfs;

    Scheduler::fcfs(processes_fcfs);
    printResults(processes_fcfs, "FCFS");

    // Reset for SJF
    for (auto& p : processes_sjf) {
        p.state = ProcState::READY;
        p.current_burst_index = 0;
        p.remaining_time = p.bursts.empty() ? 0 : p.bursts[0].duration;
        p.first_response_time = -1;
        p.completion_time = -1;
        p.total_waiting_time = 0;
        p.last_start_time = -1;
        p.blocked_fd = -1;
    }
    Scheduler::sjf(processes_sjf);
    printResults(processes_sjf, "SJF (non-preemptive)");

    return 0;
}