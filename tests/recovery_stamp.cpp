#include "recovery_stamp.h"
#include <cstdint>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>

void require(bool condition,const char* message)
{
    if(!condition) throw std::runtime_error(message);
}
int main()
{
    try
    {
        using pgjr::detail::recoveryStamp;
        using ClockRep=std::filesystem::file_time_type::duration::rep;
        require(recoveryStamp(ClockRep{42})=="42","Native filesystem clock representation");
        require(recoveryStamp(std::int64_t{0})=="0","Zero stamp");
        require(recoveryStamp(std::int64_t{-1})=="-1","Negative stamp");
        require(recoveryStamp(std::numeric_limits<std::int64_t>::min())=="-9223372036854775808",
                "Minimum signed clock stamp must not overflow");
        require(recoveryStamp(std::numeric_limits<std::int64_t>::max())=="9223372036854775807",
                "Historical 64-bit stamp encoding must stay unchanged");
#if defined(__SIZEOF_INT128__) || defined(PGADM_TEST_INT128)
        const __int128 large=static_cast<__int128>(1)<<100;
        require(recoveryStamp(large)=="1267650600228229401496703205376","128-bit stamp above int64 range");
        require(recoveryStamp(-large)=="-1267650600228229401496703205376","Negative 128-bit stamp");
        require(recoveryStamp(large+1)=="1267650600228229401496703205377","Adjacent wide stamps remain distinct");
        const __int128 half=static_cast<__int128>(1)<<126;
        require(recoveryStamp(-half-half)=="-170141183460469231731687303715884105728","Minimum signed 128-bit stamp");
        require(recoveryStamp(half+(half-1))=="170141183460469231731687303715884105727","Maximum signed 128-bit stamp");
        std::cout<<"Recovery stamp contracts passed (64-bit and 128-bit)\n";
#else
        std::cout<<"Recovery stamp contracts passed (64-bit; compiler has no 128-bit integer)\n";
#endif
    }
    catch(const std::exception& error)
    {
        std::cerr<<error.what()<<'\n';
        return 1;
    }
}
