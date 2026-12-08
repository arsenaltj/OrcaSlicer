#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <nlohmann/json.hpp>
#include <functional>
#include <set>
namespace orca::mobile::slicing::detail {
inline uint64_t glb_unsigned(const nlohmann::json& value)
{
    if(!value.is_number_unsigned() && (!value.is_number_integer() || value.get<int64_t>()<0))
        throw std::runtime_error("TEXTURED_SOURCE_INDEX_INVALID");
    return value.get<uint64_t>();
}
// This gate runs BEFORE Assimp allocates/copies scene materials and instances.
// Count all materials, including unused ones: collect_materials copies each.
inline void validate_glb_expansion(const nlohmann::json& doc,
    const std::vector<std::pair<uint32_t,uint32_t>>& dimensions,const std::vector<uint64_t>& encodedSizes,
    const std::function<void()>& check={})
{
    using Json=nlohmann::json;
    const auto materials=doc.value("materials",Json::array()),textures=doc.value("textures",Json::array());
    if(materials.size()>256)throw std::runtime_error("TEXTURED_SOURCE_MATERIAL_LIMIT");
    uint64_t pixels=0,encoded=0;
    std::vector<bool> textured(materials.size(),false);
    for(size_t i=0;i<materials.size();++i){
        if(check)check();
        const auto pbr=materials.at(i).value("pbrMetallicRoughness",Json::object());
        if(materials.at(i).value("extensions",Json::object()).contains("KHR_materials_pbrSpecularGlossiness"))
            throw std::runtime_error("TEXTURED_SOURCE_MATERIAL_EXTENSION_UNSUPPORTED");
        if(!pbr.contains("baseColorTexture"))continue;
        const auto& info=pbr.at("baseColorTexture");
        if(glb_unsigned(info.value("texCoord",Json(0)))!=0 || info.value("extensions",Json::object()).contains("KHR_texture_transform"))
            throw std::runtime_error("TEXTURED_SOURCE_UV_CHANNEL_UNSUPPORTED");
        const auto& texture=textures.at(glb_unsigned(info.at("index")));
        const auto image=glb_unsigned(texture.at("source"));
        const auto size=dimensions.at(image);pixels+=uint64_t(size.first)*size.second;encoded+=encodedSizes.at(image);
        if(pixels>64ULL*1024*1024 || encoded>128ULL*1024*1024)throw std::runtime_error("TEXTURED_SOURCE_EXPANDED_IMAGE_LIMIT");
        textured[i]=true;
    }
    const auto& accessors=doc.at("accessors");const auto& views=doc.at("bufferViews");
    auto accessor=[&](const Json& id,const char* type,uint64_t elementSize){
        const auto& a=accessors.at(glb_unsigned(id));const auto count=glb_unsigned(a.at("count"));
        if(a.value("type",std::string())!=type || !count || a.contains("sparse"))throw std::runtime_error("TEXTURED_SOURCE_ACCESSOR_LAYOUT_INVALID");
        const auto& view=views.at(glb_unsigned(a.at("bufferView")));
        const auto bytes=glb_unsigned(view.at("byteLength")),offset=glb_unsigned(a.value("byteOffset",Json(0)));
        const auto stride=glb_unsigned(view.value("byteStride",Json(elementSize)));
        if(count>9000000 || stride<elementSize || stride>252 || offset>bytes || elementSize>bytes-offset || (count-1)>(bytes-offset-elementSize)/stride)
            throw std::runtime_error("TEXTURED_SOURCE_ACCESSOR_LAYOUT_INVALID");
        return count;
    };
    std::vector<std::pair<uint64_t,uint64_t>> meshCounts;
    for(const auto& mesh:doc.at("meshes")){
        uint64_t vertices=0,faces=0;
        for(const auto& p:mesh.at("primitives")){
            if(check)check();
            if(glb_unsigned(p.value("mode",Json(4)))!=4)throw std::runtime_error("TEXTURED_SOURCE_TRIANGLES_REQUIRED");
            const auto& attributes=p.at("attributes");const auto n=accessor(attributes.at("POSITION"),"VEC3",12);
            const auto& position=accessors.at(glb_unsigned(attributes.at("POSITION")));
            if(glb_unsigned(position.at("componentType"))!=5126)throw std::runtime_error("TEXTURED_SOURCE_POSITION_LAYOUT_INVALID");
            if(p.contains("material") && textured.at(glb_unsigned(p.at("material")))){
                if(!attributes.contains("TEXCOORD_0"))throw std::runtime_error("TEXTURED_SOURCE_UV_REQUIRED");
                const auto& uv=accessors.at(glb_unsigned(attributes.at("TEXCOORD_0")));
                if(glb_unsigned(uv.at("componentType"))!=5126 || accessor(attributes.at("TEXCOORD_0"),"VEC2",8)!=n)
                    throw std::runtime_error("TEXTURED_SOURCE_UV_COVERAGE_INVALID");
            }
            uint64_t indices=n;
            if(p.contains("indices")){
                const auto& a=accessors.at(glb_unsigned(p.at("indices")));const auto component=glb_unsigned(a.at("componentType"));
                if(component!=5121 && component!=5123 && component!=5125)throw std::runtime_error("TEXTURED_SOURCE_INDEX_LAYOUT_INVALID");
                indices=accessor(p.at("indices"),"SCALAR",component==5121?1:component==5123?2:4);
            }
            if(indices%3)throw std::runtime_error("TEXTURED_SOURCE_TRIANGLES_REQUIRED");
            vertices+=n;faces+=indices/3;
            if(vertices>2000000 || faces>3000000)throw std::runtime_error("TEXTURED_SOURCE_EXPANDED_MESH_LIMIT");
        }
        meshCounts.emplace_back(vertices,faces);
    }
    // Include source allocations and every node reference conservatively, even
    // nodes outside the default scene; no hierarchy expansion can exceed this.
    uint64_t vertices=0,faces=0;
    auto add=[&](size_t id){vertices+=meshCounts.at(id).first;faces+=meshCounts.at(id).second;
        if(vertices>2000000 || faces>3000000)throw std::runtime_error("TEXTURED_SOURCE_EXPANDED_MESH_LIMIT");};
    for(size_t i=0;i<meshCounts.size();++i)add(i);
    vertices=0;faces=0;
    const auto nodes=doc.value("nodes",Json::array());
    if(nodes.size()>8192)throw std::runtime_error("TEXTURED_SOURCE_NODE_LIMIT");
    std::vector<unsigned char> state(nodes.size());
    std::vector<unsigned char> parents(nodes.size());
    for(const auto& node:nodes)for(const auto& child:node.value("children",Json::array())){
        const auto id=glb_unsigned(child);if(id>=nodes.size() || ++parents[id]>1)throw std::runtime_error("TEXTURED_SOURCE_NODE_GRAPH_INVALID");
    }
    // Traverse from graph roots rather than array order. A child visited first
    // with depth zero would otherwise hide a longer path through its parent.
    std::function<void(size_t,size_t)> visit=[&](size_t id,size_t depth){
        if(check)check();
        if(id>=nodes.size() || depth>256 || state[id]!=0)throw std::runtime_error("TEXTURED_SOURCE_NODE_GRAPH_INVALID");
        state[id]=1;
        const auto& node=nodes.at(id);if(node.contains("mesh"))add(glb_unsigned(node.at("mesh")));
        for(const auto& child:node.value("children",Json::array())){
            visit(glb_unsigned(child),depth+1);
        }
        state[id]=2;
    };
    for(size_t i=0;i<nodes.size();++i)if(!parents[i])visit(i,0);
    // Every component must have a root. With at most one parent per node,
    // anything left unvisited is a disconnected cycle.
    for(const auto mark:state)if(mark!=2)throw std::runtime_error("TEXTURED_SOURCE_NODE_GRAPH_INVALID");
}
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
