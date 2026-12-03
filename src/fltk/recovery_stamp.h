#pragma once
#include <algorithm>
#include <string>

namespace pgjr::detail
{
// Preserve the native clock tick count as decimal, including libc++'s 128-bit
// file clock. Rep is a signed integral type. No narrowing or clock conversion:
// existing 64-bit checkpoint stamps remain byte-identical.
template<class Rep>
std::string recoveryStamp(Rep ticks)
{
    const bool negative=ticks<0;
    std::string text;
    do
    {
        // Only the remainder is negated, so even the minimum signed value is safe.
        const int digit=static_cast<int>(ticks%10);
        text.push_back(static_cast<char>('0'+(digit<0 ? -digit : digit)));
        ticks/=10;
    } while(ticks!=0);
    if(negative) text.push_back('-');
    std::reverse(text.begin(),text.end());
    return text;
}
}
