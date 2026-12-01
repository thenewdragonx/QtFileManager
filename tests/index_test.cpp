#include "ntfs_index.h"
#include <cstdlib>
#include <iostream>
using namespace qfm;
void check(bool b){if(!b)std::abort();}
int main(){std::vector<std::uint8_t> b(120);b[0]=16;b[4]=120;b[8]=120;b[16]=42;b[24]=88;b[26]=68;b[96]=1;b[98]='X';b[112]=16;b[116]=2;std::vector<IndexEntry> e;check(indexNode(b,e));check(e.size()==1&&e[0].reference==42&&e[0].name==u"X");for(size_t i=0;i<b.size();++i)check(!indexNode(std::span(b).first(i),e));b[24]=0;check(!indexNode(b,e));check(!indexBlock(b,512,e));std::cout<<"Index tests passed\n";}
