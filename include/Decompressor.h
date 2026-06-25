#pragma once
#include <string>

struct DecompressionStats {
    double timeTakenMs = 0.0;
    bool integrityPassed = false;
};

class Decompressor {
public:
    Decompressor() = default;

    bool decompress(const std::string& inputPath, const std::string& outputPath, 
                    DecompressionStats* outStats = nullptr, bool quiet = false);
};
