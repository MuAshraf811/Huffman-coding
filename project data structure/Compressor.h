#pragma once
#ifndef COMPRESSOR_H
#define COMPRESSOR_H
#include <string>
#include <map>
#include <vector>
#include "HuffmanTree.h"

class Compressor {
private:
    std::string inputFilename;
    std::map<char, unsigned> frequencies;
    HuffmanTree* huffmanTree;
    
    // Helper functions
    std::string getBaseName(const std::string& filename);
    void writeBit(unsigned char& byte, int& bitPos, char bit, std::ofstream& outFile);
    
    // Recursive compression helpers
    long getFileSize(const std::string& filename);
    bool shouldCompressAgain(long previousSize, long currentSize);
    std::string compressRound(const std::string& inputFile, int roundNum);
    
public:
    // Constructor
    Compressor(const std::string& filename);
    
    // Destructor
    ~Compressor();
    
    // Read file and build frequency table
    void buildFrequencyTable();
    
    // Display frequency table
    void displayFrequencies() const;
    
    // Build Huffman tree
    void buildHuffmanTree();
    
    // Generate and display codes
    void generateCodes();
    
    // Save codes to .cod file
    void saveCodeFile();
    
    // Compress the input file to .com file
    void compressFile();
    
    // Recursive compression (Bonus Task)
    void recursiveCompress();
    
    // Get frequencies
    std::map<char, unsigned> getFrequencies() const;
};

#endif // COMPRESSOR_H
