#pragma once


#ifndef HUFFMAN_NODE_H
#define HUFFMAN_NODE_H

    class HuffmanNode {
    public:
        char data;              
        unsigned freq;          
        HuffmanNode* left;      
        HuffmanNode* right;    

        HuffmanNode(char data, unsigned freq) {
            this->data = data;
            this->freq = freq;
            left = right = nullptr;
        }

       
        bool isLeaf() const {
            return (left == nullptr && right == nullptr);
        }
};

struct CompareNode {
    bool operator()(HuffmanNode* a, HuffmanNode* b) {
        return a->freq > b->freq;  
    }
};

#endif
