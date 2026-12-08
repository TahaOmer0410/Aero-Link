#include "Trie.h"

using namespace std;

TrieNode::TrieNode() {
    for (int i = 0; i < TRIE_CHILDREN; i++) {
        children[i] = nullptr;
    }
    isEndOfWord = false;
}

Trie::Trie() {
    root = new TrieNode();
}

Trie::~Trie() {
    deleteNodes(root);
}

void Trie::deleteNodes(TrieNode* node) {
    if (node == nullptr) {
        return;
    }
    for (int i = 0; i < TRIE_CHILDREN; i++) {
        deleteNodes(node->children[i]);
    }
    delete node;
}

int Trie::getCharIndex(char c) const {
    if (c >= 'a' && c <= 'z') {
        return c - 'a';
    }
    if (c >= '0' && c <= '9') {
        return 26 + (c - '0');
    }
    if (c == ' ') {
        return 36;
    }
    return -1;
}

// Lowercases and drops unsupported characters, so "O'Hare" matches "ohare".
string Trie::normalize(const string& text) const {
    string result = "";
    for (size_t i = 0; i < text.length(); i++) {
        char c = text[i];
        if (c >= 'A' && c <= 'Z') {
            c = c - 'A' + 'a';
        }
        if (getCharIndex(c) != -1) {
            result += c;
        }
    }
    return result;
}

TrieNode* Trie::findNode(const string& key) const {
    TrieNode* current = root;
    for (size_t i = 0; i < key.length(); i++) {
        int index = getCharIndex(key[i]);
        if (current->children[index] == nullptr) {
            return nullptr;
        }
        current = current->children[index];
    }
    return current;
}

// False if the word is empty or already present.
bool Trie::insert(const string& word, const string& airportCode) {
    string key = normalize(word);
    if (key.empty()) {
        return false;
    }

    TrieNode* current = root;
    for (size_t i = 0; i < key.length(); i++) {
        int index = getCharIndex(key[i]);
        if (current->children[index] == nullptr) {
            current->children[index] = new TrieNode();
        }
        current = current->children[index];
    }

    if (current->isEndOfWord) {
        return false;
    }
    current->isEndOfWord = true;
    current->airportCode = airportCode;
    return true;
}

bool Trie::search(const string& word, string& airportCode) const {
    string key = normalize(word);
    if (key.empty()) {
        return false;
    }
    TrieNode* node = findNode(key);
    if (node == nullptr || !node->isEndOfWord) {
        return false;
    }
    airportCode = node->airportCode;
    return true;
}

// Only unmarks the end node; prefix nodes may be shared with other words.
bool Trie::remove(const string& word, const string& airportCode) {
    string key = normalize(word);
    if (key.empty()) {
        return false;
    }
    TrieNode* node = findNode(key);
    if (node == nullptr || !node->isEndOfWord || node->airportCode != airportCode) {
        return false;
    }
    node->isEndOfWord = false;
    node->airportCode = "";
    return true;
}

int Trie::getSuggestions(const string& prefix, string results[], int maxResults) const {
    string key = normalize(prefix);
    if (key.empty()) {
        return 0;
    }
    TrieNode* startNode = findNode(key);
    if (startNode == nullptr) {
        return 0;
    }
    int count = 0;
    collectCodes(startNode, results, count, maxResults);
    return count;
}

// DFS below the prefix; an airport reachable through several words is listed once.
void Trie::collectCodes(TrieNode* node, string results[], int& count, int maxResults) const {
    if (count >= maxResults) {
        return;
    }

    if (node->isEndOfWord) {
        bool alreadyFound = false;
        for (int i = 0; i < count; i++) {
            if (results[i] == node->airportCode) {
                alreadyFound = true;
                break;
            }
        }
        if (!alreadyFound) {
            results[count] = node->airportCode;
            count++;
        }
    }

    for (int i = 0; i < TRIE_CHILDREN; i++) {
        if (node->children[i] != nullptr) {
            collectCodes(node->children[i], results, count, maxResults);
        }
    }
}
