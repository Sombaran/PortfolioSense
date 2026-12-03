#include "PaperSignalLog.hpp"

#include "PlatformAdapter.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <mutex>
#include <unordered_map>
#include <utility>

#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace folio {
namespace {

using nlohmann::json;

constexpr std::uintmax_t maximumLogBytes = 16 * 1024 * 1024;
constexpr std::size_t maximumLogRecords = 50000;
constexpr std::size_t maximumLineBytes = 4096;
constexpr std::time_t duplicateWindowSeconds = 6 * 60 * 60;

std::mutex& logMutex() {
    static std::mutex mutex;
    return mutex;
}

bool validSymbol(const std::string& symbol) {
    if (symbol.empty() || symbol.size() > 32) return false;
    return std::all_of(symbol.begin(), symbol.end(), [](unsigned char character) {
        return (character >= 'A' && character <= 'Z') ||
               (character >= 'a' && character <= 'z') ||
               (character >= '0' && character <= '9') ||
               character == '.' || character == '&' ||
               character == '-' || character == '_';
    });
}

bool preparePrivateDirectory(const std::filesystem::path& directory,
                             std::string& error) {
    std::error_code filesystemError;
    std::filesystem::create_directories(directory, filesystemError);
    if (filesystemError) {
        error = "cannot create paper-signal directory: " + filesystemError.message();
        return false;
    }

    const auto status = std::filesystem::symlink_status(directory, filesystemError);
    if (filesystemError || std::filesystem::is_symlink(status) ||
        !std::filesystem::is_directory(status)) {
        error = "paper-signal directory must be a real directory, not a symlink";
        return false;
    }

#ifndef _WIN32
    if (::chmod(directory.c_str(), S_IRWXU) != 0) {
        error = "cannot set private paper-signal directory permissions";
        return false;
    }
    struct stat directoryStat {};
    if (::lstat(directory.c_str(), &directoryStat) != 0 ||
        !S_ISDIR(directoryStat.st_mode) || S_ISLNK(directoryStat.st_mode) ||
        directoryStat.st_uid != ::geteuid() ||
        (directoryStat.st_mode & 0777) != 0700) {
        error = "paper-signal directory is not owned by the current user with mode 0700";
        return false;
    }
#endif
    return true;
}

bool isPrivateRegularFile(const std::filesystem::path& path,
                          bool exists,
                          std::string& error) {
    std::error_code filesystemError;
    const auto status = std::filesystem::symlink_status(path, filesystemError);
    if (!exists && filesystemError == std::errc::no_such_file_or_directory) return true;
    if (filesystemError || std::filesystem::is_symlink(status) ||
        !std::filesystem::is_regular_file(status)) {
        error = "paper-signal log must be a regular file, not a symlink";
        return false;
    }
#ifndef _WIN32
    struct stat fileStat {};
    if (::lstat(path.c_str(), &fileStat) != 0 || !S_ISREG(fileStat.st_mode) ||
        S_ISLNK(fileStat.st_mode) || fileStat.st_uid != ::geteuid() ||
        (fileStat.st_mode & 0777) != 0600) {
        error = "paper-signal log must be owned by the current user with mode 0600";
        return false;
    }
#endif
    return true;
}

bool sameSignal(const json& previous, const PaperSignalRecord& next) {
    if (previous.value("symbol", std::string()) != next.symbol ||
        previous.value("label", std::string()) != next.label ||
        previous.value("action", std::string()) != next.action ||
        previous.value("source", std::string()) != next.source ||
        previous.value("version", std::string()) != next.version ||
        previous.value("article_count", std::size_t{0}) != next.articleCount) {
        return false;
    }
    const double priorScore = previous.value("score", 0.0);
    const double priorConfidence = previous.value("confidence", 0.0);
    return std::isfinite(priorScore) && std::isfinite(priorConfidence) &&
           std::abs(priorScore - next.score) < 0.05 &&
           std::abs(priorConfidence - next.confidence) < 0.05;
}

} // namespace

PaperSignalLog::PaperSignalLog(std::filesystem::path path,
                               unsigned int retentionDays)
    : path_(std::move(path)), retentionDays_(retentionDays) {
}

bool PaperSignalLog::append(const std::vector<PaperSignalRecord>& records,
                            std::time_t now,
                            std::string& error) const {
    error.clear();
    if (records.empty()) return true;
    if (path_.empty() || !path_.is_absolute() || path_.filename().empty() ||
        retentionDays_ == 0) {
        error = "paper-signal log path or retention period is invalid";
        return false;
    }

    std::lock_guard<std::mutex> lock(logMutex());
    const auto directory = path_.parent_path();
    if (!preparePrivateDirectory(directory, error)) return false;

    std::error_code filesystemError;
    const bool exists = std::filesystem::exists(path_, filesystemError);
    if (filesystemError || !isPrivateRegularFile(path_, exists, error)) return false;

    std::vector<json> retained;
    const std::time_t cutoff = now -
        static_cast<std::time_t>(retentionDays_) * 24 * 60 * 60;
    if (exists) {
        const auto size = std::filesystem::file_size(path_, filesystemError);
        if (filesystemError || size > maximumLogBytes) {
            error = "paper-signal log exceeds the configured size limit";
            return false;
        }
        std::ifstream input(path_, std::ios::binary);
        if (!input) {
            error = "cannot read paper-signal log";
            return false;
        }
        std::string line;
        while (std::getline(input, line)) {
            if (line.size() > maximumLineBytes) {
                error = "paper-signal log contains an oversized record";
                return false;
            }
            if (line.empty()) continue;
            try {
                json item = json::parse(line);
                const std::time_t captured = item.at("captured_at").get<std::time_t>();
                if (!item.at("symbol").is_string() || !validSymbol(item.at("symbol").get<std::string>())) {
                    error = "paper-signal log contains an invalid symbol";
                    return false;
                }
                if (captured >= cutoff && captured <= now) retained.push_back(std::move(item));
            } catch (const std::exception&) {
                error = "paper-signal log contains an invalid record";
                return false;
            }
        }
        if (input.bad()) {
            error = "cannot finish reading paper-signal log";
            return false;
        }
    }

    std::unordered_map<std::string, json> latestBySymbol;
    for (const auto& item : retained) {
        latestBySymbol[item.value("symbol", std::string())] = item;
    }
    for (const auto& record : records) {
        if (!validSymbol(record.symbol) || record.label.size() > 32 ||
            record.action.size() > 64 || record.source.size() > 64 ||
            !std::isfinite(record.score) || !std::isfinite(record.confidence) ||
            record.version.size() > 32 || record.articleCount > 10000 || record.capturedAt <= 0 ||
            record.capturedAt > now) {
            error = "paper-signal record contains invalid or out-of-range values";
            return false;
        }
        if (record.capturedAt < cutoff) continue;
        const auto previous = latestBySymbol.find(record.symbol);
        if (previous != latestBySymbol.end()) {
            const std::time_t previousTime =
                previous->second.value("captured_at", std::time_t{0});
            if (sameSignal(previous->second, record) &&
                record.capturedAt >= previousTime &&
                record.capturedAt - previousTime < duplicateWindowSeconds) {
                continue;
            }
        }

        json item = {
            {"symbol", record.symbol},
            {"captured_at", record.capturedAt},
            {"label", record.label},
            {"action", record.action},
            {"score", record.score},
            {"confidence", record.confidence},
            {"article_count", record.articleCount},
            {"source", record.source},
            {"version", record.version},
        };
        retained.push_back(item);
        latestBySymbol[record.symbol] = std::move(item);
    }

    if (retained.size() > maximumLogRecords) {
        retained.erase(retained.begin(),
                       retained.begin() + static_cast<std::ptrdiff_t>(
                           retained.size() - maximumLogRecords));
    }

    const std::string temporary = platform::createSecureTemporaryFile(
        "foliosense-paper-", directory);
    try {
#ifndef _WIN32
        if (::chmod(temporary.c_str(), S_IRUSR | S_IWUSR) != 0) {
            throw std::runtime_error("cannot set private paper-signal file permissions");
        }
#endif
        std::ofstream output(std::filesystem::u8path(temporary),
                             std::ios::binary | std::ios::trunc);
        if (!output) throw std::runtime_error("cannot open secure paper-signal temporary file");
        for (const auto& item : retained) output << item.dump() << '\n';
        output.flush();
        if (!output) throw std::runtime_error("cannot write paper-signal records");
        output.close();
        if (!output) throw std::runtime_error("cannot close paper-signal records");
        platform::replaceFileAtomically(temporary, path_.u8string());
    } catch (const std::exception& exception) {
        std::filesystem::remove(std::filesystem::u8path(temporary), filesystemError);
        error = exception.what();
        return false;
    }
    return true;
}

} // namespace folio
