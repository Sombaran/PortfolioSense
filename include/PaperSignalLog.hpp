#pragma once

#include <cstddef>
#include <ctime>
#include <filesystem>
#include <string>
#include <vector>

namespace folio {

struct PaperSignalRecord {
    std::string symbol;
    std::string label;
    std::string action;
    std::string source;
    std::string version;
    double score = 0.0;
    double confidence = 0.0;
    std::size_t articleCount = 0;
    std::time_t capturedAt = 0;
};

class PaperSignalLog {
public:
    explicit PaperSignalLog(std::filesystem::path path,
                            unsigned int retentionDays = 90);

    bool append(const std::vector<PaperSignalRecord>& records,
                std::time_t now,
                std::string& error) const;

private:
    std::filesystem::path path_;
    unsigned int retentionDays_;
};

} // namespace folio
