#pragma once
#include <cstdint>
#include <span>
#include <vector>
#include <string>
#include <optional>
namespace qfm {
struct IndexEntry { std::uint64_t reference; std::u16string name; bool directory; };
struct IndexLink { std::optional<IndexEntry> entry; std::optional<uint64_t> child; };
bool indexLinks(std::span<const uint8_t>, std::vector<IndexLink>&);
bool blockLinks(std::span<const uint8_t>, unsigned, std::vector<IndexLink>&);
// Разбор узла INDEX_HEADER; результат заменяется только при успехе.
bool indexNode(std::span<const std::uint8_t> bytes, std::vector<IndexEntry>& out);
bool indexBlock(std::span<const std::uint8_t> bytes, unsigned sector, std::vector<IndexEntry>& out);
}
