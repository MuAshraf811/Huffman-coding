#pragma once
#ifndef DECOMPRESSOR_H
#define DECOMPRESSOR_H
#include <string>
#include <map>
#include "HuffmanTree.h"
#include "HuffmanNode.h"

class Decompressor {
private:
    std::string compressedFilename;
    std::string codeFilename;
    std::map<std::string, char> reverseCodeTable;
    HuffmanNode* root;
   
    std::string getBaseName(const std::string& filename);
    void buildReverseCodeTable(const std::map<char, std::string>& codes);
    HuffmanNode* buildTreeFromCodes(const std::map<char, std::string>& codes);
    void deleteTree(HuffmanNode* node);
    
    // Recursive decompression helper
    std::string decompressRound(const std::string& compressedFile, int roundNum);
    
public:
   
    Decompressor(const std::string& compressedFile, const std::string& codeFile);
  
    ~Decompressor();
   
    std::map<char, std::string> loadCodesFromFile();
  
    void decompressFile(const std::string& outputFilename);
    
    // Recursive decompression (Bonus Task)
    void recursiveDecompress(const std::string& metadataFile, const std::string& outputFilename);
};

#endif
