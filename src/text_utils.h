#pragma once
#include <string>

namespace phonebook::text {

inline bool decode(const std::string& in, std::wstring& out) {
    out.clear();
    for (std::size_t i = 0; i < in.size();) {
        const auto lead = static_cast<unsigned char>(in[i]);
        int extra = 0;
        char32_t code = 0;
        if (lead < 0x80) { code = lead; }
        else if ((lead & 0xE0) == 0xC0) { code = lead & 0x1F; extra = 1; }
        else if ((lead & 0xF0) == 0xE0) { code = lead & 0x0F; extra = 2; }
        else if ((lead & 0xF8) == 0xF0) { code = lead & 0x07; extra = 3; }
        else { return false; }
        if (i + extra >= in.size()) return false;
        for (int k = 1; k <= extra; ++k) {
            const auto next = static_cast<unsigned char>(in[i + k]);
            if ((next & 0xC0) != 0x80) return false;
            code = (code << 6) | (next & 0x3F);
        }
        out.push_back(static_cast<wchar_t>(code));
        i += extra + 1;
    }
    return true;
}

inline std::wstring fold(const std::string& in) {
    std::wstring result;
    decode(in, result);
    for (wchar_t& c : result) {
        if (c >= L'A' && c <= L'Z') c += 32;
        else if (c >= L'А' && c <= L'Я') c += 32;
        else if (c == L'Ё' || c == L'ё') c = L'е';
    }
    return result;
}

}
