#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <iomanip>
#include "Compressor.h"
#include "Decompressor.h"

void displayUsage() {
    std::cout << "\n=== Huffman Compression Tool ===" << std::endl;
    std::cout << "\nUsage:" << std::endl;
    std::cout << "  Compress (single):    ./program compress <filename>" << std::endl;
    std::cout << "  Compress (recursive): ./program rcompress <filename>" << std::endl;
    std::cout << "  Decompress (single):  ./program decompress <compressed_file> <code_file>" << std::endl;
    std::cout << "  Decompress (recursive): ./program rdecompress <metadata_file> <output_file>" << std::endl;
    std::cout << "\nExamples:" << std::endl;
    std::cout << "  ./program compress input.txt" << std::endl;
    std::cout << "  ./program rcompress input.txt" << std::endl;
    std::cout << "  ./program decompress input.com input.cod" << std::endl;
    std::cout << "  ./program rdecompress input.meta output.txt" << std::endl;
}

void compressFile(const std::string& filename) {
    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "COMPRESSION MODE" << std::endl;
    std::cout << std::string(60, '=') << std::endl;
    std::cout << "Input file: " << filename << std::endl << std::endl;

    Compressor compressor(filename);
    
    compressor.buildFrequencyTable();
    compressor.displayFrequencies();
    compressor.buildHuffmanTree();
    compressor.generateCodes();
    compressor.saveCodeFile();
    compressor.compressFile();

    // Get file sizes for comparison
    std::ifstream originalFile(filename, std::ios::binary | std::ios::ate);
    std::string compressedFilename = filename.substr(0, filename.find_last_of('.')) + ".com";
    std::ifstream compressedFile(compressedFilename, std::ios::binary | std::ios::ate);

    if (originalFile.is_open() && compressedFile.is_open()) {
        long originalSize = originalFile.tellg();
        long compressedSize = compressedFile.tellg();
        double ratio = (1.0 - (double)compressedSize / originalSize) * 100.0;

        std::cout << "\n" << std::string(60, '-') << std::endl;
        std::cout << "Compression Statistics:" << std::endl;
        std::cout << "  Original size:    " << originalSize << " bytes" << std::endl;
        std::cout << "  Compressed size:  " << compressedSize << " bytes" << std::endl;
        std::cout << "  Compression ratio: " << std::fixed << std::setprecision(2) << ratio << "%" << std::endl;
        std::cout << "  Space saved:      " << (originalSize - compressedSize) << " bytes" << std::endl;
        std::cout << std::string(60, '-') << std::endl;
    }

    std::cout << "Compression completed successfully!" << std::endl << std::endl;
}

void recursiveCompressFile(const std::string& filename) {
    Compressor compressor(filename);
    compressor.recursiveCompress();
}

void decompressFile(const std::string& compressedFile, const std::string& codeFile) {
    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "DECOMPRESSION MODE" << std::endl;
    std::cout << std::string(60, '=') << std::endl;
    std::cout << "Compressed file: " << compressedFile << std::endl;
    std::cout << "Code file: " << codeFile << std::endl << std::endl;

    Decompressor decompressor(compressedFile, codeFile);
    std::map<char, std::string> codes = decompressor.loadCodesFromFile();

    std::string outputFilename = "output.txt";
    decompressor.decompressFile(outputFilename);

    std::cout << "\nDecompression completed successfully!" << std::endl;
    std::cout << "Output written to: " << outputFilename << std::endl << std::endl;
}

void recursiveDecompressFile(const std::string& metadataFile, const std::string& outputFile) {
    Decompressor decompressor("", "");
    decompressor.recursiveDecompress(metadataFile, outputFile);
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        displayUsage();
        return 1;
    }

    std::string mode = argv[1];

    if (mode == "compress") {
        if (argc != 3) {
            std::cerr << "Error: Compress mode requires input filename" << std::endl;
            displayUsage();
            return 1;
        }
        std::string inputFile = argv[2];

        std::ifstream testFile(inputFile);
        if (!testFile.is_open()) {
            std::cerr << "Error: Cannot open file '" << inputFile << "'" << std::endl;
            return 1;
        }
        testFile.close();

        compressFile(inputFile);
    }
    else if (mode == "rcompress") {
        if (argc != 3) {
            std::cerr << "Error: Recursive compress mode requires input filename" << std::endl;
            displayUsage();
            return 1;
        }
        std::string inputFile = argv[2];

        std::ifstream testFile(inputFile);
        if (!testFile.is_open()) {
            std::cerr << "Error: Cannot open file '" << inputFile << "'" << std::endl;
            return 1;
        }
        testFile.close();

        recursiveCompressFile(inputFile);
    }
    else if (mode == "decompress") {
        if (argc != 4) {
            std::cerr << "Error: Decompress mode requires compressed file and code file" << std::endl;
            displayUsage();
            return 1;
        }
        std::string compressedFile = argv[2];
        std::string codeFile = argv[3];

        std::ifstream testCompressed(compressedFile);
        std::ifstream testCode(codeFile);
        if (!testCompressed.is_open()) {
            std::cerr << "Error: Cannot open compressed file '" << compressedFile << "'" << std::endl;
            return 1;
        }
        if (!testCode.is_open()) {
            std::cerr << "Error: Cannot open code file '" << codeFile << "'" << std::endl;
            return 1;
        }
        testCompressed.close();
        testCode.close();

        decompressFile(compressedFile, codeFile);
    }
    else if (mode == "rdecompress") {
        if (argc != 4) {
            std::cerr << "Error: Recursive decompress mode requires metadata file and output filename" << std::endl;
            displayUsage();
            return 1;
        }
        std::string metadataFile = argv[2];
        std::string outputFile = argv[3];

        std::ifstream testMeta(metadataFile);
        if (!testMeta.is_open()) {
            std::cerr << "Error: Cannot open metadata file '" << metadataFile << "'" << std::endl;
            return 1;
        }
        testMeta.close();

        recursiveDecompressFile(metadataFile, outputFile);
    }
    else {
        std::cerr << "Error: Unknown mode '" << mode << "'" << std::endl;
        displayUsage();
        return 1;
    }

    return 0;
}
