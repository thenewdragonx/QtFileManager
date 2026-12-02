// Регрессия: реальные пути поиска заголовков не должны перекрывать заголовок STL.
#include <version>
#include <cassert>
#ifndef __cpp_lib_span
#error Missing C++20 feature macros
#endif
#ifdef NDEBUG
#error Assertions disabled
#endif
int main(){ assert(__cpp_lib_span >= 202002L); }
