// Slicing-side ordinary GLB import. Geometry and appearance source are not
// routed through ModelSDK conversion/export or the mobile Web converter.
#ifdef ORCA_MOBILE_TEXTURE_IMPORT
Model load_textured_source_model(const std::string& path,const Json& policy,DynamicPrintConfig& config,
                                 Json& evidence,const std::function<void()>& check)
{
    if(check)check();
    if(!policy.is_object() || policy.value("schemaVersion",0)!=1 || policy.value("mode",std::string())!="base-color-face-palette-v1")
        throw std::runtime_error("TEXTURED_SOURCE_POLICY_REQUIRED");
    const auto units=policy.value("unitPolicy",std::string());
    if(units!="source-units-as-mm" && units!="gltf-meters-to-mm")throw std::runtime_error("TEXTURED_SOURCE_UNIT_POLICY_REQUIRED");
    const auto& palette=policy.at("palette");
    if(!palette.is_array() || palette.empty() || palette.size()>6)throw std::runtime_error("TEXTURED_SOURCE_PALETTE_REQUIRED");
    std::vector<std::string> colors;std::vector<std::array<float,4>> rgba;
    for(size_t i=0;i<palette.size();++i){
        const auto& row=palette.at(i);const auto color=row.at("color").get<std::string>();
        if(row.at("logicalId")!=i || color.size()!=7 || color[0]!='#' || color.find_first_not_of("0123456789abcdefABCDEF",1)!=std::string::npos)
            throw std::runtime_error("TEXTURED_SOURCE_PALETTE_INVALID");
        std::array<float,4> value{0,0,0,1};
        for(size_t c=0;c<3;++c)value[c]=float(std::stoul(color.substr(1+c*2,2),nullptr,16))/255.f;
        colors.push_back(color);rgba.push_back(value);
    }
    const auto file=std::filesystem::u8path(path);const auto fileSize=std::filesystem::file_size(file);
    if(fileSize<28 || fileSize>256ULL*1024*1024)throw std::runtime_error("TEXTURED_SOURCE_FILE_LIMIT");
    const auto sourceHash=file_sha256(path);
    std::ifstream input(file,std::ios::binary);std::array<unsigned char,20> header{};
    input.read(reinterpret_cast<char*>(header.data()),header.size());
    auto u32=[](const unsigned char* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);};
    const size_t jsonSize=u32(header.data()+12);
    if(u32(header.data())!=0x46546c67 || u32(header.data()+4)!=2 || u32(header.data()+8)!=fileSize ||
       u32(header.data()+16)!=0x4e4f534a || jsonSize>8*1024*1024 || jsonSize>fileSize-28)
        throw std::runtime_error("TEXTURED_SOURCE_GLB_INVALID");
    std::string jsonText(jsonSize,'\0');input.read(jsonText.data(),jsonSize);
    const auto document=Json::parse(jsonText);
    for(const auto& accessor:document.value("accessors",Json::array()))
        if(!accessor.at("count").is_number_unsigned() || accessor.at("count").get<uint64_t>()>9000000)
            throw std::runtime_error("TEXTURED_SOURCE_ACCESSOR_LIMIT");
    const auto& buffers=document.at("buffers");
    if(!buffers.is_array() || buffers.size()!=1 || buffers.at(0).contains("uri"))throw std::runtime_error("TEXTURED_SOURCE_EXTERNAL_RESOURCE_FORBIDDEN");
    std::array<unsigned char,8> binHeader{};input.read(reinterpret_cast<char*>(binHeader.data()),binHeader.size());
    const uint64_t binaryStart=20+jsonSize+8;
    if(!input || u32(binHeader.data()+4)!=0x004e4942 || u32(binHeader.data())!=fileSize-binaryStart ||
       buffers.at(0).at("byteLength").get<uint64_t>()>u32(binHeader.data()))throw std::runtime_error("TEXTURED_SOURCE_BINARY_RANGE_INVALID");
    const auto images=document.value("images",Json::array());
    if(images.size()>8)throw std::runtime_error("TEXTURED_SOURCE_IMAGE_COUNT_LIMIT");
    uint64_t totalPixels=0;
    std::vector<std::pair<uint32_t,uint32_t>> imageDimensions;std::vector<uint64_t> imageBytes;
    for(const auto& image:images){
        const auto mime=image.value("mimeType",std::string());
        if(image.contains("uri") || !image.contains("bufferView") || (mime!="image/png" && mime!="image/jpeg"))
            throw std::runtime_error("TEXTURED_SOURCE_EMBEDDED_PNG_JPEG_REQUIRED");
        const auto& view=document.at("bufferViews").at(image.at("bufferView").get<size_t>());
        const auto offset=view.value("byteOffset",uint64_t(0)),length=view.at("byteLength").get<uint64_t>();
        if(view.value("buffer",0)!=0 || length<24 || length>64ULL*1024*1024 || offset>fileSize-binaryStart || length>fileSize-binaryStart-offset)
            throw std::runtime_error("TEXTURED_SOURCE_IMAGE_RANGE_INVALID");
        input.seekg(std::streamoff(binaryStart+offset));
        std::vector<unsigned char> imageHeader(size_t(std::min<uint64_t>(length,2ULL*1024*1024)));
        input.read(reinterpret_cast<char*>(imageHeader.data()),imageHeader.size());
        if(!input)throw std::runtime_error("TEXTURED_SOURCE_IMAGE_HEADER_INVALID");
        const auto dimensions=detail::texture_image_dimensions(imageHeader,mime);
        imageDimensions.push_back(dimensions);imageBytes.push_back(length);
        totalPixels+=uint64_t(dimensions.first)*dimensions.second;
        if(totalPixels>64ULL*1024*1024)throw std::runtime_error("TEXTURED_SOURCE_AGGREGATE_IMAGE_LIMIT");
    }
    detail::validate_glb_expansion(document,imageDimensions,imageBytes,check);
    // The preflight rejects external buffer/image paths before Assimp I/O.
    TexturedMesh textured;std::string error;
    if(!load_assimp_textured_model(path,textured,&error))throw std::runtime_error("TEXTURED_SOURCE_IMPORT_FAILED:"+error);
    if(check)check();
    if(textured.vertices.empty() || textured.vertices.size()>2000000 || textured.indices.empty() || textured.indices.size()>3000000)
        throw std::runtime_error("TEXTURED_SOURCE_MESH_LIMIT");
    if(textured.textures.empty())throw std::runtime_error("TEXTURED_SOURCE_UV_TEXTURE_REQUIRED");
    for(const auto& vertex:textured.vertices)for(float value:vertex)if(!std::isfinite(value))throw std::runtime_error("TEXTURED_SOURCE_VERTEX_INVALID");
    for(const auto& uv:textured.uvs)for(float value:uv)if(!std::isfinite(value))throw std::runtime_error("TEXTURED_SOURCE_UV_INVALID");
    if(textured.uvs.size()!=textured.vertices.size() && !textured.has_face_uvs())throw std::runtime_error("TEXTURED_SOURCE_UV_REQUIRED");
    Json textureSources=Json::array();
    for(const auto& texture:textured.textures){
        if(check)check();
        std::vector<unsigned char> pixels;int width=0,height=0;
        if(!decode_texture_to_pixels(texture,pixels,width,height) || width<=0 || height<=0 || width>8192 || height>8192 || uint64_t(width)*height>32ULL*1024*1024)
            throw std::runtime_error("TEXTURED_SOURCE_IMAGE_DECODE_FAILED");
        Sha256Digest digest;if(!digest.update(texture.data.data(),texture.data.size()))throw std::runtime_error("HASH_FAILED");
        textureSources.push_back(Json{{"sha256",digest.final_hex()},{"sizeBytes",texture.data.size()},{"width",width},{"height",height}});
    }
    Sha256Digest uvDigest;
    for(const auto& uv:textured.uvs)if(!uvDigest.update(uv.data(),sizeof(float)*2))throw std::runtime_error("HASH_FAILED");
    const auto uvHash=uvDigest.final_hex();
    std::vector<std::array<size_t,3>> faceColors;
    if(!sample_original_face_colors(textured,faceColors,[&]{if(check)check();return false;}) || faceColors.size()!=textured.indices.size())throw std::runtime_error("TEXTURED_SOURCE_SAMPLE_FAILED");
    if(check)check();
    indexed_triangle_set its;its.vertices.reserve(textured.vertices.size());its.indices.reserve(textured.indices.size());
    const float scale=units=="gltf-meters-to-mm"?1000.f:1.f;
    for(const auto& vertex:textured.vertices)its.vertices.emplace_back(vertex[0]*scale,-vertex[2]*scale,vertex[1]*scale);
    for(const auto& face:textured.indices){
        for(auto index:face)if(index<0 || size_t(index)>=its.vertices.size())throw std::runtime_error("TEXTURED_SOURCE_FACE_INVALID");
        its.indices.emplace_back(face[0],face[1],face[2]);
    }
    Model model;auto* object=model.add_object();object->name=file.filename().u8string();
    auto* volume=object->add_volume(TriangleMesh(std::move(its)),ModelVolumeType::MODEL_PART,false);
    object->add_instance();volume->config.set("extruder",1);
    TriangleSelector selector(volume->mesh());
    std::map<std::array<size_t,3>,std::pair<size_t,double>> cache;
    double total=0,maximum=0;std::vector<double> distances;distances.reserve(faceColors.size());
    Sha256Digest faceDigest;
    for(size_t i=0;i<faceColors.size();++i){
        if(check && i%1024==0)check();
        const auto& color=faceColors[i];auto match=cache.find(color);
        if(match==cache.end()){
            size_t best=0;double distance=std::numeric_limits<double>::infinity();
            for(size_t id=0;id<rgba.size();++id){const double delta=compute_delta_e(color,rgba[id]);if(delta<distance){best=id;distance=delta;}}
            if(!std::isfinite(distance))throw std::runtime_error("TEXTURED_SOURCE_COLOR_DISTANCE_INVALID");
            match=cache.emplace(color,std::make_pair(best,distance)).first;
        }
        const auto id=match->second.first;const double distance=match->second.second;
        selector.set_facet(int(i),static_cast<EnforcerBlockerType>(int(EnforcerBlockerType::Extruder1)+int(id)));
        const std::array<unsigned char,4> record{static_cast<unsigned char>(color[0]),static_cast<unsigned char>(color[1]),static_cast<unsigned char>(color[2]),static_cast<unsigned char>(id)};
        if(!faceDigest.update(record.data(),record.size()))throw std::runtime_error("HASH_FAILED");
        distances.push_back(distance);total+=distance;maximum=std::max(maximum,distance);
    }
    volume->mmu_segmentation_facets.set(selector);
    // Keep the authored UV channel. No repair/subdivision/recentering is run.
    volume->texture_uv.reserve(textured.indices.size()*3);
    for(const auto& face:textured.indices)for(int index:face)volume->texture_uv.emplace_back(textured.uvs.at(size_t(index))[0],textured.uvs.at(size_t(index))[1]);
    model.texture_mesh=std::make_shared<TexturedMesh>(std::move(textured));
    config.set_key_value("filament_colour",new ConfigOptionStrings(colors));
    config.set_key_value("filament_is_mixed",new ConfigOptionBools(std::vector<unsigned char>(colors.size(),0)));
    config.set_key_value("filament_mixed_components",new ConfigOptionStrings(std::vector<std::string>(colors.size())));
    config.set_key_value("filament_mixed_sublayer_ratios",new ConfigOptionStrings(std::vector<std::string>(colors.size())));
    const auto bounds=volume->mesh().bounding_box();
    const auto p95=size_t(.95*double(distances.size()-1));std::nth_element(distances.begin(),distances.begin()+p95,distances.end());
    if(file_sha256(path)!=sourceHash)throw std::runtime_error("TEXTURED_SOURCE_CHANGED");
    evidence=Json{{"schemaVersion",1},{"mode","base-color-face-palette-v1"},{"sourceSha256",sourceHash},
        {"sourceJsonSha256",json_sha256(document)},{"textureSources",textureSources},{"uvSha256",uvHash},
        {"paletteSha256",json_sha256(palette)},{"unitPolicy",units},{"unitScaleToMm",scale},
        {"placementContextSha256",json_sha256(policy.at("placementContext"))},
        {"worldTransformPolicy","assimp-pretransform-vertices-gltf-y-up-to-z-up"},{"sourceSceneSha256",json_sha256(document.value("nodes",Json::array()))},
        {"faceMaterialSha256",faceDigest.final_hex()},{"geometryPreserved",true},{"faceCount",faceColors.size()},
        {"sourceBoundsMm",{{"min",{bounds.min.x(),bounds.min.y(),bounds.min.z()}},{"max",{bounds.max.x(),bounds.max.y(),bounds.max.z()}}}},
        {"colorError",{{"metric","CIEDE2000-per-source-face-unweighted"},{"mean",total/faceColors.size()},{"p95",distances[p95]},{"max",maximum}}},
        {"warnings",Json::array({"PRINT_PALETTE_APPROXIMATES_BASE_COLOR","PBR_LIGHTING_ROUGHNESS_METALLIC_ALPHA_NOT_EXTRUSION"})}};
    evidence["candidateSha256"]=json_sha256(evidence);
    evidence["accepted"]=policy.value("acceptedCandidateSha256",std::string())==evidence.at("candidateSha256");
    return model;
}
#endif
