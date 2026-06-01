#define _GNU_SOURCE
#include "Scheduler.h"
#include "Queue.h"
#include "PriorityQueue.h"
#include <cstdio>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
#include <climits>
#include <algorithm>
#include <vector>

using namespace std;

static int current_time = 0;

// ------------------------------------------------------------------
// Real I/O operations – only DISK is fully implemented (blocking, reliable)
// NETWORK and TERMINAL are commented out to avoid hangs.
// ------------------------------------------------------------------
static bool perform_io(Process* p) {
    Burst& b = p->bursts[p->current_burst_index];
    if (b.io_type == IOType::DISK) {
        // Simple blocking file read – works immediately for a small file.
        FILE* f = fopen(b.io_param.c_str(), "r");
        if (!f) {
            perror("fopen");
            return true;   // treat error as completion
        }
        char buf[256];
        char* ret = fgets(buf, sizeof(buf), f);
        fclose(f);
        if (ret) {
            // Remove trailing newline
            buf[strcspn(buf, "\n")] = '\0';
            printf("[TIME %d] Process %d read from '%s': %s\n", current_time, p->pid,
                   b.io_param.c_str(), buf);
        } else {
            printf("[TIME %d] Process %d read from '%s': (empty)\n", current_time, p->pid,
                   b.io_param.c_str());
        }
        return true;
    }
    // ------------------------------------------------------------------
    // NETWORK and TERMINAL I/O are disabled (commented) because they
    // would block indefinitely without external services.
    // If you need them, you must implement a UDP echo server (nc -ul 12345)
    // and provide terminal input. They are left here as a placeholder.
    // ------------------------------------------------------------------
    /*
    else if (b.io_type == IOType::NETWORK) {
        static int sock = -1;
        if (sock == -1) {
            sock = socket(AF_INET, SOCK_DGRAM, 0);
            // set_nonblocking(sock);
        }
        // ... network code (would need a reply)
        // For now, we treat it as a short CPU burst to avoid hang.
        return true;
    }
    else if (b.io_type == IOType::TERMINAL) {
        printf("[TIME %d] Process %d: %s", current_time, p->pid, b.io_param.c_str());
        fflush(stdout);
        // ... terminal input (would block)
        // For now, we treat it as a short CPU burst.
        return true;
    }
    */
    // If no I/O type (or NONE), treat as immediate completion.
    return true;
}

// ------------------------------------------------------------------
// Simulated CPU burst – units = millions of iterations
// ------------------------------------------------------------------
static void do_cpu_work(Process* p, int units) {
    volatile long x = 0;
    for (long i = 0; i < units * 1000000L; ++i) x += i;
    p->remaining_time = 0;
    current_time += units;
}

// ------------------------------------------------------------------
// Step a process – returns true if process still exists (not finished)
// Handles consecutive CPU bursts and I/O bursts correctly.
// ------------------------------------------------------------------
static bool step_process(Process* p) {
    if (p->state == ProcState::FINISHED) return false;

    // CPU burst
    if (p->current_burst_is_cpu()) {
        int units = p->remaining_time;
        do_cpu_work(p, units);
        p->current_burst_index++;

        if (p->current_burst_index >= (int)p->bursts.size()) {
            p->state = ProcState::FINISHED;
            p->completion_time = current_time;
            printf("[TIME %d] Process %d FINISHED.\n", current_time, p->pid);
            return false;
        }

        // Decide next state based on next burst type
        if (p->current_burst_is_cpu()) {
            p->state = ProcState::READY;      // consecutive CPU
        } else {
            p->state = ProcState::BLOCKED_IO; // next is I/O
        }
        return true;
    }
    // I/O burst
    else {
        bool completed = perform_io(p);
        if (completed) {
            p->current_burst_index++;
            if (p->current_burst_index >= (int)p->bursts.size()) {
                p->state = ProcState::FINISHED;
                p->completion_time = current_time;
                printf("[TIME %d] Process %d FINISHED.\n", current_time, p->pid);
                return false;
            }
            // After I/O, next burst type
            if (p->current_burst_is_cpu()) {
                p->state = ProcState::READY;
            } else {
                p->state = ProcState::BLOCKED_IO; // consecutive I/O (unlikely)
            }
            return true;
        } else {
            // I/O would block – this should not happen with our blocking DISK I/O
            p->state = ProcState::BLOCKED_IO;
            return true;
        }
    }
}

// ------------------------------------------------------------------
// Helper: add newly arrived processes to ready queue (Queue version)
// ------------------------------------------------------------------
static void add_arrivals(std::vector<Process>& processes, int& idx, Queue& ready, int time) {
    while (idx < (int)processes.size() && processes[idx].arrival_time <= time) {
        Process* p = &processes[idx];
        p->state = ProcState::READY;
        p->last_start_time = time;
        ready.enqueue(p);
        idx++;
    }
}

// ------------------------------------------------------------------
// Wait for I/O – but with our blocking DISK I/O, this is never needed.
// Kept for compatibility but will not be called because no I/O blocks.
// ------------------------------------------------------------------
static void wait_for_io(std::vector<Process*>& blocked_procs, Queue& readyQueue, int) {
    // No blocking I/O in this implementation, so just move all blocked processes back.
    for (Process* p : blocked_procs) {
        p->state = ProcState::READY;
        readyQueue.enqueue(p);
    }
    blocked_procs.clear();
}

// Overload for PriorityQueue (SJF)
static void wait_for_io(std::vector<Process*>& blocked_procs, PriorityQueue& readyQueue, int) {
    for (Process* p : blocked_procs) {
        p->state = ProcState::READY;
        readyQueue.insert(p);
    }
    blocked_procs.clear();
}

// ------------------------------------------------------------------
// FCFS Scheduler
// ------------------------------------------------------------------
void Scheduler::fcfs(std::vector<Process>& processes) {
    current_time = 0;
    int idx = 0;
    Queue readyQueue;
    std::vector<Process*> blocked_procs;
    Process* current = nullptr;

    add_arrivals(processes, idx, readyQueue, current_time);

    while (idx < (int)processes.size() || !readyQueue.isEmpty() || !blocked_procs.empty() || current != nullptr) {
        // Pick new process if none running
        if (current == nullptr && !readyQueue.isEmpty()) {
            current = readyQueue.dequeue();
            if (current->first_response_time == -1)
                current->first_response_time = current_time;
            if (current->last_start_time != -1) {
                current->total_waiting_time += current_time - current->last_start_time;
                current->last_start_time = -1;
            }
            current->state = ProcState::RUNNING;
        }

        // Advance the current process
        if (current != nullptr) {
            bool still_alive = step_process(current);
            if (!still_alive) {
                current = nullptr;
            } else if (current->state == ProcState::BLOCKED_IO) {
                blocked_procs.push_back(current);
                current = nullptr;
            } else if (current->state == ProcState::READY) {
                // Process still has CPU burst – re‑enqueue
                current->last_start_time = current_time;
                readyQueue.enqueue(current);
                current = nullptr;
            }
        }

        // If nothing ready and there are blocked processes, unblock them (no real wait)
        if (current == nullptr && readyQueue.isEmpty() && !blocked_procs.empty()) {
            wait_for_io(blocked_procs, readyQueue, 0);
            continue;
        }

        // Add new arrivals
        add_arrivals(processes, idx, readyQueue, current_time);
    }
}

// ------------------------------------------------------------------
// SJF Scheduler (non‑preemptive)
// ------------------------------------------------------------------
void Scheduler::sjf(std::vector<Process>& processes) {
    current_time = 0;
    int idx = 0;
    PriorityQueue readyQueue;
    std::vector<Process*> blocked_procs;
    Process* current = nullptr;

    auto add_arrivals_sjf = [&]() {
        while (idx < (int)processes.size() && processes[idx].arrival_time <= current_time) {
            Process* p = &processes[idx];
            p->state = ProcState::READY;
            p->last_start_time = current_time;
            // Insert only if it has a CPU burst (otherwise it would be I/O, but at arrival it must be CPU)
            if (p->current_burst_is_cpu()) {
                readyQueue.insert(p);
            }
            idx++;
        }
    };
    add_arrivals_sjf();

    while (idx < (int)processes.size() || !readyQueue.isEmpty() || !blocked_procs.empty() || current != nullptr) {
        if (current == nullptr && !readyQueue.isEmpty()) {
            current = readyQueue.extractMin();
            if (current->first_response_time == -1)
                current->first_response_time = current_time;
            if (current->last_start_time != -1) {
                current->total_waiting_time += current_time - current->last_start_time;
                current->last_start_time = -1;
            }
            current->state = ProcState::RUNNING;
        }

        if (current != nullptr) {
            bool still_alive = step_process(current);
            if (!still_alive) {
                current = nullptr;
            } else if (current->state == ProcState::BLOCKED_IO) {
                blocked_procs.push_back(current);
                current = nullptr;
            } else if (current->state == ProcState::READY) {
                current->last_start_time = current_time;
                readyQueue.insert(current);
                current = nullptr;
            }
        }

        if (current == nullptr && readyQueue.isEmpty() && !blocked_procs.empty()) {
            wait_for_io(blocked_procs, readyQueue, 0);
            add_arrivals_sjf();
            continue;
        }

        add_arrivals_sjf();
    }
}