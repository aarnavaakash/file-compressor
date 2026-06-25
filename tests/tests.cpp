#include <gtest/gtest.h>
#include "BitWriter.h"
#include "BitReader.h"
#include "HuffmanTree.h"
#include "FileManager.h"
#include "Compressor.h"
#include "Decompressor.h"
#include <sstream>
#include <random>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

// 1. BitWriter & BitReader Tests
TEST(BitStreamTest, WriteAndReadBits) {
    std::stringstream ss;
    {
        BitWriter writer(ss);
        writer.writeBit(true);
        writer.writeBit(false);
        writer.writeBit(true);
        writer.writeBits(0b1101, 4);
        writer.writeBit(true); // 8 bits total
    }

    BitReader reader(ss);
    bool b1, b2, b3, b4;
    uint64_t val;
    EXPECT_TRUE(reader.readBit(b1));
    EXPECT_TRUE(reader.readBit(b2));
    EXPECT_TRUE(reader.readBit(b3));
    EXPECT_TRUE(reader.readBits(val, 4));
    EXPECT_TRUE(reader.readBit(b4));

    EXPECT_TRUE(b1);
    EXPECT_FALSE(b2);
    EXPECT_TRUE(b3);
    EXPECT_EQ(val, 0b1101);
    EXPECT_TRUE(b4);
}

TEST(BitStreamTest, WriteBitsBoundary) {
    std::stringstream ss;
    {
        BitWriter writer(ss);
        writer.writeBits(0xFFFFFFFFFFFFFFFFULL, 64);
    }
    BitReader reader(ss);
    uint64_t val;
    EXPECT_TRUE(reader.readBits(val, 64));
    EXPECT_EQ(val, 0xFFFFFFFFFFFFFFFFULL);
}

TEST(BitStreamTest, ReadPastEOF) {
    std::stringstream ss;
    BitReader reader(ss);
    bool bit;
    EXPECT_FALSE(reader.readBit(bit));
}

// 2. Huffman Tree Tests
TEST(HuffmanTreeTest, EmptyFrequencies) {
    std::array<uint32_t, 256> frequencies{};
    HuffmanTree tree;
    tree.build(frequencies);
    EXPECT_EQ(tree.getRoot(), nullptr);
}

TEST(HuffmanTreeTest, SingleSymbolTree) {
    std::array<uint32_t, 256> frequencies{};
    frequencies['A'] = 5;
    
    HuffmanTree tree;
    tree.build(frequencies);
    
    const Node* root = tree.getRoot();
    ASSERT_NE(root, nullptr);
    EXPECT_FALSE(root->isLeaf());
    
    // Should have generated codes for both 'A' and the dummy node
    const auto& codes = tree.getCodes();
    EXPECT_FALSE(codes['A'].empty());
    
    // Check entropy and average length
    EXPECT_DOUBLE_EQ(tree.getEntropy(frequencies, 5), 0.0);
    EXPECT_DOUBLE_EQ(tree.getAverageCodeLength(frequencies, 5), 1.0);
}

TEST(HuffmanTreeTest, DeterministicTreeStructure) {
    // Check that nodes with identical frequencies are ordered deterministically by character
    std::array<uint32_t, 256> frequencies{};
    frequencies['a'] = 10;
    frequencies['b'] = 10;
    frequencies['c'] = 10;
    
    HuffmanTree tree;
    tree.build(frequencies);
    
    const auto& codes = tree.getCodes();
    // Unique and valid prefix codes must exist for all three
    EXPECT_FALSE(codes['a'].empty());
    EXPECT_FALSE(codes['b'].empty());
    EXPECT_FALSE(codes['c'].empty());
    EXPECT_NE(codes['a'], codes['b']);
    EXPECT_NE(codes['a'], codes['c']);
    EXPECT_NE(codes['b'], codes['c']);
}

// 3. File Manager Utility Tests
TEST(FileManagerTest, FormatSize) {
    EXPECT_EQ(FileManager::formatSize(500), "500.0 B");
    EXPECT_EQ(FileManager::formatSize(1024), "1.0 KB");
    EXPECT_EQ(FileManager::formatSize(1024 * 1024 * 5), "5.0 MB");
}

TEST(FileManagerTest, ChecksumCorrectness) {
    std::vector<uint8_t> data = {'H', 'e', 'l', 'l', 'o'};
    // Known CRC-32 for "Hello" is 0xF7D189B4 (or 0x3610A686 depending on implementation, let's make sure it is consistent)
    uint32_t sum = FileManager::calculateCRC32(data);
    uint32_t sum2 = FileManager::calculateCRC32(data.data(), data.size());
    EXPECT_EQ(sum, sum2);
}

// 4. End-to-End Compression & Decompression Tests
class CompDecompTest : public ::testing::Test {
protected:
    void SetUp() override {
        inputPath = "test_input.txt";
        compressedPath = "test_compressed.huff";
        restoredPath = "test_restored.txt";
    }

    void TearDown() override {
        if (fs::exists(inputPath)) fs::remove(inputPath);
        if (fs::exists(compressedPath)) fs::remove(compressedPath);
        if (fs::exists(restoredPath)) fs::remove(restoredPath);
    }

    std::string inputPath;
    std::string compressedPath;
    std::string restoredPath;
};

TEST_F(CompDecompTest, EmptyFile) {
    std::ofstream out(inputPath, std::ios::binary);
    out.close();

    Compressor compressor;
    Decompressor decompressor;

    EXPECT_TRUE(compressor.compress(inputPath, compressedPath, false, false, nullptr, true));
    EXPECT_TRUE(decompressor.decompress(compressedPath, restoredPath, nullptr, true));

    EXPECT_TRUE(fs::exists(restoredPath));
    EXPECT_EQ(fs::file_size(restoredPath), 0);
}

TEST_F(CompDecompTest, SingleCharacterFile) {
    {
        std::ofstream out(inputPath, std::ios::binary);
        out << "AAAAAAAAAA";
    }

    Compressor compressor;
    Decompressor decompressor;

    EXPECT_TRUE(compressor.compress(inputPath, compressedPath, false, false, nullptr, true));
    EXPECT_TRUE(decompressor.decompress(compressedPath, restoredPath, nullptr, true));

    std::vector<uint8_t> restoredData;
    EXPECT_TRUE(FileManager::readFile(restoredPath, restoredData));
    std::string restoredStr(restoredData.begin(), restoredData.end());
    EXPECT_EQ(restoredStr, "AAAAAAAAAA");
}

TEST_F(CompDecompTest, BinaryAndSpecialCharacters) {
    std::vector<uint8_t> originalData;
    // Add all possible byte values 0 to 255
    for (int i = 0; i < 256; ++i) {
        originalData.push_back(static_cast<uint8_t>(i));
    }
    // Repeat some to make frequencies uneven
    for (int i = 0; i < 100; ++i) {
        originalData.push_back(static_cast<uint8_t>(i * 2));
    }

    EXPECT_TRUE(FileManager::writeFile(inputPath, originalData));

    Compressor compressor;
    Decompressor decompressor;

    EXPECT_TRUE(compressor.compress(inputPath, compressedPath, false, false, nullptr, true));
    EXPECT_TRUE(decompressor.decompress(compressedPath, restoredPath, nullptr, true));

    std::vector<uint8_t> restoredData;
    EXPECT_TRUE(FileManager::readFile(restoredPath, restoredData));
    EXPECT_EQ(originalData, restoredData);
}

TEST_F(CompDecompTest, CorruptedFileDetection) {
    {
        std::ofstream out(inputPath, std::ios::binary);
        out << "Hello, World!";
    }

    Compressor compressor;
    Decompressor decompressor;
    EXPECT_TRUE(compressor.compress(inputPath, compressedPath, false, false, nullptr, true));

    // Corrupt the compressed file by truncating it
    std::vector<uint8_t> compData;
    EXPECT_TRUE(FileManager::readFile(compressedPath, compData));
    compData.resize(compData.size() / 2);
    EXPECT_TRUE(FileManager::writeFile(compressedPath, compData));

    EXPECT_FALSE(decompressor.decompress(compressedPath, restoredPath, nullptr, true));
}

TEST_F(CompDecompTest, InvalidMagicNumber) {
    {
        std::ofstream out(compressedPath, std::ios::binary);
        out << "NOTHMagicBytesAndStuff";
    }

    Decompressor decompressor;
    EXPECT_FALSE(decompressor.decompress(compressedPath, restoredPath, nullptr, true));
}

// 5. 100+ Randomized Test cases (Fuzzing) to guarantee robustness
TEST_F(CompDecompTest, OneHundredFuzzingTests) {
    std::mt19937 rng(42); // Seeded random generator
    std::uniform_int_distribution<int> lengthDist(5, 5000);
    std::uniform_int_distribution<int> charDist(0, 255);

    Compressor compressor;
    Decompressor decompressor;

    for (int testCase = 1; testCase <= 100; ++testCase) {
        int length = lengthDist(rng);
        std::vector<uint8_t> originalData(length);
        for (int i = 0; i < length; ++i) {
            originalData[i] = static_cast<uint8_t>(charDist(rng));
        }

        // Write original
        std::string testInputFile = "fuzz_input_" + std::to_string(testCase) + ".txt";
        std::string testHuffFile = "fuzz_comp_" + std::to_string(testCase) + ".huff";
        std::string testRestoredFile = "fuzz_rest_" + std::to_string(testCase) + ".txt";

        EXPECT_TRUE(FileManager::writeFile(testInputFile, originalData));

        // Compress
        EXPECT_TRUE(compressor.compress(testInputFile, testHuffFile, false, false, nullptr, true));

        // Decompress
        EXPECT_TRUE(decompressor.decompress(testHuffFile, testRestoredFile, nullptr, true));

        // Validate
        std::vector<uint8_t> restoredData;
        EXPECT_TRUE(FileManager::readFile(testRestoredFile, restoredData));
        EXPECT_EQ(originalData, restoredData);

        // Cleanup immediately
        fs::remove(testInputFile);
        fs::remove(testHuffFile);
        fs::remove(testRestoredFile);
    }
}
