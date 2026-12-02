#pragma once
#include <nlohmann/json.hpp>
#include <cmath>
#include <limits>
#include <regex>
#include <stdexcept>
#include <string>
#include <vector>

namespace orca::mobile::slicing::detail {
// Editing boundary only. Legacy source deserialization remains unchanged.
inline std::string parameter_tokens(const nlohmann::json& input,const std::string& type,bool nullable)
{
    using J=nlohmann::json;
    const auto fail=[]()->void { throw std::invalid_argument("PARAMETER_VALUE_INVALID"); };
    const auto trim=[](std::string s) {const auto a=s.find_first_not_of(" \t\r\n");return a==std::string::npos?std::string():s.substr(a,s.find_last_not_of(" \t\r\n")-a+1);};
    const auto split=[&](const std::string& s,char delimiter) {
        std::vector<std::string> out;size_t start=0;
        for(size_t i=0;i<=s.size();++i) if(i==s.size()||s[i]==delimiter) {out.push_back(trim(s.substr(start,i-start)));start=i+1;}
        return out;
    };
    const auto number=[&](const J& v,bool integer,bool percent,bool boolean,bool nil)->std::string {
        if(v.is_null() || v.is_array() || v.is_object()) fail();
        if(v.is_boolean() && !boolean) fail();
        if(integer && v.is_number_float()) fail();
        std::string s=v.is_string()?trim(v.get<std::string>()):(v.is_boolean()?(v.get<bool>()?"1":"0"):v.dump());
        if(s=="nil" && nil) return s;
        if(boolean) {if(s!="0" && s!="1") fail();return s;}
        auto raw=s;if(percent && !raw.empty() && raw.back()=='%') raw.pop_back();
        static const std::regex ints("[+-]?[0-9]+");
        static const std::regex floats("[+-]?([0-9]+(\\.[0-9]*)?|\\.[0-9]+)([eE][+-]?[0-9]+)?");
        if(!std::regex_match(raw,integer?ints:floats)) fail();
        if(integer) {
            const auto n=std::stoll(raw);
            if(n<std::numeric_limits<int>::min() || n>std::numeric_limits<int>::max() || (nil && n==std::numeric_limits<int>::max())) fail();
        } else if(!std::isfinite(std::stod(raw))) fail();
        return s;
    };
    const auto join=[](const std::vector<std::string>& parts,char delimiter) {
        std::string result;bool first=true;for(const auto& p:parts) {if(!first) result+=delimiter;first=false;result+=p;}return result;
    };
    const auto point=[&](const J& value,int dimensions,char delimiter) {
        J parts=value;
        if(value.is_string()) {
            auto text=value.get<std::string>();
            const char separator=text.find('x')!=std::string::npos?'x':',';
            parts=split(text,separator);
        }
        if(!parts.is_array() || parts.size()!=size_t(dimensions)) fail();
        std::vector<std::string> tokens;for(const auto& p:parts) tokens.push_back(number(p,false,false,false,false));
        return join(tokens,delimiter);
    };
    if(type=="coPoint" || type=="coPoint3") return point(input,type=="coPoint"?2:3,',');
    if(type=="coPoints" || type=="coPointsGroups" || type=="coIntsGroups") {
        const bool groups=type!="coPoints",ints=type=="coIntsGroups";
        J outer=input;
        if(input.is_string()) outer=input.get<std::string>().empty()?J::array():J(split(input.get<std::string>(),groups?'#':','));
        if(!outer.is_array()) fail();
        std::vector<std::string> result;
        for(auto group:outer) {
            if(!groups) group=J::array({group});
            if(group.is_string()) group=split(group.get<std::string>(),',');
            if(!group.is_array()) fail();
            std::vector<std::string> items;
            for(const auto& item:group) items.push_back(ints?number(item,true,false,false,false):point(item,2,'x'));
            result.push_back(join(items,','));
        }
        return join(result,groups?'#':',');
    }
    const bool vector=type=="coInts" || type=="coFloats" || type=="coPercents" || type=="coFloatsOrPercents" || type=="coBools";
    const bool integer=type=="coInt"||type=="coInts",boolean=type=="coBool"||type=="coBools";
    const bool numeric=integer||boolean||vector||type=="coFloat"||type=="coPercent"||type=="coFloatOrPercent";
    if(!numeric) fail();
    const bool percent=type=="coPercent"||type=="coPercents"||type=="coFloatOrPercent"||type=="coFloatsOrPercents";
    if(!vector) return number(input,integer,percent,boolean,false);
    J parts=input;
    if(input.is_string()) parts=input.get<std::string>().empty()?J::array():J(split(input.get<std::string>(),','));
    if(!parts.is_array()) fail();
    std::vector<std::string> tokens;for(const auto& p:parts) tokens.push_back(number(p,integer,percent,boolean,nullable));
    return join(tokens,',');
}
}
