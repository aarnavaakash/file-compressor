#include "Compressor.h"
#include "HuffmanTree.h"
#include "BitWriter.h"
#include "FileManager.h"
#include <chrono>
#include <fstream>
#include <iostream>
#include <array>
#include <vector>
#include <iomanip>

bool Compressor::compress(const std::string& inputPath, const std::string& outputPath, 
                          bool showStats, bool visualizeTree, CompressionStats* outStats, bool quiet) {
    auto startTime = std::chrono::high_resolution_clock::now();

    // 1. Read input file
    std::vector<uint8_t> inputData;
    if (!FileManager::readFile(inputPath, inputData)) {
        std::cerr << "Error: Could not read input file " << inputPath << "\n";
        return false;
    }

    uint64_t originalSize = inputData.size();

    // 2. Count frequencies
    std::array<uint32_t, 256> frequencies{};
    for (uint8_t byte : inputData) {
        frequencies[byte]++;
    }

    // 3. Build tree
    HuffmanTree tree;
    tree.build(frequencies);

    // 4. Compute fast codes
    struct FastCode {
        uint64_t bits = 0;
        uint8_t length = 0;
    };
    std::array<FastCode, 256> fastCodes{};
    uint16_t uniqueChars = 0;
    std::vector<std::pair<uint8_t, uint32_t>> tableEntries;

    for (int i = 0; i < 256; ++i) {
        if (frequencies[i] > 0) {
            uniqueChars++;
            tableEntries.push_back({static_cast<uint8_t>(i), frequencies[i]});
            
            const std::string& code = tree.getCodes()[i];
            if (!code.empty()) {
                fastCodes[i].length = static_cast<uint8_t>(code.length());
                for (char ch : code) {
                    fastCodes[i].bits = (fastCodes[i].bits << 1) | (ch == '1' ? 1 : 0);
                }
            }
        }
    }

    // 5. Open output stream
    std::ofstream outFile(outputPath, std::ios::binary);
    if (!outFile.is_open()) {
        std::cerr << "Error: Could not open output file " << outputPath << "\n";
        return false;
    }

    // 6. Write Header
    // Magic number: "HFMN"
    outFile.write("HFMN", 4);
    
    // Original size (uint64_t)
    outFile.write(reinterpret_cast<const char*>(&originalSize), sizeof(originalSize));
    
    // CRC-32 Checksum (uint32_t)
    uint32_t checksum = FileManager::calculateCRC32(inputData);
    outFile.write(reinterpret_cast<const char*>(&checksum), sizeof(checksum));
    
    // Table Size (uint16_t)
    outFile.write(reinterpret_cast<const char*>(&uniqueChars), sizeof(uniqueChars));
    
    // Table Entries
    for (const auto& entry : tableEntries) {
        outFile.write(reinterpret_cast<const char*>(&entry.first), sizeof(entry.first));
        outFile.write(reinterpret_cast<const char*>(&entry.second), sizeof(entry.second));
    }

    // 7. Write encoded bitstream
    if (originalSize > 0) {
        BitWriter writer(outFile);
        for (uint8_t byte : inputData) {
            const auto& fc = fastCodes[byte];
            writer.writeBits(fc.bits, fc.length);
        }
        writer.flush();
    }

    outFile.close();

    auto endTime = std::chrono::high_resolution_clock::now();

    double elapsedMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();

    uint64_t compressedSize = FileManager::getFileSize(outputPath);
    double ratio = originalSize > 0 ? (1.0 - static_cast<double>(compressedSize) / originalSize) * 100.0 : 0.0;

    if (!quiet) {
        if (showStats) {
            double entropy = tree.getEntropy(frequencies, originalSize);
            double avgCodeLength = tree.getAverageCodeLength(frequencies, originalSize);

            std::cout << "\n================ Compression Statistics ================\n";
            std::cout << "Original Size:    " << FileManager::formatSize(originalSize) << " (" << originalSize << " bytes)\n";
            std::cout << "Compressed Size:  " << FileManager::formatSize(compressedSize) << " (" << compressedSize << " bytes)\n";
            std::cout << "Compression Ratio: " << std::fixed << std::setprecision(1) << ratio << "%\n";
            std::cout << "Time Taken:       " << std::fixed << std::setprecision(2) << elapsedMs << " ms\n";
            std::cout << "Entropy:          " << std::fixed << std::setprecision(4) << entropy << " bits/symbol\n";
            std::cout << "Avg Code Length:  " << std::fixed << std::setprecision(4) << avgCodeLength << " bits/symbol\n";
            std::cout << "Unique Symbols:   " << uniqueChars << "\n";
            std::cout << "========================================================\n\n";
        } else {
            std::cout << "Original Size: " << FileManager::formatSize(originalSize) << "\n";
            std::cout << "Compressed Size: " << FileManager::formatSize(compressedSize) << "\n";
            std::cout << "Compression Ratio: " << std::fixed << std::setprecision(1) << ratio << "%\n";
            std::cout << "Time Taken: " << static_cast<uint64_t>(elapsedMs) << " ms\n";
        }

        if (visualizeTree) {
            std::cout << "Huffman Tree Visualization:\n";
            tree.visualize();
            std::cout << "\n";
        }
    }

    if (outStats) {
        outStats->originalSize = originalSize;
        outStats->compressedSize = compressedSize;
        outStats->compressionRatio = ratio;
        outStats->timeTakenMs = elapsedMs;
        outStats->entropy = tree.getEntropy(frequencies, originalSize);
        outStats->avgCodeLength = tree.getAverageCodeLength(frequencies, originalSize);
    }

    return true;
}
