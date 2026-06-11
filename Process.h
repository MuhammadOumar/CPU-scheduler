#ifndef PROCESS_H
#define PROCESS_H

#include <csetjmp>
#include <string>
#include <vector>

enum class IOType { NONE, DISK, NETWORK, TERMINAL };
enum class ProcState { READY, RUNNING, BLOCKED_IO, FINISHED };

struct Burst {
    bool is_cpu;
    int duration;              // for CPU burst: loop count (1 unit = 1M iterations)
    IOType io_type;            // valid only if is_cpu == false
    std::string io_param;      // filename, IP:port, prompt string, etc.
};

class Process {
public:
    int pid;
    int arrival_time;
    int priority;              // for priority scheduling (lower number = higher priority)
    std::vector<Burst> bursts;
    int current_burst_index;
    int remaining_time;        // for CPU burst: remaining units
    ProcState state;
    int blocked_fd;            // file descriptor for non‑blocking I/O (not used in current simulation)
    std::string io_buffer;     // temporary I/O data

    // Statistics
    int first_response_time;
    int completion_time;
    int total_waiting_time;
    int last_start_time;

    // Constructor with default priority = 0
    Process(int id, int arrival, const std::vector<Burst>& b, int prio = 0)
        : pid(id), arrival_time(arrival), priority(prio), bursts(b), current_burst_index(0),
          remaining_time(b.empty() ? 0 : b[0].duration),
          state(ProcState::READY), blocked_fd(-1),
          first_response_time(-1), completion_time(-1),
          total_waiting_time(0), last_start_time(-1) {}

    bool is_finished() const {
        return state == ProcState::FINISHED;
    }

    bool current_burst_is_cpu() const {
        return current_burst_index < (int)bursts.size() && bursts[current_burst_index].is_cpu;
    }
};

#endif // PROCESS_H