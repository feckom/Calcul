// In-memory calculation history. It lives only as long as the process: nothing is saved to disk.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace calcul {

struct HistoryEntry {
    std::string expression;
    std::string result;
    std::int64_t timestamp = 0;  // Unix seconds (UTC)

    bool operator==(const HistoryEntry&) const = default;
};

class History {
public:
    static constexpr std::size_t kMaxEntries = 500;

    void add(HistoryEntry entry);
    void clear() noexcept { entries_.clear(); }
    void remove(std::size_t index);
    // Oldest first.
    [[nodiscard]] const std::vector<HistoryEntry>& entries() const noexcept { return entries_; }
    [[nodiscard]] bool empty() const noexcept { return entries_.empty(); }

private:
    std::vector<HistoryEntry> entries_;
};

[[nodiscard]] std::int64_t currentUnixTime();

}  // namespace calcul
