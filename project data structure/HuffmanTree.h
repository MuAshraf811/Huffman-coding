#pragma once

#ifndef HUFFMAN_TREE_H
#define HUFFMAN_TREE_H

#include <map>
#include <string>
#include "HuffmanNode.h"

    class HuffmanTree {
    private:
        HuffmanNode* root;
        std::map<char, std::string> huffmanCodes;

       
        void generateCodesHelper(HuffmanNode* node, std::string code);

        void deleteTree(HuffmanNode* node);

    public:
       
        HuffmanTree();

        
        ~HuffmanTree();

        
        void buildTree(const std::map<char, unsigned>& frequencies);

        void generateCodes();

        std::map<char, std::string> getCodes() const;

        HuffmanNode* getRoot() const;

        void displayCodes() const;
};

#endif
