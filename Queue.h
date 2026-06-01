#ifndef QUEUE_H
#define QUEUE_H

#include "Process.h"

struct QueueNode {
    Process* proc;
    QueueNode* next;
    QueueNode(Process* p) : proc(p), next(nullptr) {}
};

class Queue {
private:
    QueueNode* head;
    QueueNode* tail;
    int size;

public:
    Queue() : head(nullptr), tail(nullptr), size(0) {}
    ~Queue();

    void enqueue(Process* p);
    Process* dequeue();
    bool isEmpty() const { return head == nullptr; }
    int getSize() const { return size; }
};

#endif