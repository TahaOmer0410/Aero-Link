#ifndef STACK_H
#define STACK_H

template <typename T>
struct StackNode {
    T data;
    StackNode<T>* next;

    StackNode(const T& value) : data(value), next(nullptr) {}
};

// Linked LIFO stack (undo history).
template <typename T>
class Stack {
private:
    StackNode<T>* topNode;
    int count;

public:
    Stack() : topNode(nullptr), count(0) {}

    ~Stack() {
        while (!isEmpty()) {
            pop();
        }
    }

    void push(const T& value) {
        StackNode<T>* newNode = new StackNode<T>(value);
        newNode->next = topNode;
        topNode = newNode;
        count++;
    }

    // Returns T() when empty.
    T pop() {
        if (isEmpty()) {
            return T();
        }
        StackNode<T>* oldTop = topNode;
        T value = oldTop->data;
        topNode = topNode->next;
        delete oldTop;
        count--;
        return value;
    }

    T peek() const {
        if (isEmpty()) {
            return T();
        }
        return topNode->data;
    }

    bool isEmpty() const {
        return topNode == nullptr;
    }

    int size() const {
        return count;
    }
};

#endif
