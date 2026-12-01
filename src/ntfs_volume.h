#pragma once
#include "ntfs_record.h"
#include "ntfs_index.h"
namespace qfm {
class Volume {
 Reader reader_; Boot boot_{}; Attribute mft_{}; bool ready_=false;
 bool load(uint64_t,Record&) const;
public:
 bool open(Reader);
 bool get(uint64_t,Record&) const;
 bool attribute(uint64_t,uint32_t,const std::u16string&,Attribute&) const;
 bool extract(uint64_t,const std::u16string&,const std::function<bool(Bytes)>&) const;
 // Проверка выбранных потоков DATA; не является полной проверкой тома.
 bool disjointData(const std::vector<std::pair<uint64_t,std::u16string>>&) const;
 bool directory(uint64_t,std::vector<IndexEntry>&) const;
};
}
