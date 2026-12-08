#ifndef TRIE_H
#define TRIE_H

#include <string>

// Children: a-z (0-25), 0-9 (26-35), space (36).
const int TRIE_CHILDREN = 37;

struct TrieNode {
    TrieNode* children[TRIE_CHILDREN];
    bool isEndOfWord;
    std::string airportCode;

    TrieNode();
};

// Airport codes, names and cities all end at a node holding the airport code.
class Trie {
private:
    TrieNode* root;

    int getCharIndex(char c) const;
    std::string normalize(const std::string& text) const;
    TrieNode* findNode(const std::string& key) const;
    void deleteNodes(TrieNode* node);
    void collectCodes(TrieNode* node, std::string results[], int& count, int maxResults) const;

public:
    Trie();
    ~Trie();

    bool insert(const std::string& word, const std::string& airportCode);
    bool search(const std::string& word, std::string& airportCode) const;
    bool remove(const std::string& word, const std::string& airportCode);
    int getSuggestions(const std::string& prefix, std::string results[], int maxResults) const;
};

#endif
