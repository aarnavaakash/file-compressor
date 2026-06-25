#pragma once
#include <memory>
#include <string>
#include <vector>
#include <array>
#include <utility>

struct Node {
    char character;
    int frequency;
    Node* left;
    Node* right;

    Node(char ch, int freq) 
        : character(ch), frequency(freq), left(nullptr), right(nullptr) {}
        
    ~Node() {
        delete left;
        delete right;
    }

    bool isLeaf() const {
        return left == nullptr && right == nullptr;
    }
};

// Custom comparator for priority queue (min-heap)
struct NodeComparator {
    bool operator()(const Node* lhs, const Node* rhs) const {
        if (lhs->frequency == rhs->frequency) {
            return static_cast<uint8_t>(lhs->character) > static_cast<uint8_t>(rhs->character);
        }
        return lhs->frequency > rhs->frequency;
    }
};

class HuffmanTree {
public:
    HuffmanTree();
    ~HuffmanTree();

    // Disable copy
    HuffmanTree(const HuffmanTree&) = delete;
    HuffmanTree& operator=(const HuffmanTree&) = delete;

    // Enable move
    HuffmanTree(HuffmanTree&& other) noexcept;
    HuffmanTree& operator=(HuffmanTree&& other) noexcept;

    void build(const std::array<uint32_t, 256>& frequencies);
    void buildFromTable(const std::vector<std::pair<uint8_t, uint32_t>>& table);

    const std::vector<std::string>& getCodes() const;
    const Node* getRoot() const;

    void visualize() const;
    
    double getEntropy(const std::array<uint32_t, 256>& frequencies, uint64_t totalCount) const;
    double getAverageCodeLength(const std::array<uint32_t, 256>& frequencies, uint64_t totalCount) const;

private:
    void generateCodes(const Node* node, const std::string& currentCode);
    void freeTree();
    void visualizeHelper(const Node* node, const std::string& prefix, bool isLeft) const;

    Node* root_ = nullptr;
    std::vector<std::string> codes_; // size 256, stores Huffman code for each byte index
};
