#ifndef MINHEAP_H
#define MINHEAP_H

// distance is a price or a duration, depending on the search.
struct HeapNode {
    double distance;
    int airportIndex;
};

// Array-based binary min-heap: parent (i-1)/2, children 2i+1 and 2i+2.
class MinHeap {
private:
    HeapNode* items;
    int count;
    int capacity;

    void resize();
    void heapifyUp(int index);
    void heapifyDown(int index);
    void swapNodes(int first, int second);

public:
    MinHeap(int initialCapacity = 16);
    ~MinHeap();

    void insert(double distance, int airportIndex);
    HeapNode extractMin();
    bool isEmpty() const;
    int size() const;
};

#endif
