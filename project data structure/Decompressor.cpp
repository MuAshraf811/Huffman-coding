#include "Decompressor.h"
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>

Decompressor::Decompressor(const std::string& compressedFile, const std::string& codeFile)
    : compressedFilename(compressedFile), codeFilename(codeFile), root(nullptr) {
}

Decompressor::~Decompressor() {
    deleteTree(root);
}

void Decompressor::deleteTree(HuffmanNode* node) {
    if (node == nullptr) return;
    deleteTree(node->left);
    deleteTree(node->right);
    delete node;
}

std::string Decompressor::getBaseName(const std::string& filename) {
    size_t lastDot = filename.find_last_of('.');
    if (lastDot != std::string::npos) {
        return filename.substr(0, lastDot);
    }
    return filename;
}

std::map<char, std::string> Decompressor::loadCodesFromFile() {
    std::map<char, std::string> codes;
    std::ifstream codeFile(codeFilename);

    if (!codeFile.is_open()) {
        std::cerr << "Error: Cannot open code file '" << codeFilename << "'" << std::endl;
        exit(1);
    }

    std::cout << "Loading codes from " << codeFilename << "..." << std::endl;

    std::string line;
    while (std::getline(codeFile, line)) {
        if (line.empty()) continue;

        size_t spacePos = line.find(' ');
        if (spacePos == std::string::npos) continue;

        std::string charPart = line.substr(0, spacePos);
        std::string code = line.substr(spacePos + 1);

        char ch;
        if (charPart == "\\n") {
            ch = '\n';
        }
        else if (charPart == "\\t") {
            ch = '\t';
        }
        else if (charPart == "\\s") {
            ch = ' ';
        }
        else if (charPart == "\\\\") {
            ch = '\\';
        }
        else {
            ch = charPart[0];
        }

        codes[ch] = code;
    }

    codeFile.close();
    std::cout << "Codes loaded successfully. Total codes: " << codes.size() << std::endl;

    return codes;
}

HuffmanNode* Decompressor::buildTreeFromCodes(const std::map<char, std::string>& codes) {
    HuffmanNode* root = new HuffmanNode('\0', 0);

    for (const auto& pair : codes) {
        char ch = pair.first;
        std::string code = pair.second;

        HuffmanNode* current = root;
        for (char bit : code) {
            if (bit == '0') {
                if (current->left == nullptr) {
                    current->left = new HuffmanNode('\0', 0);
                }
                current = current->left;
            }
            else {
                if (current->right == nullptr) {
                    current->right = new HuffmanNode('\0', 0);
                }
                current = current->right;
            }
        }
        current->data = ch;
    }

    return root;
}

void Decompressor::decompressFile(const std::string& outputFilename) {
    std::ifstream inFile(compressedFilename, std::ios::binary);
    std::ofstream outFile(outputFilename, std::ios::binary);

    if (!inFile.is_open() || !outFile.is_open()) {
        std::cerr << "Error: Cannot open files for decompression" << std::endl;
        exit(1);
    }

    std::cout << "Decompressing file..." << std::endl;

    // Read header: number of unique characters
    unsigned char numChars;
    inFile.read(reinterpret_cast<char*>(&numChars), 1);

    // Read codes from file header
    std::map<char, std::string> codes;
    for (int i = 0; i < numChars; ++i) {
        char ch;
        inFile.read(&ch, 1);

        unsigned char codeLen;
        inFile.read(reinterpret_cast<char*>(&codeLen), 1);

        // Read packed bits
        int bytesToRead = (codeLen + 7) / 8;
        std::string code = "";
        
        for (int j = 0; j < bytesToRead; ++j) {
            unsigned char byte;
            inFile.read(reinterpret_cast<char*>(&byte), 1);
            
            int bitsInThisByte = (j == bytesToRead - 1 && codeLen % 8 != 0) ? (codeLen % 8) : 8;
            for (int k = 0; k < bitsInThisByte; ++k) {
                code += ((byte >> (7 - k)) & 1) ? '1' : '0';
            }
        }

        codes[ch] = code;
    }

    // Read total number of characters
    unsigned int totalChars;
    inFile.read(reinterpret_cast<char*>(&totalChars), sizeof(unsigned int));

    // Build Huffman tree from codes
    if (root != nullptr) {
        deleteTree(root);
    }
    root = buildTreeFromCodes(codes);

    // Decompress data
    HuffmanNode* current = root;
    unsigned int charsDecoded = 0;
    unsigned char byte;

    while (inFile.read(reinterpret_cast<char*>(&byte), 1)) {
        for (int i = 7; i >= 0; --i) {
            if (charsDecoded >= totalChars) break;

            bool bit = (byte >> i) & 1;

            if (bit) {
                current = current->right;
            }
            else {
                current = current->left;
            }

            if (current->isLeaf()) {
                outFile.put(current->data);
                charsDecoded++;
                current = root;
            }
        }

        if (charsDecoded >= totalChars) break;
    }

    inFile.close();
    outFile.close();

    std::cout << "File decompressed successfully to " << outputFilename << std::endl;
    std::cout << "Total characters decoded: " << charsDecoded << std::endl;
}

std::string Decompressor::decompressRound(const std::string& compressedFile, int roundNum) {
    std::cout << "\n--- Decompression Round " << roundNum << " ---" << std::endl;
    
    compressedFilename = compressedFile;
    
    // Output to temporary file for intermediate rounds
    std::string outputFile = getBaseName(compressedFile) + "_decompressed.tmp";
    
    std::ifstream inFile(compressedFilename, std::ios::binary);
    std::ofstream outFile(outputFile, std::ios::binary);

    if (!inFile.is_open() || !outFile.is_open()) {
        std::cerr << "Error: Cannot open files for decompression round " << roundNum << std::endl;
        exit(1);
    }

    std::cout << "Decompressing: " << compressedFile << std::endl;

    // Read header
    unsigned char numChars;
    inFile.read(reinterpret_cast<char*>(&numChars), 1);

    std::map<char, std::string> codes;
    for (int i = 0; i < numChars; ++i) {
        char ch;
        inFile.read(&ch, 1);

        unsigned char codeLen;
        inFile.read(reinterpret_cast<char*>(&codeLen), 1);

        // Read packed bits
        int bytesToRead = (codeLen + 7) / 8;
        std::string code = "";
        
        for (int j = 0; j < bytesToRead; ++j) {
            unsigned char byte;
            inFile.read(reinterpret_cast<char*>(&byte), 1);
            
            int bitsInThisByte = (j == bytesToRead - 1 && codeLen % 8 != 0) ? (codeLen % 8) : 8;
            for (int k = 0; k < bitsInThisByte; ++k) {
                code += ((byte >> (7 - k)) & 1) ? '1' : '0';
            }
        }

        codes[ch] = code;
    }

    unsigned int totalChars;
    inFile.read(reinterpret_cast<char*>(&totalChars), sizeof(unsigned int));

    if (root != nullptr) {
        deleteTree(root);
    }
    root = buildTreeFromCodes(codes);

    HuffmanNode* current = root;
    unsigned int charsDecoded = 0;
    unsigned char byte;

    while (inFile.read(reinterpret_cast<char*>(&byte), 1)) {
        for (int i = 7; i >= 0; --i) {
            if (charsDecoded >= totalChars) break;

            bool bit = (byte >> i) & 1;

            if (bit) {
                current = current->right;
            }
            else {
                current = current->left;
            }

            if (current->isLeaf()) {
                outFile.put(current->data);
                charsDecoded++;
                current = root;
            }
        }

        if (charsDecoded >= totalChars) break;
    }

    inFile.close();
    outFile.close();

    std::cout << "Round " << roundNum << " complete. Output: " << outputFile << std::endl;
    
    return outputFile;
}

void Decompressor::recursiveDecompress(const std::string& metadataFile, const std::string& outputFilename) {
    std::cout << "\n" << std::string(70, '=') << std::endl;
    std::cout << "RECURSIVE DECOMPRESSION MODE" << std::endl;
    std::cout << std::string(70, '=') << std::endl;
    
    // Read metadata file
    std::ifstream metaFile(metadataFile);
    if (!metaFile.is_open()) {
        std::cerr << "Error: Cannot open metadata file '" << metadataFile << "'" << std::endl;
        exit(1);
    }
    
    int rounds = 0;
    std::string originalFile;
    std::vector<std::string> compressedFiles;
    
    std::string line;
    while (std::getline(metaFile, line)) {
        if (line.find("RECURSIVE_COMPRESSION_ROUNDS=") == 0) {
            rounds = std::stoi(line.substr(29));
        }
        else if (line.find("ORIGINAL_FILE=") == 0) {
            originalFile = line.substr(14);
        }
        else if (line.find("ROUND_") == 0 && line.find("_FILE=") != std::string::npos) {
            size_t pos = line.find("_FILE=");
            compressedFiles.push_back(line.substr(pos + 6));
        }
    }
    metaFile.close();
    
    std::cout << "Metadata loaded:" << std::endl;
    std::cout << "  Total compression rounds: " << rounds << std::endl;
    std::cout << "  Original file: " << originalFile << std::endl;
    
    if (rounds == 0 || compressedFiles.empty()) {
        std::cerr << "Error: Invalid metadata file" << std::endl;
        exit(1);
    }
    
    // Decompress in reverse order (from most compressed to least compressed)
    std::string currentFile = compressedFiles[rounds - 1];
    
    for (int round = rounds; round >= 1; --round) {
        if (round == 1) {
            // Last round: decompress to final output file
            compressedFilename = currentFile;
            decompressFile(outputFilename);
        }
        else {
            // Intermediate rounds
            currentFile = decompressRound(currentFile, rounds - round + 1);
        }
    }
    
    std::cout << "\n" << std::string(70, '=') << std::endl;
    std::cout << "RECURSIVE DECOMPRESSION COMPLETE" << std::endl;
    std::cout << std::string(70, '=') << std::endl;
    std::cout << "Total decompression rounds: " << rounds << std::endl;
    std::cout << "Final output: " << outputFilename << std::endl;
    std::cout << std::string(70, '=') << std::endl;
}
