#pragma once
#include <string>
#include <cstdint>

struct CompressionStats {
    uint64_t originalSize = 0;
    uint64_t compressedSize = 0;
    double compressionRatio = 0.0;
    double timeTakenMs = 0.0;
    double entropy = 0.0;
    double avgCodeLength = 0.0;
};

class Compressor {
public:
    Compressor() = default;
    
    bool compress(const std::string& inputPath, const std::string& outputPath, 
                  bool showStats = false, bool visualizeTree = false, 
                  CompressionStats* outStats = nullptr, bool quiet = false);
};
