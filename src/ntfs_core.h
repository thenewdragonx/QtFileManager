#pragma once
#include <cstdint>
#include <span>
#include <vector>
#include <functional>
namespace qfm {
using Bytes=std::span<const std::uint8_t>;
struct Boot { unsigned sector,cluster,record,index; std::uint64_t sectors,mft,mirror; };
struct Run { std::uint64_t clusters; std::int64_t lcn; };
bool boot(Bytes, Boot&);
bool runs(Bytes,std::uint64_t,std::vector<Run>&);
using Reader=std::function<bool(std::uint64_t,std::span<std::uint8_t>)>;
bool readRuns(const Reader&,std::span<const Run>,unsigned,std::uint64_t,std::span<std::uint8_t>);
}
