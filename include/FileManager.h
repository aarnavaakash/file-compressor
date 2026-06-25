#pragma once
#include <string>
#include <vector>
#include <cstdint>

class FileManager {
public:
    static bool readFile(const std::string& filePath, std::vector<uint8_t>& buffer);
    static bool writeFile(const std::string& filePath, const std::vector<uint8_t>& buffer);
    static uint32_t calculateCRC32(const std::vector<uint8_t>& buffer);
    static uint32_t calculateCRC32(const uint8_t* data, size_t size);
    
    static std::string formatSize(uint64_t bytes);
    static bool getFilesInDirectory(const std::string& dirPath, std::vector<std::string>& files);
    static uint64_t getFileSize(const std::string& filePath);
};
