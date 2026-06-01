#include "Queue.h"
#include <iostream>

Queue::~Queue() {
    while (!isEmpty()) {
        dequeue();
    }
}

void Queue::enqueue(Process* p) {
    QueueNode* newNode = new QueueNode(p);
    if (isEmpty()) {
        head = tail = newNode;
    } else {
        tail->next = newNode;
        tail = newNode;
    }
    size++;
}

Process* Queue::dequeue() {
    if (isEmpty()) return nullptr;
    QueueNode* temp = head;
    Process* p = temp->proc;
    head = head->next;
    if (head == nullptr) tail = nullptr;
    delete temp;
    size--;
    return p;
}