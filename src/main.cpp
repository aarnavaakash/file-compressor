#include "Compressor.h"
#include "Decompressor.h"
#include "FileManager.h"
#include <iostream>
#include <string>
#include <vector>
#include <filesystem>
#include <iomanip>

namespace fs = std::filesystem;

void printUsage() {
    std::cout << "Usage:\n";
    std::cout << "  huffman compress <input_file> <output_file> [--stats] [--visualize]\n";
    std::cout << "  huffman decompress <input_file> <output_file>\n";
    std::cout << "  huffman benchmark <directory_path>\n";
}

int main(int argc, char* argv[]) {
    if (argc < 3) {
        printUsage();
        return 1;
    }

    std::string mode = argv[1];

    if (mode == "compress") {
        if (argc < 4) {
            printUsage();
            return 1;
        }
        std::string input = argv[2];
        std::string output = argv[3];
        bool stats = false;
        bool visualize = false;
        for (int i = 4; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "--stats") stats = true;
            else if (arg == "--visualize") visualize = true;
        }
        Compressor compressor;
        if (!compressor.compress(input, output, stats, visualize)) {
            return 1;
        }
    } else if (mode == "decompress") {
        if (argc < 4) {
            printUsage();
            return 1;
        }
        std::string input = argv[2];
        std::string output = argv[3];
        Decompressor decompressor;
        if (!decompressor.decompress(input, output)) {
            return 1;
        }
    } else if (mode == "benchmark") {
        std::string dirPath = argv[2];
        std::vector<std::string> files;
        if (!FileManager::getFilesInDirectory(dirPath, files)) {
            std::cerr << "Error: Could not read directory " << dirPath << "\n";
            return 1;
        }
        if (files.empty()) {
            std::cout << "No files found in directory " << dirPath << "\n";
            return 0;
        }

        std::cout << "\n=================================== BENCHMARK MODE ===================================\n";
        std::cout << std::left << std::setw(30) << "File"
                  << std::right << std::setw(15) << "Orig Size"
                  << std::setw(15) << "Comp Size"
                  << std::setw(10) << "Ratio"
                  << std::setw(12) << "Comp Time"
                  << std::setw(12) << "Decomp Time"
                  << "   Status\n";
        std::cout << std::string(98, '-') << "\n";

        Compressor compressor;
        Decompressor decompressor;

        for (const auto& file : files) {
            fs::path filePath(file);
            std::string filename = filePath.filename().string();
            
            std::string tempHuff = file + ".tmp.huff";
            std::string tempRestored = file + ".tmp.txt";

            CompressionStats cStats{};
            DecompressionStats dStats{};

            bool cOk = compressor.compress(file, tempHuff, false, false, &cStats, true);
            bool dOk = false;
            if (cOk) {
                dOk = decompressor.decompress(tempHuff, tempRestored, &dStats, true);
            }

            // clean up
            if (fs::exists(tempHuff)) fs::remove(tempHuff);
            if (fs::exists(tempRestored)) fs::remove(tempRestored);

            if (cOk && dOk) {
                std::cout << std::left << std::setw(30) << (filename.length() > 27 ? filename.substr(0, 24) + "..." : filename)
                          << std::right << std::setw(15) << FileManager::formatSize(cStats.originalSize)
                          << std::setw(15) << FileManager::formatSize(cStats.compressedSize)
                          << std::setw(9) << std::fixed << std::setprecision(1) << cStats.compressionRatio << "%"
                          << std::setw(10) << std::fixed << std::setprecision(1) << cStats.timeTakenMs << " ms"
                          << std::setw(10) << std::fixed << std::setprecision(1) << dStats.timeTakenMs << " ms"
                          << "   PASSED\n";
            } else {
                std::cout << std::left << std::setw(30) << (filename.length() > 27 ? filename.substr(0, 24) + "..." : filename)
                          << std::right << std::setw(68) << "FAILED\n";
            }
        }
        std::cout << "======================================================================================\n\n";
    } else {
        printUsage();
        return 1;
    }

    return 0;
}
