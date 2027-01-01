#pragma once
#include <string>

namespace rts::network {
// Accept just four decimal octets. Unreal travel options cannot enter the URL.
inline bool address(const std::string& value) {
    if (value=="localhost") return true;
    if (value.size()>15) return false;
    size_t i=0;
    for (int part=0;part<4;++part) {
        const auto start=i;
        int octet=0;
        while (i<value.size() && value[i]>='0' && value[i]<='9') {
            octet=10*octet+value[i++]-'0';
            if (octet>255) return false;
        }
        if (i==start || (i-start>1 && value[start]=='0') || (!part && (!octet || octet>=224))) return false;
        if (part<3 && (i==value.size() || value[i++]!='.')) return false;
    }
    return i==value.size();
}
inline int port(const std::string& text) {
    if (text.empty() || text.size()>5 || text[0]=='0') return 0;
    int value=0;
    for (char c:text) {
        if (c<'0' || c>'9') return 0;
        value=10*value+c-'0';
    }
    return value<=65535?value:0;
}
}
