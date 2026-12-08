#ifndef LINKEDLIST_H
#define LINKEDLIST_H

#include <iostream>
#include <string>

template <typename T>
struct ListNode {
    T data;
    ListNode<T>* next;

    ListNode(const T& value) : data(value), next(nullptr) {}
};

// Singly linked list with a tail pointer for O(1) append.
template <typename T>
class LinkedList {
private:
    ListNode<T>* head;
    ListNode<T>* tail;
    int count;

public:
    LinkedList() : head(nullptr), tail(nullptr), count(0) {}

    ~LinkedList() {
        clear();
    }

    void insertAtEnd(const T& value) {
        ListNode<T>* newNode = new ListNode<T>(value);
        if (head == nullptr) {
            head = newNode;
            tail = newNode;
        } else {
            tail->next = newNode;
            tail = newNode;
        }
        count++;
    }

    void insertAtFront(const T& value) {
        ListNode<T>* newNode = new ListNode<T>(value);
        newNode->next = head;
        head = newNode;
        if (tail == nullptr) {
            tail = newNode;
        }
        count++;
    }

    bool remove(const T& value) {
        ListNode<T>* previous = nullptr;
        ListNode<T>* current = head;

        while (current != nullptr && !(current->data == value)) {
            previous = current;
            current = current->next;
        }
        if (current == nullptr) {
            return false;
        }

        if (previous == nullptr) {
            head = current->next;
        } else {
            previous->next = current->next;
        }
        if (current == tail) {
            tail = previous;
        }
        delete current;
        count--;
        return true;
    }

    bool contains(const T& value) const {
        ListNode<T>* current = head;
        while (current != nullptr) {
            if (current->data == value) {
                return true;
            }
            current = current->next;
        }
        return false;
    }

    void display(const std::string& separator = " -> ") const {
        ListNode<T>* current = head;
        while (current != nullptr) {
            std::cout << current->data;
            if (current->next != nullptr) {
                std::cout << separator;
            }
            current = current->next;
        }
    }

    void clear() {
        ListNode<T>* current = head;
        while (current != nullptr) {
            ListNode<T>* nextNode = current->next;
            delete current;
            current = nextNode;
        }
        head = nullptr;
        tail = nullptr;
        count = 0;
    }

    // Used for traversal: for (node = list.getHead(); node != nullptr; node = node->next)
    ListNode<T>* getHead() const {
        return head;
    }

    ListNode<T>* getTail() const {
        return tail;
    }

    int size() const {
        return count;
    }

    bool isEmpty() const {
        return count == 0;
    }
};

#endif
