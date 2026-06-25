#include "Decompressor.h"
#include "HuffmanTree.h"
#include "FileManager.h"
#include <chrono>
#include <iostream>
#include <vector>
#include <iomanip>

bool Decompressor::decompress(const std::string& inputPath, const std::string& outputPath, 
                              DecompressionStats* outStats, bool quiet) {
    auto startTime = std::chrono::high_resolution_clock::now();

    // 1. Read the entire compressed file into memory
    std::vector<uint8_t> compressedData;
    if (!FileManager::readFile(inputPath, compressedData)) {
        std::cerr << "Error: Could not read compressed file " << inputPath << "\n";
        return false;
    }

    size_t offset = 0;
    
    // Check minimum size (4 bytes magic + 8 bytes size + 4 bytes CRC + 2 bytes table size)
    if (compressedData.size() < 18) {
        std::cerr << "Error: Compressed file is too small to be valid.\n";
        return false;
    }

    // Verify magic number "HFMN"
    if (compressedData[0] != 'H' || compressedData[1] != 'F' || compressedData[2] != 'M' || compressedData[3] != 'N') {
        std::cerr << "Error: Invalid magic number. Not a valid .huff file.\n";
        return false;
    }
    offset += 4;

    // Read original size
    uint64_t originalSize = 0;
    std::copy(compressedData.begin() + offset, compressedData.begin() + offset + sizeof(uint64_t), reinterpret_cast<uint8_t*>(&originalSize));
    offset += sizeof(uint64_t);

    // Read checksum
    uint32_t expectedChecksum = 0;
    std::copy(compressedData.begin() + offset, compressedData.begin() + offset + sizeof(uint32_t), reinterpret_cast<uint8_t*>(&expectedChecksum));
    offset += sizeof(uint32_t);

    // Read table size
    uint16_t tableSize = 0;
    std::copy(compressedData.begin() + offset, compressedData.begin() + offset + sizeof(uint16_t), reinterpret_cast<uint8_t*>(&tableSize));
    offset += sizeof(uint16_t);

    // Validate table size bounds
    if (compressedData.size() < offset + tableSize * 5) {
        std::cerr << "Error: Corrupted file header (frequency table mismatch).\n";
        return false;
    }

    // Read table entries
    std::vector<std::pair<uint8_t, uint32_t>> table;
    table.reserve(tableSize);
    for (uint16_t i = 0; i < tableSize; ++i) {
        uint8_t ch = compressedData[offset++];
        uint32_t freq = 0;
        std::copy(compressedData.begin() + offset, compressedData.begin() + offset + sizeof(uint32_t), reinterpret_cast<uint8_t*>(&freq));
        offset += sizeof(uint32_t);
        table.push_back({ch, freq});
    }

    std::vector<uint8_t> restoredData;
    restoredData.resize(originalSize);

    if (originalSize > 0) {
        // Rebuild Huffman Tree
        HuffmanTree tree;
        tree.buildFromTable(table);
        const Node* root = tree.getRoot();
        if (!root) {
            std::cerr << "Error: Failed to rebuild Huffman tree.\n";
            return false;
        }

        // Decode bitstream
        const Node* current = root;
        uint64_t bytesDecoded = 0;

        const uint8_t* compressedPtr = &compressedData[offset];
        const uint8_t* compressedEnd = &compressedData[0] + compressedData.size();
        uint8_t* restoredPtr = restoredData.data();

        uint32_t bitBuffer = 0;
        int bitsAvailable = 0;

        while (bytesDecoded < originalSize) {
            size_t bytesLeft = compressedEnd - compressedPtr;
            if (bytesLeft >= 4) {
                bitBuffer = (static_cast<uint32_t>(compressedPtr[0]) << 24) |
                            (static_cast<uint32_t>(compressedPtr[1]) << 16) |
                            (static_cast<uint32_t>(compressedPtr[2]) << 8)  |
                             static_cast<uint32_t>(compressedPtr[3]);
                compressedPtr += 4;
                bitsAvailable = 32;
            } else if (bytesLeft > 0) {
                bitBuffer = 0;
                for (size_t b = 0; b < bytesLeft; ++b) {
                    bitBuffer |= (static_cast<uint32_t>(compressedPtr[b]) << (24 - b * 8));
                }
                compressedPtr += bytesLeft;
                bitsAvailable = static_cast<int>(bytesLeft * 8);
            } else {
                std::cerr << "Error: Incomplete bitstream. Decoded " << bytesDecoded 
                          << " of " << originalSize << " bytes.\n";
                return false;
            }

            while (bitsAvailable > 0 && bytesDecoded < originalSize) {
                bool bit = (bitBuffer & 0x80000000) != 0;
                bitBuffer <<= 1;
                bitsAvailable--;

                current = bit ? current->right : current->left;
                if (!current->left) {
                    *restoredPtr++ = current->character;
                    bytesDecoded++;
                    current = root;
                }
            }
        }
    }

    // Verify integrity using CRC-32
    uint32_t actualChecksum = FileManager::calculateCRC32(restoredData);
    if (actualChecksum != expectedChecksum) {
        std::cerr << "Error: Integrity check failed. Checksum mismatch!\n";
        return false;
    }

    // Write output file
    if (!FileManager::writeFile(outputPath, restoredData)) {
        std::cerr << "Error: Could not write restored file " << outputPath << "\n";
        return false;
    }

    auto endTime = std::chrono::high_resolution_clock::now();

    double elapsedMs = std::chrono::duration<double, std::milli>(endTime - startTime).count();

    if (!quiet) {
        std::cout << "Decompression Successful\n";
        std::cout << "Output Verified\n";
        std::cout << std::dec << "Time Taken: " << static_cast<uint64_t>(elapsedMs) << " ms\n";
    }

    if (outStats) {
        outStats->timeTakenMs = elapsedMs;
        outStats->integrityPassed = true;
    }

    return true;
}
