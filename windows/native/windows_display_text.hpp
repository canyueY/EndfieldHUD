#pragma once
#include <windows.h>
#include <limits>
#include <stdexcept>
#include <string>
#include <string_view>

namespace endfield::native {
// Shell names can contain a truncated UTF-16 surrogate. Replace invalid
// display units; keep the original wide file locator for opening the file.
inline std::string windowsDisplayText(std::wstring_view value) {
    if(value.empty())return {};
    if(value.size()>static_cast<std::size_t>((std::numeric_limits<int>::max)()))throw std::length_error("Windows display text too long");
    const int size=static_cast<int>(value.size());
    const int count=WideCharToMultiByte(CP_UTF8,0,value.data(),size,nullptr,0,nullptr,nullptr);
    if(count<=0)throw std::runtime_error("Windows display text conversion failed");
    std::string text(static_cast<std::size_t>(count),'\0');
    if(WideCharToMultiByte(CP_UTF8,0,value.data(),size,text.data(),count,nullptr,nullptr)!=count)throw std::runtime_error("Windows display text conversion failed");
    return text;
}
}
