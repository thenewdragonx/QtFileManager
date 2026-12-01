#pragma once
#include "ntfs_core.h"
#include <string>
namespace qfm {
struct Attribute { uint32_t type; uint16_t id; std::u16string name; bool nonresident; uint16_t flags; uint64_t firstVcn,lastVcn,size,initialized; std::vector<uint8_t> value; std::vector<Run> mapping; };
struct Record { uint16_t sequence,flags; uint64_t base; std::vector<Attribute> attributes; };
struct AttributeRef { uint32_t type; uint64_t vcn,reference; uint16_t id; std::u16string name; };
bool record(Bytes,unsigned,uint64_t,Record&);
bool attributeList(Bytes,std::vector<AttributeRef>&);
bool matchesReference(uint64_t reference,uint64_t number,const Record&);
bool streamAttribute(const Reader&,const Attribute&,unsigned,const std::function<bool(Bytes)>&);
}
