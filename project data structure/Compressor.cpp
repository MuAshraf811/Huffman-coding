#include "Compressor.h"
#include <fstream>
#include <iostream>
#include <iomanip>
#include <cstring>
#include <sys/stat.h>

const int BUFFER_SIZE = 1024 * 1024; // 1MB buffer
const double MIN_COMPRESSION_GAIN = 0.01; // 1% minimum gain to continue

Compressor::Compressor(const std::string& filename)
    : inputFilename(filename), huffmanTree(nullptr) {
}

Compressor::~Compressor() {
    if (huffmanTree != nullptr) {
        delete huffmanTree;
    }
}

std::string Compressor::getBaseName(const std::string& filename) {
    size_t lastDot = filename.find_last_of('.');
    if (lastDot != std::string::npos) {
        return filename.substr(0, lastDot);
    }
    return filename;
}

long Compressor::getFileSize(const std::string& filename) {
    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        return -1;
    }
    long size = file.tellg();
    file.close();
    return size;
}

bool Compressor::shouldCompressAgain(long previousSize, long currentSize) {
    if (currentSize >= previousSize) {
        return false; // No reduction
    }
    
    double compressionRatio = 1.0 - (double)currentSize / previousSize;
    return compressionRatio >= MIN_COMPRESSION_GAIN;
}

void Compressor::buildFrequencyTable() {
    std::ifstream inFile(inputFilename, std::ios::binary);

    if (!inFile.is_open()) {
        std::cerr << "Error: Cannot open file '" << inputFilename << "'" << std::endl;
        exit(1);
    }

    std::cout << "Reading file and building frequency table..." << std::endl;

    frequencies.clear();
    char* buffer = new char[BUFFER_SIZE];

    while (inFile.read(buffer, BUFFER_SIZE) || inFile.gcount() > 0) {
        std::streamsize bytesRead = inFile.gcount();
        for (std::streamsize i = 0; i < bytesRead; ++i) {
            frequencies[buffer[i]]++;
        }
    }

    delete[] buffer;
    inFile.close();

    if (frequencies.empty()) {
        std::cerr << "Error: File is empty or contains no valid characters" << std::endl;
        exit(1);
    }

    std::cout << "Frequency table built successfully." << std::endl;
}

void Compressor::displayFrequencies() const {
    unsigned long long total = 0;
    for (const auto& pair : frequencies) {
        total += pair.second;
    }

    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "CHARACTER FREQUENCY TABLE" << std::endl;
    std::cout << std::string(60, '=') << std::endl;
    std::cout << std::left << std::setw(15) << "Character"
        << std::setw(15) << "Frequency"
        << "Percentage" << std::endl;
    std::cout << std::string(60, '-') << std::endl;

    for (const auto& pair : frequencies) {
        char ch = pair.first;
        unsigned freq = pair.second;

        std::string displayChar;
        if (ch == '\n') displayChar = "\\n (newline)";
        else if (ch == '\t') displayChar = "\\t (tab)";
        else if (ch == ' ') displayChar = "(space)";
        else displayChar = ch;

        double percentage = (static_cast<double>(freq) / total) * 100.0;

        std::cout << std::left << std::setw(15) << displayChar
            << std::setw(15) << freq
            << std::fixed << std::setprecision(2) << percentage << "%" << std::endl;
    }

    std::cout << std::string(60, '-') << std::endl;
    std::cout << "Total characters: " << total << std::endl;
    std::cout << std::string(60, '=') << std::endl << std::endl;
}

void Compressor::buildHuffmanTree() {
    std::cout << "Building Huffman tree..." << std::endl;
    if (huffmanTree != nullptr) {
        delete huffmanTree;
    }
    huffmanTree = new HuffmanTree();
    huffmanTree->buildTree(frequencies);
    std::cout << "Huffman tree built successfully." << std::endl;
}

void Compressor::generateCodes() {
    std::cout << "Generating Huffman codes..." << std::endl;
    huffmanTree->generateCodes();
    huffmanTree->displayCodes();
}

void Compressor::saveCodeFile() {
    std::string codeFilename = getBaseName(inputFilename) + ".cod";
    std::ofstream codeFile(codeFilename);

    if (!codeFile.is_open()) {
        std::cerr << "Error: Cannot create code file '" << codeFilename << "'" << std::endl;
        exit(1);
    }

    std::cout << "Saving codes to " << codeFilename << "..." << std::endl;

    std::map<char, std::string> codes = huffmanTree->getCodes();

    for (const auto& pair : codes) {
        if (pair.first == '\n') {
            codeFile << "\\n " << pair.second << std::endl;
        }
        else if (pair.first == '\t') {
            codeFile << "\\t " << pair.second << std::endl;
        }
        else if (pair.first == ' ') {
            codeFile << "\\s " << pair.second << std::endl;
        }
        else if (pair.first == '\\') {
            codeFile << "\\\\ " << pair.second << std::endl;
        }
        else {
            codeFile << pair.first << " " << pair.second << std::endl;
        }
    }

    codeFile.close();
    std::cout << "Code file saved successfully." << std::endl;
}

void Compressor::writeBit(unsigned char& byte, int& bitPos, char bit, std::ofstream& outFile) {
    if (bit == '1') {
        byte |= (1 << (7 - bitPos));
    }
    bitPos++;

    if (bitPos == 8) {
        outFile.write(reinterpret_cast<char*>(&byte), 1);
        byte = 0;
        bitPos = 0;
    }
}

void Compressor::compressFile() {
    std::string compressedFilename = getBaseName(inputFilename) + ".com";

    std::ifstream inFile(inputFilename, std::ios::binary);
    std::ofstream outFile(compressedFilename, std::ios::binary);

    if (!inFile.is_open() || !outFile.is_open()) {
        std::cerr << "Error: Cannot open files for compression" << std::endl;
        exit(1);
    }

    std::cout << "Compressing file..." << std::endl;

    std::map<char, std::string> codes = huffmanTree->getCodes();

    // Write header: number of unique characters (1 byte is enough for 256 max)
    unsigned char numChars = codes.size();
    outFile.write(reinterpret_cast<char*>(&numChars), 1);

    // Write codes to file header in compact format
    for (const auto& pair : codes) {
        outFile.write(&pair.first, 1);
        unsigned char codeLen = pair.second.length();
        outFile.write(reinterpret_cast<char*>(&codeLen), 1);
        
        // Pack the code bits into bytes
        unsigned char byte = 0;
        int bitPos = 0;
        for (char bit : pair.second) {
            if (bit == '1') {
                byte |= (1 << (7 - bitPos));
            }
            bitPos++;
            if (bitPos == 8) {
                outFile.write(reinterpret_cast<char*>(&byte), 1);
                byte = 0;
                bitPos = 0;
            }
        }
        // Write remaining bits if any
        if (bitPos > 0) {
            outFile.write(reinterpret_cast<char*>(&byte), 1);
        }
    }

    // Write number of characters in original file (use 4 bytes instead of 8)
    unsigned int totalChars = 0;
    for (const auto& pair : frequencies) {
        totalChars += pair.second;
    }
    outFile.write(reinterpret_cast<char*>(&totalChars), sizeof(unsigned int));

    // Compress data
    char* buffer = new char[BUFFER_SIZE];
    unsigned char byte = 0;
    int bitPos = 0;

    inFile.clear();
    inFile.seekg(0);

    while (inFile.read(buffer, BUFFER_SIZE) || inFile.gcount() > 0) {
        std::streamsize bytesRead = inFile.gcount();
        for (std::streamsize i = 0; i < bytesRead; ++i) {
            std::string code = codes[buffer[i]];
            for (char bit : code) {
                writeBit(byte, bitPos, bit, outFile);
            }
        }
    }

    // Write last byte if not complete
    if (bitPos > 0) {
        outFile.write(reinterpret_cast<char*>(&byte), 1);
    }

    delete[] buffer;
    inFile.close();
    outFile.close();

    std::cout << "File compressed successfully to " << compressedFilename << std::endl;
}

std::string Compressor::compressRound(const std::string& inputFile, int roundNum) {
    std::cout << "\n--- Compression Round " << roundNum << " ---" << std::endl;
    
    // Update input filename for this round
    inputFilename = inputFile;
    
    // Perform compression steps
    buildFrequencyTable();
    buildHuffmanTree();
    huffmanTree->generateCodes();
    compressFile();
    
    return getBaseName(inputFile) + ".com";
}

void Compressor::recursiveCompress() {
    std::cout << "\n" << std::string(70, '=') << std::endl;
    std::cout << "RECURSIVE COMPRESSION MODE (Up to 5 rounds)" << std::endl;
    std::cout << std::string(70, '=') << std::endl;
    
    std::string originalFile = inputFilename;
    std::string currentFile = originalFile;
    std::vector<std::string> compressedFiles;
    std::vector<long> fileSizes;
    
    // Get original file size
    long originalSize = getFileSize(originalFile);
    fileSizes.push_back(originalSize);
    
    std::cout << "Original file: " << originalFile << std::endl;
    std::cout << "Original size: " << originalSize << " bytes" << std::endl;
    
    int actualRounds = 0;
    const int MAX_ROUNDS = 5;
    
    // Perform up to 5 compression rounds
    for (int round = 1; round <= MAX_ROUNDS; ++round) {
        std::string compressedFile = compressRound(currentFile, round);
        compressedFiles.push_back(compressedFile);
        
        long compressedSize = getFileSize(compressedFile);
        fileSizes.push_back(compressedSize);
        
        double roundRatio = (1.0 - (double)compressedSize / fileSizes[round - 1]) * 100.0;
        double overallRatio = (1.0 - (double)compressedSize / originalSize) * 100.0;
        
        std::cout << "Round " << round << " size: " << compressedSize << " bytes";
        std::cout << " (Round reduction: " << std::fixed << std::setprecision(2) << roundRatio << "%";
        std::cout << ", Overall: " << overallRatio << "%)" << std::endl;
        
        actualRounds = round;
        
        // Check if we should continue
        if (!shouldCompressAgain(fileSizes[round - 1], compressedSize)) {
            std::cout << "\nStopping: Compression gain below threshold or file size increased." << std::endl;
            break;
        }
        
        // Use compressed file as input for next round
        currentFile = compressedFile;
    }
    
    // Save metadata file with number of compression rounds
    std::string metadataFile = getBaseName(originalFile) + ".meta";
    std::ofstream metaFile(metadataFile);
    
    if (metaFile.is_open()) {
        metaFile << "RECURSIVE_COMPRESSION_ROUNDS=" << actualRounds << std::endl;
        metaFile << "ORIGINAL_FILE=" << originalFile << std::endl;
        metaFile << "ORIGINAL_SIZE=" << originalSize << std::endl;
        metaFile << "FINAL_SIZE=" << fileSizes[actualRounds] << std::endl;
        
        for (int i = 0; i < actualRounds; ++i) {
            metaFile << "ROUND_" << (i + 1) << "_FILE=" << compressedFiles[i] << std::endl;
            metaFile << "ROUND_" << (i + 1) << "_SIZE=" << fileSizes[i + 1] << std::endl;
        }
        
        metaFile.close();
        std::cout << "\nMetadata saved to: " << metadataFile << std::endl;
    }
    
    // Display summary
    std::cout << "\n" << std::string(70, '=') << std::endl;
    std::cout << "RECURSIVE COMPRESSION SUMMARY" << std::endl;
    std::cout << std::string(70, '=') << std::endl;
    std::cout << "Total rounds performed: " << actualRounds << std::endl;
    std::cout << "Original size: " << originalSize << " bytes" << std::endl;
    std::cout << "Final size: " << fileSizes[actualRounds] << " bytes" << std::endl;
    
    double finalRatio = (1.0 - (double)fileSizes[actualRounds] / originalSize) * 100.0;
    std::cout << "Overall compression ratio: " << std::fixed << std::setprecision(2) << finalRatio << "%" << std::endl;
    std::cout << "Space saved: " << (originalSize - fileSizes[actualRounds]) << " bytes" << std::endl;
    std::cout << std::string(70, '=') << std::endl;
}

std::map<char, unsigned> Compressor::getFrequencies() const {
    return frequencies;
}
