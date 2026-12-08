#include "MinHeap.h"

MinHeap::MinHeap(int initialCapacity) {
    if (initialCapacity < 1) {
        initialCapacity = 16;
    }
    capacity = initialCapacity;
    count = 0;
    items = new HeapNode[capacity];
}

MinHeap::~MinHeap() {
    delete[] items;
}

void MinHeap::resize() {
    int newCapacity = capacity * 2;
    HeapNode* newItems = new HeapNode[newCapacity];
    for (int i = 0; i < count; i++) {
        newItems[i] = items[i];
    }
    delete[] items;
    items = newItems;
    capacity = newCapacity;
}

void MinHeap::swapNodes(int first, int second) {
    HeapNode temp = items[first];
    items[first] = items[second];
    items[second] = temp;
}

void MinHeap::heapifyUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (items[index].distance < items[parent].distance) {
            swapNodes(index, parent);
            index = parent;
        } else {
            break;
        }
    }
}

void MinHeap::heapifyDown(int index) {
    while (true) {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int smallest = index;

        if (left < count && items[left].distance < items[smallest].distance) {
            smallest = left;
        }
        if (right < count && items[right].distance < items[smallest].distance) {
            smallest = right;
        }
        if (smallest == index) {
            break;
        }
        swapNodes(index, smallest);
        index = smallest;
    }
}

void MinHeap::insert(double distance, int airportIndex) {
    if (count == capacity) {
        resize();
    }
    items[count].distance = distance;
    items[count].airportIndex = airportIndex;
    heapifyUp(count);
    count++;
}

// Returns index -1 when empty.
HeapNode MinHeap::extractMin() {
    HeapNode minNode;
    minNode.distance = 0;
    minNode.airportIndex = -1;
    if (isEmpty()) {
        return minNode;
    }

    minNode = items[0];
    count--;
    if (count > 0) {
        items[0] = items[count];
        heapifyDown(0);
    }
    return minNode;
}

bool MinHeap::isEmpty() const {
    return count == 0;
}

int MinHeap::size() const {
    return count;
}
