// Standalone lexical-validator executable; no SDK DLL or Core library loaded.
#include "orca_mobile_slicing_sdk/parameter_tokens.hpp"
#include <iostream>
using nlohmann::json;
using orca::mobile::slicing::detail::parameter_tokens;
int main()
{
    int checked=0;
    const auto good=[&](json value,const char* type,const char* expected,bool nullable=false) {
        const auto actual=parameter_tokens(value,type,nullable);
        if(actual!=expected) throw std::runtime_error(actual+" != "+expected);
        ++checked;
    };
    const auto bad=[&](json value,const char* type,bool nullable=false) {
        try {parameter_tokens(value,type,nullable);}catch(const std::exception&) {++checked;return;}
        throw std::runtime_error("accepted invalid "+value.dump()+" for "+type);
    };
    good(3,"coInt","3");good(" +3 ","coInt","+3");good(json::array({1,2}),"coInts","1,2");
    good("1,2","coInts","1,2");good("nil,2","coInts","nil,2",true);
    good("120%","coFloatOrPercent","120%");good(json::array({"nil","50%",1.5}),"coFloatsOrPercents","nil,50%,1.5",true);
    good(true,"coBool","1");good(json::array({false,true}),"coBools","0,1");
    good(json::array({45,55}),"coPoint","45,55");good("45x55","coPoint","45,55");
    good(json::array({1,2,3}),"coPoint3","1,2,3");
    good("1x2,3x4","coPoints","1x2,3x4");good(json::array({json::array({1,2}),json::array({3,4})}),"coPoints","1x2,3x4");
    good("1x2,3x4#5x6","coPointsGroups","1x2,3x4#5x6");good("1,2#3,4","coIntsGroups","1,2#3,4");
    for(const auto& v:json::array({3.5,"3junk","3,4","3.0","2147483648","-2147483649",true,nullptr,json::array({3})})) bad(v,"coInt");
    for(const auto& v:json::array({"1,2junk","1,2.5","1,,2","1,",json::array({1,2.5}),json::array({1,nullptr})})) bad(v,"coInts");
    bad("2147483647","coInts",true);bad("nil","coInts");
    for(const auto& v:json::array({"1junk","1%junk","1e309","nan","inf",true,nullptr,json::array({1})})) bad(v,"coFloatOrPercent");
    bad("1%","coFloat");bad("1,2junk","coPoint");bad("1x2junk,3x4","coPoints");
    bad("1x2#3xjunk","coPointsGroups");bad("1,2#3junk","coIntsGroups");bad("1.0","coBool");
    std::cout<<checked<<" lexical checks passed; no SDK runtime exercised\n";
}
