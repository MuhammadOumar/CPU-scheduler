#include "PriorityQueue.h"
#include <algorithm>

PriorityQueue::PriorityQueue(int cap) : capacity(cap), count(0) {
    heap = new Process*[capacity];
}

PriorityQueue::~PriorityQueue() {
    delete[] heap;
}

void PriorityQueue::swap(int i, int j) {
    Process* temp = heap[i];
    heap[i] = heap[j];
    heap[j] = temp;
}

void PriorityQueue::heapifyUp(int idx) {
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        // Compare by next CPU burst length (remaining time of current CPU burst)
        int burstIdx = heap[idx]->current_burst_index;
        int parentBurstIdx = heap[parent]->current_burst_index;
        int burstLen = heap[idx]->remaining_time;
        int parentBurstLen = heap[parent]->remaining_time;

        if (burstLen < parentBurstLen) {
            swap(idx, parent);
            idx = parent;
        } else {
            break;
        }
    }
}

void PriorityQueue::heapifyDown(int idx) {
    int left, right, smallest;
    while (true) {
        left = 2 * idx + 1;
        right = 2 * idx + 2;
        smallest = idx;

        if (left < count) {
            int leftBurst = heap[left]->remaining_time;
            int smallBurst = heap[smallest]->remaining_time;
            if (leftBurst < smallBurst) smallest = left;
        }
        if (right < count) {
            int rightBurst = heap[right]->remaining_time;
            int smallBurst = heap[smallest]->remaining_time;
            if (rightBurst < smallBurst) smallest = right;
        }
        if (smallest != idx) {
            swap(idx, smallest);
            idx = smallest;
        } else {
            break;
        }
    }
}

void PriorityQueue::insert(Process* p) {
    if (count >= capacity) return; // reallocation omitted for simplicity
    heap[count] = p;
    heapifyUp(count);
    count++;
}

Process* PriorityQueue::extractMin() {
    if (isEmpty()) return nullptr;
    Process* minProc = heap[0];
    count--;
    if (count > 0) {
        heap[0] = heap[count];
        heapifyDown(0);
    }
    return minProc;
}

Process* PriorityQueue::peekMin() const {
    if (isEmpty()) return nullptr;
    return heap[0];
}