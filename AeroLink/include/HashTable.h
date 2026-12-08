#ifndef HASHTABLE_H
#define HASHTABLE_H

#include <string>

template <typename T>
struct HashNode {
    std::string key;
    T value;
    HashNode<T>* next;

    HashNode(const std::string& newKey, const T& newValue)
        : key(newKey), value(newValue), next(nullptr) {}
};

// String-keyed hash table with separate chaining.
template <typename T>
class HashTable {
private:
    HashNode<T>** buckets;
    int bucketCount;
    int itemCount;

    int getBucketIndex(const std::string& key) const {
        unsigned long hash = 0;
        for (size_t i = 0; i < key.length(); i++) {
            hash = hash * 31 + (unsigned char)key[i];
        }
        return (int)(hash % bucketCount);
    }

    // Doubles the bucket count once there are more items than buckets.
    void rehash() {
        int oldBucketCount = bucketCount;
        HashNode<T>** oldBuckets = buckets;

        bucketCount = oldBucketCount * 2 + 1;
        buckets = new HashNode<T>*[bucketCount];
        for (int i = 0; i < bucketCount; i++) {
            buckets[i] = nullptr;
        }

        for (int i = 0; i < oldBucketCount; i++) {
            HashNode<T>* node = oldBuckets[i];
            while (node != nullptr) {
                HashNode<T>* nextNode = node->next;
                int newIndex = getBucketIndex(node->key);
                node->next = buckets[newIndex];
                buckets[newIndex] = node;
                node = nextNode;
            }
        }
        delete[] oldBuckets;
    }

public:
    HashTable(int initialSize = 101) {
        if (initialSize < 1) {
            initialSize = 101;
        }
        bucketCount = initialSize;
        itemCount = 0;
        buckets = new HashNode<T>*[bucketCount];
        for (int i = 0; i < bucketCount; i++) {
            buckets[i] = nullptr;
        }
    }

    ~HashTable() {
        clear();
        delete[] buckets;
    }

    // Returns false for a duplicate key.
    bool insert(const std::string& key, const T& value) {
        if (contains(key)) {
            return false;
        }
        if (itemCount >= bucketCount) {
            rehash();
        }
        int index = getBucketIndex(key);
        HashNode<T>* newNode = new HashNode<T>(key, value);
        newNode->next = buckets[index];
        buckets[index] = newNode;
        itemCount++;
        return true;
    }

    bool search(const std::string& key, T& result) const {
        int index = getBucketIndex(key);
        HashNode<T>* node = buckets[index];
        while (node != nullptr) {
            if (node->key == key) {
                result = node->value;
                return true;
            }
            node = node->next;
        }
        return false;
    }

    bool contains(const std::string& key) const {
        T unused;
        return search(key, unused);
    }

    bool remove(const std::string& key) {
        int index = getBucketIndex(key);
        HashNode<T>* previous = nullptr;
        HashNode<T>* node = buckets[index];

        while (node != nullptr && node->key != key) {
            previous = node;
            node = node->next;
        }
        if (node == nullptr) {
            return false;
        }

        if (previous == nullptr) {
            buckets[index] = node->next;
        } else {
            previous->next = node->next;
        }
        delete node;
        itemCount--;
        return true;
    }

    void clear() {
        for (int i = 0; i < bucketCount; i++) {
            HashNode<T>* node = buckets[i];
            while (node != nullptr) {
                HashNode<T>* nextNode = node->next;
                delete node;
                node = nextNode;
            }
            buckets[i] = nullptr;
        }
        itemCount = 0;
    }

    int size() const {
        return itemCount;
    }
};

#endif
