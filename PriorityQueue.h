#ifndef PRIORITYQUEUE_H
#define PRIORITYQUEUE_H

#include "Process.h"

class PriorityQueue {
private:
    Process** heap;
    int capacity;
    int count;

    void swap(int i, int j);
    void heapifyUp(int idx);
    void heapifyDown(int idx);

public:
    PriorityQueue(int cap = 100);
    ~PriorityQueue();

    void insert(Process* p);
    Process* extractMin();
    Process* peekMin() const;
    bool isEmpty() const { return count == 0; }
    int getSize() const { return count; }
};

#endif