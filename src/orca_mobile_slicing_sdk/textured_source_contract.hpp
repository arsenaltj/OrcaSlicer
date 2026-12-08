#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
namespace orca::mobile::slicing::detail {
// Header-only admission before any decoder allocates a pixel surface.
inline std::pair<uint32_t,uint32_t> texture_image_dimensions(const std::vector<unsigned char>& bytes,const std::string& mime)
{
    uint32_t width=0,height=0;
    if(mime=="image/png"){
        const std::array<unsigned char,8> signature{137,80,78,71,13,10,26,10};
        auto big=[](const unsigned char* p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];};
        if(bytes.size()<24 || !std::equal(signature.begin(),signature.end(),bytes.begin()) ||
           big(bytes.data()+8)!=13 || std::string(bytes.begin()+12,bytes.begin()+16)!="IHDR")throw std::runtime_error("TEXTURED_SOURCE_IMAGE_HEADER_INVALID");
        width=big(bytes.data()+16);height=big(bytes.data()+20);
    }else if(mime=="image/jpeg"){
        if(bytes.size()<4 || bytes[0]!=255 || bytes[1]!=216)throw std::runtime_error("TEXTURED_SOURCE_IMAGE_HEADER_INVALID");
        size_t at=2;
        while(at+4<=bytes.size()){
            if(bytes[at++]!=255)break;
            while(at<bytes.size() && bytes[at]==255)++at;
            if(at>=bytes.size())break;
            const auto marker=bytes[at++];if(marker==217 || marker==218)break;
            if(marker==216 || marker==1 || (marker>=208 && marker<=215))continue;
            if(at+2>bytes.size())break;
            const size_t length=(size_t(bytes[at])<<8)|bytes[at+1];
            if(length<2 || length>bytes.size()-at)break;
            const bool sof=marker>=192 && marker<=207 && marker!=196 && marker!=200 && marker!=204;
            if(sof){
                if(length<8 || bytes[at+2]!=8)break;
                height=(uint32_t(bytes[at+3])<<8)|bytes[at+4];width=(uint32_t(bytes[at+5])<<8)|bytes[at+6];break;
            }
            at+=length;
        }
    }else throw std::runtime_error("TEXTURED_SOURCE_IMAGE_CODEC_UNSUPPORTED");
    if(!width || !height || width>8192 || height>8192 || uint64_t(width)*height>32ULL*1024*1024)
        throw std::runtime_error("TEXTURED_SOURCE_IMAGE_LIMIT");
    return {width,height};
}
}
