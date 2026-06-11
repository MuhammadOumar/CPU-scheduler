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
static const int LOOP_FACTOR = 100;   // 1 unit = 100 iterations (very fast)

// ------------------------------------------------------------------
// Real I/O (blocking disk read)
// ------------------------------------------------------------------
static bool perform_disk_io(Process* p) {
    Burst& b = p->bursts[p->current_burst_index];
    if (b.io_type == IOType::DISK) {
        FILE* f = fopen(b.io_param.c_str(), "r");
        if (!f) {
            perror("fopen");
            return true;
        }
        char buf[256];
        char* ret = fgets(buf, sizeof(buf), f);
        fclose(f);
        if (ret) {
            buf[strcspn(buf, "\n")] = '\0';
            printf("[TIME %d] Process %d read from '%s': %s\n", current_time, p->pid,
                   b.io_param.c_str(), buf);
        } else {
            printf("[TIME %d] Process %d read from '%s': (empty)\n", current_time, p->pid,
                   b.io_param.c_str());
        }
        return true;
    }
    return true;
}

// ------------------------------------------------------------------
// Simulated CPU work
// ------------------------------------------------------------------
static void do_cpu_work(Process* p, int units) {
    volatile long x = 0;
    for (long i = 0; i < units * LOOP_FACTOR; ++i) x += i;
    p->remaining_time -= units;
    current_time += units;
}

// ------------------------------------------------------------------
// Finish a CPU burst and move to next (or finish)
// ------------------------------------------------------------------
static bool finish_cpu_burst(Process* p) {
    p->current_burst_index++;
    if (p->current_burst_index >= (int)p->bursts.size()) {
        p->state = ProcState::FINISHED;
        p->completion_time = current_time;
        printf("[TIME %d] Process %d FINISHED.\n", current_time, p->pid);
        return false;
    }
    if (p->current_burst_is_cpu()) {
        p->remaining_time = p->bursts[p->current_burst_index].duration;
        p->state = ProcState::READY;
    } else {
        p->state = ProcState::BLOCKED_IO;
    }
    return true;
}

// ------------------------------------------------------------------
// Perform I/O and move to next (or finish)
// ------------------------------------------------------------------
static bool complete_io_burst(Process* p) {
    perform_disk_io(p);
    p->current_burst_index++;
    if (p->current_burst_index >= (int)p->bursts.size()) {
        p->state = ProcState::FINISHED;
        p->completion_time = current_time;
        printf("[TIME %d] Process %d FINISHED.\n", current_time, p->pid);
        return false;
    }
    if (p->current_burst_is_cpu()) {
        p->remaining_time = p->bursts[p->current_burst_index].duration;
        p->state = ProcState::READY;
    } else {
        p->state = ProcState::BLOCKED_IO;
    }
    return true;
}

// ------------------------------------------------------------------
// FCFS (non‑preemptive)
// ------------------------------------------------------------------
void Scheduler::fcfs(vector<Process>& processes) {
    printf("=== FCFS START ===\n");
    current_time = 0;
    int idx = 0;
    Queue ready;
    vector<Process*> blocked;
    Process* cur = nullptr;

    auto add_arrivals = [&]() {
        while (idx < (int)processes.size() && processes[idx].arrival_time <= current_time) {
            Process* p = &processes[idx];
            p->state = ProcState::READY;
            p->last_start_time = current_time;
            ready.enqueue(p);
            idx++;
        }
    };
    add_arrivals();

    while (idx < (int)processes.size() || !ready.isEmpty() || !blocked.empty() || cur) {
        if (!cur && !ready.isEmpty()) {
            cur = ready.dequeue();
            if (cur->first_response_time == -1)
                cur->first_response_time = current_time;
            if (cur->last_start_time != -1) {
                cur->total_waiting_time += current_time - cur->last_start_time;
                cur->last_start_time = -1;
            }
            cur->state = ProcState::RUNNING;
        }

        if (cur) {
            if (cur->current_burst_is_cpu()) {
                do_cpu_work(cur, cur->remaining_time);
                bool alive = finish_cpu_burst(cur);
                if (!alive) cur = nullptr;
                else if (cur->state == ProcState::READY) {
                    cur->last_start_time = current_time;
                    ready.enqueue(cur);
                    cur = nullptr;
                } else {
                    blocked.push_back(cur);
                    cur = nullptr;
                }
            } else {
                bool alive = complete_io_burst(cur);
                if (!alive) cur = nullptr;
                else if (cur->state == ProcState::READY) {
                    cur->last_start_time = current_time;
                    ready.enqueue(cur);
                    cur = nullptr;
                } else {
                    blocked.push_back(cur);
                    cur = nullptr;
                }
            }
        } else {
            if (!blocked.empty()) {
                for (Process* p : blocked) {
                    p->state = ProcState::READY;
                    ready.enqueue(p);
                }
                blocked.clear();
            } else if (idx < (int)processes.size()) {
                current_time = processes[idx].arrival_time;
                add_arrivals();
            } else break;
        }
    }
}

// ------------------------------------------------------------------
// SJF (non‑preemptive)
// ------------------------------------------------------------------
void Scheduler::sjf(vector<Process>& processes) {
    printf("=== SJF START ===\n");
    current_time = 0;
    int idx = 0;
    PriorityQueue ready;
    vector<Process*> blocked;
    Process* cur = nullptr;

    auto add_arrivals = [&]() {
        while (idx < (int)processes.size() && processes[idx].arrival_time <= current_time) {
            Process* p = &processes[idx];
            p->state = ProcState::READY;
            p->last_start_time = current_time;
            ready.insert(p);
            idx++;
        }
    };
    add_arrivals();

    while (idx < (int)processes.size() || !ready.isEmpty() || !blocked.empty() || cur) {
        if (!cur && !ready.isEmpty()) {
            cur = ready.extractMin();
            if (cur->first_response_time == -1)
                cur->first_response_time = current_time;
            if (cur->last_start_time != -1) {
                cur->total_waiting_time += current_time - cur->last_start_time;
                cur->last_start_time = -1;
            }
            cur->state = ProcState::RUNNING;
        }

        if (cur) {
            if (cur->current_burst_is_cpu()) {
                do_cpu_work(cur, cur->remaining_time);
                bool alive = finish_cpu_burst(cur);
                if (!alive) cur = nullptr;
                else if (cur->state == ProcState::READY) {
                    cur->last_start_time = current_time;
                    ready.insert(cur);
                    cur = nullptr;
                } else {
                    blocked.push_back(cur);
                    cur = nullptr;
                }
            } else {
                bool alive = complete_io_burst(cur);
                if (!alive) cur = nullptr;
                else if (cur->state == ProcState::READY) {
                    cur->last_start_time = current_time;
                    ready.insert(cur);
                    cur = nullptr;
                } else {
                    blocked.push_back(cur);
                    cur = nullptr;
                }
            }
        } else {
            if (!blocked.empty()) {
                for (Process* p : blocked) {
                    p->state = ProcState::READY;
                    ready.insert(p);
                }
                blocked.clear();
            } else if (idx < (int)processes.size()) {
                current_time = processes[idx].arrival_time;
                add_arrivals();
            } else break;
        }
    }
}

// ------------------------------------------------------------------
// SRTF (preemptive)
// ------------------------------------------------------------------
void Scheduler::srtf(vector<Process>& processes) {
    printf("=== SRTF START ===\n");
    current_time = 0;
    int idx = 0;
    PriorityQueue ready;
    vector<Process*> blocked;
    Process* cur = nullptr;

    auto add_arrivals = [&]() {
        while (idx < (int)processes.size() && processes[idx].arrival_time <= current_time) {
            Process* p = &processes[idx];
            p->state = ProcState::READY;
            p->last_start_time = current_time;
            ready.insert(p);
            idx++;
        }
    };
    add_arrivals();

    while (idx < (int)processes.size() || !ready.isEmpty() || !blocked.empty() || cur) {
        if (cur && cur->current_burst_is_cpu() && !ready.isEmpty()) {
            Process* top = ready.peekMin();
            if (top->remaining_time < cur->remaining_time) {
                cur->state = ProcState::READY;
                ready.insert(cur);
                cur = nullptr;
            }
        }

        if (!cur && !ready.isEmpty()) {
            cur = ready.extractMin();
            if (cur->first_response_time == -1)
                cur->first_response_time = current_time;
            if (cur->last_start_time != -1) {
                cur->total_waiting_time += current_time - cur->last_start_time;
                cur->last_start_time = -1;
            }
            cur->state = ProcState::RUNNING;
        }

        if (cur) {
            if (cur->current_burst_is_cpu()) {
                int next_arrival = (idx < (int)processes.size()) ? processes[idx].arrival_time : INT_MAX;
                int time_to_run = min(cur->remaining_time, next_arrival - current_time);
                if (time_to_run <= 0) {
                    current_time = next_arrival;
                    add_arrivals();
                    continue;
                }
                do_cpu_work(cur, time_to_run);
                if (cur->remaining_time == 0) {
                    bool alive = finish_cpu_burst(cur);
                    if (!alive) cur = nullptr;
                    else if (cur->state == ProcState::READY) {
                        cur->last_start_time = current_time;
                        ready.insert(cur);
                        cur = nullptr;
                    } else {
                        blocked.push_back(cur);
                        cur = nullptr;
                    }
                }
            } else {
                bool alive = complete_io_burst(cur);
                if (!alive) cur = nullptr;
                else if (cur->state == ProcState::READY) {
                    cur->last_start_time = current_time;
                    ready.insert(cur);
                    cur = nullptr;
                } else {
                    blocked.push_back(cur);
                    cur = nullptr;
                }
            }
        } else {
            if (!blocked.empty()) {
                for (Process* p : blocked) {
                    p->state = ProcState::READY;
                    ready.insert(p);
                }
                blocked.clear();
            } else if (idx < (int)processes.size()) {
                current_time = processes[idx].arrival_time;
                add_arrivals();
            } else break;
        }
    }
}

// ------------------------------------------------------------------
// Priority Preemptive (lower number = higher priority)
// ------------------------------------------------------------------
void Scheduler::priority_preemptive(vector<Process>& processes) {
    printf("=== PRIORITY PREEMPTIVE START ===\n");
    current_time = 0;
    int idx = 0;
    vector<Process*> ready;
    vector<Process*> blocked;
    Process* cur = nullptr;

    auto add_arrivals = [&]() {
        while (idx < (int)processes.size() && processes[idx].arrival_time <= current_time) {
            Process* p = &processes[idx];
            p->state = ProcState::READY;
            p->last_start_time = current_time;
            ready.push_back(p);
            idx++;
        }
    };
    add_arrivals();

    while (idx < (int)processes.size() || !ready.empty() || !blocked.empty() || cur) {
        if (cur && !ready.empty()) {
            int best_prio = INT_MAX;
            for (Process* p : ready) if (p->priority < best_prio) best_prio = p->priority;
            if (best_prio < cur->priority) {
                cur->state = ProcState::READY;
                ready.push_back(cur);
                cur = nullptr;
            }
        }

        if (!cur && !ready.empty()) {
            auto it = min_element(ready.begin(), ready.end(),
                [](Process* a, Process* b) { return a->priority < b->priority; });
            cur = *it;
            ready.erase(it);
            if (cur->first_response_time == -1)
                cur->first_response_time = current_time;
            if (cur->last_start_time != -1) {
                cur->total_waiting_time += current_time - cur->last_start_time;
                cur->last_start_time = -1;
            }
            cur->state = ProcState::RUNNING;
        }

        if (cur) {
            if (cur->current_burst_is_cpu()) {
                int next_arrival = (idx < (int)processes.size()) ? processes[idx].arrival_time : INT_MAX;
                int time_to_run = min(cur->remaining_time, next_arrival - current_time);
                if (time_to_run <= 0) {
                    current_time = next_arrival;
                    add_arrivals();
                    continue;
                }
                do_cpu_work(cur, time_to_run);
                if (cur->remaining_time == 0) {
                    bool alive = finish_cpu_burst(cur);
                    if (!alive) cur = nullptr;
                    else if (cur->state == ProcState::READY) {
                        cur->last_start_time = current_time;
                        ready.push_back(cur);
                        cur = nullptr;
                    } else {
                        blocked.push_back(cur);
                        cur = nullptr;
                    }
                }
            } else {
                bool alive = complete_io_burst(cur);
                if (!alive) cur = nullptr;
                else if (cur->state == ProcState::READY) {
                    cur->last_start_time = current_time;
                    ready.push_back(cur);
                    cur = nullptr;
                } else {
                    blocked.push_back(cur);
                    cur = nullptr;
                }
            }
        } else {
            if (!blocked.empty()) {
                for (Process* p : blocked) {
                    p->state = ProcState::READY;
                    ready.push_back(p);
                }
                blocked.clear();
            } else if (idx < (int)processes.size()) {
                current_time = processes[idx].arrival_time;
                add_arrivals();
            } else break;
        }
    }
}

// ------------------------------------------------------------------
// Round Robin (preemptive) – FIXED: added I/O handling
// ------------------------------------------------------------------
void Scheduler::round_robin(vector<Process>& processes, int quantum) {
    printf("=== ROUND ROBIN START (quantum=%d) ===\n", quantum);
    current_time = 0;
    int idx = 0;
    Queue ready;
    vector<Process*> blocked;
    Process* cur = nullptr;
    int remaining_quantum = 0;

    auto add_arrivals = [&]() {
        while (idx < (int)processes.size() && processes[idx].arrival_time <= current_time) {
            Process* p = &processes[idx];
            p->state = ProcState::READY;
            p->last_start_time = current_time;
            ready.enqueue(p);
            idx++;
        }
    };
    add_arrivals();

    while (idx < (int)processes.size() || !ready.isEmpty() || !blocked.empty() || cur) {
        if (!cur && !ready.isEmpty()) {
            cur = ready.dequeue();
            if (cur->first_response_time == -1)
                cur->first_response_time = current_time;
            if (cur->last_start_time != -1) {
                cur->total_waiting_time += current_time - cur->last_start_time;
                cur->last_start_time = -1;
            }
            cur->state = ProcState::RUNNING;
            remaining_quantum = quantum;
        }

        if (cur) {
            if (cur->current_burst_is_cpu()) {
                int next_arrival = (idx < (int)processes.size()) ? processes[idx].arrival_time : INT_MAX;
                int time_to_run = min({cur->remaining_time, remaining_quantum, next_arrival - current_time});
                if (time_to_run <= 0) {
                    current_time = next_arrival;
                    add_arrivals();
                    continue;
                }
                do_cpu_work(cur, time_to_run);
                remaining_quantum -= time_to_run;

                if (cur->remaining_time == 0) {
                    bool alive = finish_cpu_burst(cur);
                    if (!alive) cur = nullptr;
                    else if (cur->state == ProcState::READY) {
                        cur->last_start_time = current_time;
                        ready.enqueue(cur);
                        cur = nullptr;
                    } else {
                        blocked.push_back(cur);
                        cur = nullptr;
                    }
                } else if (remaining_quantum == 0) {
                    cur->state = ProcState::READY;
                    cur->last_start_time = current_time;
                    ready.enqueue(cur);
                    cur = nullptr;
                }
            } else {
                // I/O burst – execute immediately
                bool alive = complete_io_burst(cur);
                if (!alive) cur = nullptr;
                else if (cur->state == ProcState::READY) {
                    cur->last_start_time = current_time;
                    ready.enqueue(cur);
                    cur = nullptr;
                } else {
                    blocked.push_back(cur);
                    cur = nullptr;
                }
            }
        } else {
            if (!blocked.empty()) {
                for (Process* p : blocked) {
                    p->state = ProcState::READY;
                    ready.enqueue(p);
                }
                blocked.clear();
            } else if (idx < (int)processes.size()) {
                current_time = processes[idx].arrival_time;
                add_arrivals();
            } else break;
        }
    }
}

// ------------------------------------------------------------------
// Multilevel Queue (Q0: RR, Q1: FCFS) – FIXED: added I/O handling
// ------------------------------------------------------------------
void Scheduler::multilevel_queue(vector<Process>& processes, int quantum_rr) {
    printf("=== MULTILEVEL QUEUE START (RR quantum=%d) ===\n", quantum_rr);
    current_time = 0;
    int idx = 0;
    Queue q0, q1;
    vector<Process*> blocked;
    Process* cur = nullptr;
    int remaining_quantum = 0;
    int cur_queue = 0;

    auto assign_queue = [](Process* p) -> int {
        return (p->pid % 2 == 0) ? 0 : 1;
    };

    auto add_arrivals = [&]() {
        while (idx < (int)processes.size() && processes[idx].arrival_time <= current_time) {
            Process* p = &processes[idx];
            p->state = ProcState::READY;
            p->last_start_time = current_time;
            int qid = assign_queue(p);
            if (qid == 0) q0.enqueue(p);
            else q1.enqueue(p);
            idx++;
        }
    };
    add_arrivals();

    while (idx < (int)processes.size() || !q0.isEmpty() || !q1.isEmpty() || !blocked.empty() || cur) {
        if (!cur) {
            if (!q0.isEmpty()) {
                cur = q0.dequeue();
                cur_queue = 0;
                remaining_quantum = quantum_rr;
            } else if (!q1.isEmpty()) {
                cur = q1.dequeue();
                cur_queue = 1;
                remaining_quantum = INT_MAX;
            }
            if (cur) {
                if (cur->first_response_time == -1)
                    cur->first_response_time = current_time;
                if (cur->last_start_time != -1) {
                    cur->total_waiting_time += current_time - cur->last_start_time;
                    cur->last_start_time = -1;
                }
                cur->state = ProcState::RUNNING;
            }
        }

        if (cur) {
            if (cur->current_burst_is_cpu()) {
                int next_arrival = (idx < (int)processes.size()) ? processes[idx].arrival_time : INT_MAX;
                int time_to_run;
                if (cur_queue == 0) {
                    time_to_run = min({cur->remaining_time, remaining_quantum, next_arrival - current_time});
                } else {
                    time_to_run = min(cur->remaining_time, next_arrival - current_time);
                }
                if (time_to_run <= 0) {
                    current_time = next_arrival;
                    add_arrivals();
                    continue;
                }
                do_cpu_work(cur, time_to_run);
                if (cur_queue == 0) remaining_quantum -= time_to_run;

                if (cur->remaining_time == 0) {
                    bool alive = finish_cpu_burst(cur);
                    if (!alive) cur = nullptr;
                    else if (cur->state == ProcState::READY) {
                        cur->last_start_time = current_time;
                        int qid = assign_queue(cur);
                        if (qid == 0) q0.enqueue(cur);
                        else q1.enqueue(cur);
                        cur = nullptr;
                    } else {
                        blocked.push_back(cur);
                        cur = nullptr;
                    }
                } else if (cur_queue == 0 && remaining_quantum == 0) {
                    cur->state = ProcState::READY;
                    cur->last_start_time = current_time;
                    q0.enqueue(cur);
                    cur = nullptr;
                }
            } else {
                // I/O burst – execute immediately
                bool alive = complete_io_burst(cur);
                if (!alive) cur = nullptr;
                else if (cur->state == ProcState::READY) {
                    cur->last_start_time = current_time;
                    int qid = assign_queue(cur);
                    if (qid == 0) q0.enqueue(cur);
                    else q1.enqueue(cur);
                    cur = nullptr;
                } else {
                    blocked.push_back(cur);
                    cur = nullptr;
                }
            }
        } else {
            if (!blocked.empty()) {
                for (Process* p : blocked) {
                    p->state = ProcState::READY;
                    int qid = assign_queue(p);
                    if (qid == 0) q0.enqueue(p);
                    else q1.enqueue(p);
                }
                blocked.clear();
            } else if (idx < (int)processes.size()) {
                current_time = processes[idx].arrival_time;
                add_arrivals();
            } else break;
        }
    }
}