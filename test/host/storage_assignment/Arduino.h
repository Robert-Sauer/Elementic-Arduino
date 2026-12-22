#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
template<class T> T min(T a,T b){return a<b?a:b;}
template<class T> T max(T a,T b){return a>b?a:b;}
struct String { const char* text; size_t length() const { return text?strnlen(text,128):0; }
char charAt(size_t i) const{return text[i];} const char* c_str() const{return text?text:"";} };
