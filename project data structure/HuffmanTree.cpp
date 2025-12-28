

#include "HuffmanTree.h"
#include <queue>
#include <iostream>
#include <iomanip>

    HuffmanTree::HuffmanTree() : root(nullptr) {}

HuffmanTree::~HuffmanTree() {
    deleteTree(root);
}

void HuffmanTree::deleteTree(HuffmanNode* node) {
    if (node == nullptr) return;
    deleteTree(node->left);
    deleteTree(node->right);
    delete node;
}

void HuffmanTree::buildTree(const std::map<char, unsigned>& frequencies) {
    // Create priority queue (min-heap) for building tree
    std::priority_queue<HuffmanNode*, std::vector<HuffmanNode*>, CompareNode> minHeap;

    // Create leaf node for each character and add to heap
    for (const auto& pair : frequencies) {
        minHeap.push(new HuffmanNode(pair.first, pair.second));
    }

    // Special case: only one unique character
    if (minHeap.size() == 1) {
        HuffmanNode* node = minHeap.top();
        minHeap.pop();
        root = new HuffmanNode('\0', node->freq);
        root->left = node;
        return;
    }

    // Build Huffman tree by combining nodes
    while (minHeap.size() > 1) {
        // Extract two nodes with minimum frequency
        HuffmanNode* left = minHeap.top();
        minHeap.pop();

        HuffmanNode* right = minHeap.top();
        minHeap.pop();

        // Create internal node with combined frequency
        HuffmanNode* parent = new HuffmanNode('\0', left->freq + right->freq);
        parent->left = left;
        parent->right = right;

        // Add internal node back to heap
        minHeap.push(parent);
    }

    // The remaining node is the root
    root = minHeap.top();
}

void HuffmanTree::generateCodes() {
    huffmanCodes.clear();
    if (root != nullptr) {
        generateCodesHelper(root, "");
    }
}

void HuffmanTree::generateCodesHelper(HuffmanNode* node, std::string code) {
    if (node == nullptr) return;

    // If leaf node, store the code
    if (node->isLeaf()) {
        huffmanCodes[node->data] = code.empty() ? "0" : code;
        return;
    }

    // Traverse left (add '0') and right (add '1')
    if (node->left != nullptr) {
        generateCodesHelper(node->left, code + "0");
    }
    if (node->right != nullptr) {
        generateCodesHelper(node->right, code + "1");
    }
}

std::map<char, std::string> HuffmanTree::getCodes() const {
    return huffmanCodes;
}

HuffmanNode* HuffmanTree::getRoot() const {
    return root;
}

void HuffmanTree::displayCodes() const {
    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "HUFFMAN CODES" << std::endl;
    std::cout << std::string(60, '=') << std::endl;
    std::cout << std::left << std::setw(15) << "Character"
        << std::setw(20) << "Huffman Code"
        << "Bits" << std::endl;
    std::cout << std::string(60, '-') << std::endl;

    for (const auto& pair : huffmanCodes) {
        char ch = pair.first;
        std::string code = pair.second;

        // Display special characters nicely
        std::string displayChar;
        if (ch == '\n') displayChar = "\\n (newline)";
        else if (ch == '\t') displayChar = "\\t (tab)";
        else if (ch == ' ') displayChar = "(space)";
        else displayChar = ch;

        std::cout << std::left << std::setw(15) << displayChar
            << std::setw(20) << code
            << code.length() << std::endl;
    }

    std::cout << std::string(60, '=') << std::endl << std::endl;
}
