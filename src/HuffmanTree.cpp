#include "HuffmanTree.h"
#include <queue>
#include <iostream>
#include <cmath>
#include <cctype>

HuffmanTree::HuffmanTree() : root_(nullptr) {
    codes_.assign(256, "");
}

HuffmanTree::~HuffmanTree() {
    freeTree();
}

HuffmanTree::HuffmanTree(HuffmanTree&& other) noexcept 
    : root_(other.root_), codes_(std::move(other.codes_)) {
    other.root_ = nullptr;
}

HuffmanTree& HuffmanTree::operator=(HuffmanTree&& other) noexcept {
    if (this != &other) {
        freeTree();
        root_ = other.root_;
        codes_ = std::move(other.codes_);
        other.root_ = nullptr;
    }
    return *this;
}

void HuffmanTree::freeTree() {
    delete root_;
    root_ = nullptr;
}

void HuffmanTree::build(const std::array<uint32_t, 256>& frequencies) {
    freeTree();
    codes_.assign(256, "");
    
    std::priority_queue<Node*, std::vector<Node*>, NodeComparator> pq;
    
    int uniqueCount = 0;
    uint8_t singleChar = 0;
    
    for (int i = 0; i < 256; ++i) {
        if (frequencies[i] > 0) {
            uniqueCount++;
            singleChar = static_cast<uint8_t>(i);
            pq.push(new Node(static_cast<char>(i), frequencies[i]));
        }
    }
    
    if (uniqueCount == 0) {
        return;
    }
    
    if (uniqueCount == 1) {
        // Add a dummy node to create a valid binary tree structure
        uint8_t dummyChar = (singleChar == 0) ? 1 : 0;
        pq.push(new Node(static_cast<char>(dummyChar), 0));
    }
    
    while (pq.size() > 1) {
        Node* left = pq.top(); pq.pop();
        Node* right = pq.top(); pq.pop();
        
        // Internal node has dummy char (0) and frequency = left + right
        Node* parent = new Node(0, left->frequency + right->frequency);
        parent->left = left;
        parent->right = right;
        pq.push(parent);
    }
    
    root_ = pq.top();
    generateCodes(root_, "");
}

void HuffmanTree::buildFromTable(const std::vector<std::pair<uint8_t, uint32_t>>& table) {
    std::array<uint32_t, 256> frequencies{};
    for (const auto& p : table) {
        frequencies[p.first] = p.second;
    }
    build(frequencies);
}

const std::vector<std::string>& HuffmanTree::getCodes() const {
    return codes_;
}

const Node* HuffmanTree::getRoot() const {
    return root_;
}

void HuffmanTree::generateCodes(const Node* node, const std::string& currentCode) {
    if (!node) return;
    if (node->isLeaf()) {
        codes_[static_cast<uint8_t>(node->character)] = currentCode;
        return;
    }
    generateCodes(node->left, currentCode + "0");
    generateCodes(node->right, currentCode + "1");
}

void HuffmanTree::visualize() const {
    if (!root_) {
        std::cout << "<Empty Tree>\n";
        return;
    }
    visualizeHelper(root_, "", false);
}

void HuffmanTree::visualizeHelper(const Node* node, const std::string& prefix, bool isLeft) const {
    if (!node) return;
    
    std::cout << prefix;
    std::cout << (isLeft ? "├───" : "└───");
    
    if (node->isLeaf()) {
        char ch = node->character;
        std::cout << "'";
        if (ch == '\n') std::cout << "\\n";
        else if (ch == '\t') std::cout << "\\t";
        else if (ch == '\r') std::cout << "\\r";
        else if (ch == ' ') std::cout << "space";
        else if (isprint(static_cast<unsigned char>(ch))) std::cout << ch;
        else std::cout << "\\" << static_cast<int>(static_cast<uint8_t>(ch));
        std::cout << "' (Freq: " << node->frequency << ", Code: " 
                  << codes_[static_cast<uint8_t>(ch)] << ")\n";
    } else {
        std::cout << "[Freq: " << node->frequency << "]\n";
        visualizeHelper(node->left, prefix + (isLeft ? "│   " : "    "), true);
        visualizeHelper(node->right, prefix + (isLeft ? "│   " : "    "), false);
    }
}

double HuffmanTree::getEntropy(const std::array<uint32_t, 256>& frequencies, uint64_t totalCount) const {
    if (totalCount == 0) return 0.0;
    double entropy = 0.0;
    for (int i = 0; i < 256; ++i) {
        if (frequencies[i] > 0) {
            double p = static_cast<double>(frequencies[i]) / totalCount;
            entropy -= p * std::log2(p);
        }
    }
    return entropy;
}

double HuffmanTree::getAverageCodeLength(const std::array<uint32_t, 256>& frequencies, uint64_t totalCount) const {
    if (totalCount == 0) return 0.0;
    double avgLen = 0.0;
    for (int i = 0; i < 256; ++i) {
        if (frequencies[i] > 0) {
            double p = static_cast<double>(frequencies[i]) / totalCount;
            avgLen += p * codes_[i].length();
        }
    }
    return avgLen;
}
