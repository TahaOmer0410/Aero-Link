#ifndef QUEUE_H
#define QUEUE_H

template <typename T>
struct QueueNode {
    T data;
    QueueNode<T>* next;

    QueueNode(const T& value) : data(value), next(nullptr) {}
};

// Linked FIFO queue (BFS and flight waitlists).
template <typename T>
class Queue {
private:
    QueueNode<T>* frontNode;
    QueueNode<T>* rearNode;
    int count;

public:
    Queue() : frontNode(nullptr), rearNode(nullptr), count(0) {}

    ~Queue() {
        while (!isEmpty()) {
            dequeue();
        }
    }

    void enqueue(const T& value) {
        QueueNode<T>* newNode = new QueueNode<T>(value);
        if (rearNode == nullptr) {
            frontNode = newNode;
            rearNode = newNode;
        } else {
            rearNode->next = newNode;
            rearNode = newNode;
        }
        count++;
    }

    // Returns T() when empty.
    T dequeue() {
        if (isEmpty()) {
            return T();
        }
        QueueNode<T>* oldFront = frontNode;
        T value = oldFront->data;
        frontNode = frontNode->next;
        if (frontNode == nullptr) {
            rearNode = nullptr;
        }
        delete oldFront;
        count--;
        return value;
    }

    T peek() const {
        if (isEmpty()) {
            return T();
        }
        return frontNode->data;
    }

    bool isEmpty() const {
        return frontNode == nullptr;
    }

    int size() const {
        return count;
    }
};

#endif
