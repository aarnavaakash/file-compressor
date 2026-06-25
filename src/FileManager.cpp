#include "FileManager.h"
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <filesystem>
#include <cstring>

#if defined(__aarch64__)
#include <arm_acle.h>
#endif

namespace fs = std::filesystem;

[[maybe_unused]] static const uint32_t crc32_table[256] = {
    0x00000000, 0x77073096, 0xEE0E612C, 0x990951BA, 0x076DC419, 0x706AF48F, 0xE963A535, 0x9E6495A3,
    0x0EDB8832, 0x79DCB8A4, 0xE0D5E91E, 0x97D2D988, 0x09B64C2B, 0x7EB17CBD, 0xE7B82D07, 0x90BF1D91,
    0x1DB71064, 0x6AB020F2, 0xF3B97148, 0x84BE41DE, 0x1ADAD47D, 0x6DDDE4EB, 0xF4D4B551, 0x83D385C7,
    0x136C9856, 0x646BA8C0, 0xFD62F97A, 0x8A65C9EC, 0x14015C4F, 0x63066CD9, 0xFA0F3D63, 0x8D080DF5,
    0x3B6E20C8, 0x4C69105E, 0xD56041E4, 0xA2677172, 0x3C03E0D1, 0x4B04D047, 0xD20D80FD, 0xA50AB06B,
    0x35B5A8FA, 0x42B2986C, 0xDBBBC9D6, 0xACBCF940, 0x32D86CE3, 0x45DF5C75, 0xDCD60DCF, 0xABD13D59,
    0x26D930AC, 0x51DE003A, 0xC8D75180, 0xBFD06116, 0x21B4F4B5, 0x56B3C423, 0xCFBA9599, 0xB8BDA50F,
    0x2802B89E, 0x5F058808, 0xC60CD9B2, 0xB10BE924, 0x2F6F7C87, 0x58684C11, 0xC1611DAB, 0xB6662D3D,
    0x76DC4190, 0x01DB7106, 0x98D220BC, 0xEFD5102A, 0x71B18589, 0x06B6B51F, 0x9FBFE4A5, 0xE8B8D433,
    0x7807C9A2, 0x0F00F934, 0x9609A88E, 0xE10E9818, 0x7F6A0DBB, 0x086D3D2D, 0x91646C97, 0xE6635C01,
    0x6B6B51F4, 0x1C6C6162, 0x856530D8, 0xF262004E, 0x6C0695ED, 0x1B01A57B, 0x8208F4C1, 0xF50FC457,
    0x65B0D9C6, 0x12B7E950, 0x8BBEB8EA, 0xFCB9887C, 0x62DD1DDF, 0x15DA2D49, 0x8CD37CF3, 0xFBD44C65,
    0x4DB26158, 0x3AB551CE, 0xA3BC0074, 0xD4BB30E2, 0x4ADFA541, 0x3DD895D7, 0xA4D1C46D, 0xD3D6F4FB,
    0x4369E96A, 0x346ED9FC, 0xAD678846, 0xDA60B8D0, 0x44042D73, 0x33031DE5, 0xAA0A4C5F, 0xDD0D7CC9,
    0x5005713C, 0x270241AA, 0xBE0B1010, 0xC90C2086, 0x5768B525, 0x206F85B3, 0xB966D409, 0xCE61E49F,
    0x5EDEF90E, 0x29D9C998, 0xB0D09822, 0xC7D7A8B4, 0x59B33D17, 0x2EB40D81, 0xB7BD5C3B, 0xC0BA6CAD,
    0xEDB88320, 0x9ABFB3B6, 0x03B6E20C, 0x74B1D29A, 0xEAD54739, 0x9DD277AF, 0x04DB2615, 0x73DC1683,
    0xE3630B12, 0x94643B84, 0x0D6D6A3E, 0x7A6A5AA8, 0xE40ECF0B, 0x9309FF9D, 0x0A00AE27, 0x7D079EB1,
    0xF00F9344, 0x8708A3D2, 0x1E01F268, 0x6906C2FE, 0xF762575D, 0x806567CB, 0x196C3671, 0x6E6B06E7,
    0xFEDD1A72, 0x89D02AE4, 0x10D30B5E, 0x67D43BC8, 0xF9B3DB6B, 0x8EB4EBFD, 0x17BDBA47, 0x60BCEED1,
    0xC6CC1191, 0xB1CBE107, 0x28C270BD, 0x5FC5402B, 0xC1A7D588, 0xB6A0E51E, 0x2FABB4A4, 0x58AD8432,
    0xC807AC92, 0xBF009C04, 0x2609CDBC, 0x510EFAF2, 0xC26A7E8B, 0xB56D4E1D, 0x2C641F07, 0x5B632F91,
    0xBDB9719D, 0xCAFEE10B, 0x53B710B1, 0x24B02027, 0xBAD2B384, 0xCDD58312, 0x54DE53A8, 0x23D9633E,
    0xB3667A2E, 0xC4614AB8, 0x5D681B02, 0x2A6F2B94, 0xB40BBE37, 0xC30C8EA1, 0x5A05DF1B, 0x2D02EF8D,
    0x8F659FF3, 0xF862AE65, 0x616BFFDF, 0x166CCF49, 0x88085AE2, 0xFF0F6A74, 0x66063BCE, 0x11010B58,
    0x81BEEF61, 0xF6B9DFF7, 0x6FB08E4D, 0x18B7BEDB, 0x86D3D7FA, 0xF1D4E76C, 0x68DDB6D6, 0x1FD98640,
    0x9212E9AF, 0xE515D939, 0x7C1C8883, 0x0B1BB815, 0x957D3DBC, 0xE27A0D2A, 0x7B735AF0, 0x0C746A66,
    0x9CD9F69F, 0xECDEC609, 0x72D797B3, 0x05D0A725, 0x9BB43786, 0xECB30710, 0x75BEE6AB, 0x02B9D63D,
    0xE20E8F8B, 0x9509BF1D, 0x0C00E0A7, 0x7B07D031, 0xE5638AF2, 0x9264BA64, 0x0B6D6BDE, 0x7C6A5B48,
    0xEC950709, 0x9B92379F, 0x029B6625, 0x759C56B3, 0xEB98E310, 0x9C9FD386, 0x0596823C, 0x7291B2AA,
    0xF6076ABD, 0x81005A2B, 0x18090B91, 0x6F0E3B07, 0xF16A6E84, 0x866D5ED2, 0x1F640F28, 0x68633FBE,
    0xF8DDB65F, 0x8FDA86C9, 0x16D3D773, 0x61D4E7E5, 0xF1A7AB66, 0x86A09B50, 0x1FA9CC4A, 0x68AEFCDC
};

bool FileManager::readFile(const std::string& filePath, std::vector<uint8_t>& buffer) {
    std::ifstream file(filePath, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        return false;
    }
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    buffer.resize(size);
    if (size > 0) {
        if (!file.read(reinterpret_cast<char*>(buffer.data()), size)) {
            return false;
        }
    }
    return true;
}

bool FileManager::writeFile(const std::string& filePath, const std::vector<uint8_t>& buffer) {
    std::ofstream file(filePath, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    if (!buffer.empty()) {
        if (!file.write(reinterpret_cast<const char*>(buffer.data()), buffer.size())) {
            return false;
        }
    }
    return true;
}

uint32_t FileManager::calculateCRC32(const std::vector<uint8_t>& buffer) {
    return calculateCRC32(buffer.data(), buffer.size());
}

uint32_t FileManager::calculateCRC32(const uint8_t* data, size_t size) {
#if defined(__aarch64__)
    uint32_t crc = 0xFFFFFFFF;
    size_t i = 0;
    for (; i + 7 < size; i += 8) {
        uint64_t val;
        std::memcpy(&val, data + i, 8);
        crc = __crc32cd(crc, val);
    }
    for (; i < size; ++i) {
        crc = __crc32cb(crc, data[i]);
    }
    return ~crc;
#else
    uint32_t crc = 0xFFFFFFFF;
    size_t i = 0;
    for (; i + 7 < size; i += 8) {
        crc = (crc >> 8) ^ crc32_table[(crc ^ data[i]) & 0xFF];
        crc = (crc >> 8) ^ crc32_table[(crc ^ data[i+1]) & 0xFF];
        crc = (crc >> 8) ^ crc32_table[(crc ^ data[i+2]) & 0xFF];
        crc = (crc >> 8) ^ crc32_table[(crc ^ data[i+3]) & 0xFF];
        crc = (crc >> 8) ^ crc32_table[(crc ^ data[i+4]) & 0xFF];
        crc = (crc >> 8) ^ crc32_table[(crc ^ data[i+5]) & 0xFF];
        crc = (crc >> 8) ^ crc32_table[(crc ^ data[i+6]) & 0xFF];
        crc = (crc >> 8) ^ crc32_table[(crc ^ data[i+7]) & 0xFF];
    }
    for (; i < size; ++i) {
        crc = (crc >> 8) ^ crc32_table[(crc ^ data[i]) & 0xFF];
    }
    return ~crc;
#endif
}

std::string FileManager::formatSize(uint64_t bytes) {
    double size = static_cast<double>(bytes);
    const char* units[] = {"B", "KB", "MB", "GB"};
    int unitIndex = 0;
    while (size >= 1024.0 && unitIndex < 3) {
        size /= 1024.0;
        unitIndex++;
    }
    std::stringstream ss;
    ss << std::fixed << std::setprecision(1) << size << " " << units[unitIndex];
    return ss.str();
}

bool FileManager::getFilesInDirectory(const std::string& dirPath, std::vector<std::string>& files) {
    try {
        if (!fs::exists(dirPath) || !fs::is_directory(dirPath)) {
            return false;
        }
        for (const auto& entry : fs::directory_iterator(dirPath)) {
            if (entry.is_regular_file()) {
                files.push_back(entry.path().string());
            }
        }
        return true;
    } catch (...) {
        return false;
    }
}

uint64_t FileManager::getFileSize(const std::string& filePath) {
    try {
        return fs::file_size(filePath);
    } catch (...) {
        return 0;
    }
}
