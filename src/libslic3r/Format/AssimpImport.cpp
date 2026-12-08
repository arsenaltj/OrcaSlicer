#include "AssimpImport.hpp"

#include "../TexturePainting.hpp"
#include "ResourcePathUtils.hpp"

#include <assimp/Importer.hpp>
#ifdef _WIN32
#include "../Utils.hpp"
#include <assimp/DefaultIOStream.h>
#include <assimp/DefaultIOSystem.h>
#include <boost/nowide/convert.hpp>
#endif
#include <assimp/color4.h>
#include <assimp/config.h>
#include <assimp/material.h>
#include <assimp/GltfMaterial.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <assimp/texture.h>
#include <assimp/types.h>
#include <assimp/vector3.h>
#include <boost/algorithm/string/predicate.hpp>
#include <boost/filesystem.hpp>
#include <boost/filesystem/path.hpp>
#include <boost/log/trivial.hpp>
#include <boost/nowide/fstream.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <chrono>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace Slic3r {
namespace {

#ifdef _WIN32
// Assimp's default Windows I/O can open paths through the ANSI code page.
// Use wide filenames for the extended path passed by the model loader.
class ExtendedAssimpStream final : public Assimp::DefaultIOStream
{
public:
    ExtendedAssimpStream(FILE* file, const char* path) : DefaultIOStream(file, path) {}
};

class ExtendedAssimpIO final : public Assimp::DefaultIOSystem
{
public:
    explicit ExtendedAssimpIO(bool uri_dependencies) : m_uri_dependencies(uri_dependencies) {}

    bool Exists(const char* path) const override
    {
        boost::system::error_code error;
        return path && boost::filesystem::is_regular_file(wide_path(path), error);
    }

    Assimp::IOStream* Open(const char* path, const char* mode) override
    {
        if (!path || !mode)
            return nullptr;
        std::unique_ptr<FILE, decltype(&std::fclose)> file(
            ::_wfopen(wide_path(path).c_str(), boost::nowide::widen(mode).c_str()), &std::fclose);
        if (!file)
            return nullptr;
        auto* stream = new ExtendedAssimpStream(file.get(), path);
        file.release();
        return stream;
    }

private:
    boost::filesystem::path wide_path(const char* path) const
    {
        const auto to_native = [](const std::string& name) {
            return Slic3r::extended_path(boost::filesystem::path(boost::nowide::widen(name)).lexically_normal());
        };
        const auto native = to_native(path);
        if (!m_uri_dependencies || std::strchr(path, '%') == nullptr) return native;
        boost::system::error_code error;
        if (boost::filesystem::is_regular_file(native, error)) return native;
        const auto decoded = resource_path::percent_decode_copy(path);
        if (decoded.find('\0') != std::string::npos) return native;
        return to_native(decoded);
    }

    bool m_uri_dependencies;
};
#endif

// Opt-in CPU attribution; only a few clock reads per mesh, never per vertex.
// Keep this inside the importer so UI and caller contracts stay unchanged.
struct AssimpImportTiming {
    enum Stage { Setup, ReadFile, Materials, Reserve, Vertices, Faces, Finalize, Count };
    bool enabled {false};
    std::chrono::steady_clock::time_point started {}, previous {};
    std::array<double, Count> milliseconds {};
    AssimpImportTiming() {
        const char* value = std::getenv("ORCASLICER_ASSIMP_TIMING");
        enabled = value && std::strcmp(value, "1") == 0;
        if (enabled) started = previous = std::chrono::steady_clock::now();
    }
    void mark(Stage stage) {
        if (!enabled) return;
        const auto now = std::chrono::steady_clock::now();
        milliseconds[stage] += std::chrono::duration<double, std::milli>(now - previous).count();
        previous = now;
    }
    ~AssimpImportTiming() {
        if (!enabled) return;
        mark(Finalize);
        BOOST_LOG_TRIVIAL(info) << "Assimp load timing: setup_ms=" << milliseconds[Setup]
            << " read_file_ms=" << milliseconds[ReadFile] << " materials_ms=" << milliseconds[Materials]
            << " reserve_ms=" << milliseconds[Reserve] << " vertices_ms=" << milliseconds[Vertices]
            << " faces_ms=" << milliseconds[Faces] << " finalize_ms=" << milliseconds[Finalize]
            << " total_ms=" << std::chrono::duration<double, std::milli>(previous - started).count();
    }
};

void clear_textured_mesh(TexturedMesh& out)
{
    out.vertices.clear();
    out.indices.clear();
    out.uvs.clear();
    out.uv_coords.clear();
    out.uv_indices.clear();
    out.textures.clear();
    out.material_ids.clear();
    out.material_texture_map.clear();
    out.material_colors.clear();
    out.precomputed_vertex_colors.clear();
    out.precomputed_face_colors.clear();
}

void set_error_message(std::string* error_message, const std::string& message)
{
    if (error_message)
        *error_message = message;
}

bool is_fbx_path(const std::string& path)
{
    return boost::algorithm::iends_with(path, ".fbx");
}

bool should_flip_uvs(const std::string& path)
{
    return boost::algorithm::iends_with(path, ".fbx") ||
           boost::algorithm::iends_with(path, ".glb");
}

unsigned int assimp_import_flags(const std::string& path)
{
    // TexturedMesh does not retain Assimp normals. For GLB, consumers rebuild
    // them from triangles; keep other formats' processing unchanged.
    unsigned int flags = aiProcess_Triangulate
                       | aiProcess_PreTransformVertices
                       | aiProcess_SortByPType;
    if (!boost::algorithm::iends_with(path, ".glb"))
        flags |= aiProcess_GenNormals;
    if (should_flip_uvs(path))
        flags |= aiProcess_FlipUVs;
    return flags;
}

void configure_importer(Assimp::Importer& importer, const std::string& path, unsigned int flags)
{
    importer.SetPropertyInteger(AI_CONFIG_PP_SBP_REMOVE,
        aiPrimitiveType_POINT | aiPrimitiveType_LINE);

    if (flags & aiProcess_PreTransformVertices)
        importer.SetPropertyBool(AI_CONFIG_PP_PTV_KEEP_HIERARCHY, true);

    if (is_fbx_path(path)) {
        importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_READ_ALL_GEOMETRY_LAYERS, true);
        importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_READ_MATERIALS, true);
        importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_READ_TEXTURES, true);
        importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_READ_ANIMATIONS, false);
        importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_READ_LIGHTS, false);
        importer.SetPropertyBool(AI_CONFIG_IMPORT_FBX_READ_CAMERAS, false);
    }
}

bool read_external_texture_file(const boost::filesystem::path& path, TextureImage& out)
{
    boost::nowide::ifstream file(path.string(), std::ios::binary | std::ios::ate);
    if (!file.is_open())
        return false;

    const std::streamoff size = file.tellg();
    if (size <= 0)
        return false;
    if (static_cast<uintmax_t>(size) > static_cast<uintmax_t>(std::numeric_limits<size_t>::max()))
        return false;

    file.seekg(0);
    out.width = -1;
    out.height = -1;
    out.channels = 0;
    out.data.resize(static_cast<size_t>(size));
    file.read(reinterpret_cast<char*>(out.data.data()), size);
    if (!file && !file.eof()) {
        out.data.clear();
        return false;
    }
    return true;
}

bool read_embedded_texture(const aiTexture& texture, TextureImage& out)
{
    out.data.clear();
    if (texture.mHeight == 0) {
        if (texture.mWidth == 0)
            return false;
        out.width = -1;
        out.height = -1;
        out.channels = 0;
        out.data.assign(
            reinterpret_cast<const unsigned char*>(texture.pcData),
            reinterpret_cast<const unsigned char*>(texture.pcData) + texture.mWidth);
        return !out.data.empty();
    }

    if (texture.mWidth == 0 || texture.mHeight == 0)
        return false;
    if (texture.mWidth > static_cast<unsigned int>(std::numeric_limits<int>::max()) ||
        texture.mHeight > static_cast<unsigned int>(std::numeric_limits<int>::max())) {
        return false;
    }
    const size_t width = static_cast<size_t>(texture.mWidth);
    const size_t height = static_cast<size_t>(texture.mHeight);
    if (width > std::numeric_limits<size_t>::max() / height ||
        width * height > std::numeric_limits<size_t>::max() / 4) {
        return false;
    }

    out.width = static_cast<int>(texture.mWidth);
    out.height = static_cast<int>(texture.mHeight);
    out.channels = 4;
    const size_t pixel_count = width * height;
    out.data.resize(pixel_count * 4);
    for (size_t i = 0; i < pixel_count; ++i) {
        const aiTexel& texel = texture.pcData[i];
        out.data[i * 4 + 0] = texel.r;
        out.data[i * 4 + 1] = texel.g;
        out.data[i * 4 + 2] = texel.b;
        out.data[i * 4 + 3] = texel.a;
    }
    return !out.data.empty();
}

bool get_material_texture(const aiMaterial& material, aiString& texture_path)
{
    if (material.GetTextureCount(aiTextureType_DIFFUSE) > 0 &&
        material.GetTexture(aiTextureType_DIFFUSE, 0, &texture_path) == AI_SUCCESS) {
        return true;
    }

    if (material.GetTextureCount(aiTextureType_BASE_COLOR) > 0 &&
        material.GetTexture(aiTextureType_BASE_COLOR, 0, &texture_path) == AI_SUCCESS) {
        return true;
    }

    return false;
}

std::array<float, 4> get_material_color(const aiMaterial& material)
{
    aiColor4D color(1.f, 1.f, 1.f, 1.f);
    if (material.Get(AI_MATKEY_BASE_COLOR, color) == AI_SUCCESS)
        return {color.r, color.g, color.b, color.a};
    if (material.Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS)
        return {color.r, color.g, color.b, color.a};
    return {1.f, 1.f, 1.f, 1.f};
}

bool collect_mesh(const aiMesh& mesh, size_t& vertex_offset, TexturedMesh& out, std::string& error,
                  std::vector<std::array<float, 4>>* raw_vertex_colors, bool precompute_colors,
                  AssimpImportTiming& timing)
{
    if (mesh.mNumVertices > static_cast<size_t>(std::numeric_limits<int>::max()) - vertex_offset) {
        error = "Assimp mesh has too many vertices for TexturedMesh indices";
        return false;
    }

    const auto factor = mesh.mMaterialIndex < out.material_colors.size()
        ? out.material_colors[mesh.mMaterialIndex] : std::array<float, 4>{1.f, 1.f, 1.f, 1.f};
    std::array<float, 4> previous_color {}, previous_converted {};
    bool previous_color_ready = false;
    for (unsigned int i = 0; i < mesh.mNumVertices; ++i) {
        const aiVector3D& v = mesh.mVertices[i];
        out.vertices.push_back({v.x, v.y, v.z});
        const aiColor4D color = mesh.HasVertexColors(0) ? mesh.mColors[0][i] : aiColor4D(1.f, 1.f, 1.f, 1.f);
        if (raw_vertex_colors) {
            raw_vertex_colors->push_back({color.r, color.g, color.b, color.a});
        }
        if (precompute_colors) {
            const std::array<float, 4> input {color.r, color.g, color.b, color.a};
            std::array<float, 4> converted;
            // The material factor is fixed for this mesh. Reuse only identical
            // RGBA bits, preserving signed zero, alpha and invalid-value checks.
            if (previous_color_ready && std::memcmp(input.data(), previous_color.data(), sizeof(input)) == 0) {
                converted = previous_converted;
            } else {
                converted = input;
                for (size_t channel = 0; channel < converted.size(); ++channel) {
                    const float value = converted[channel] * factor[channel];
                    if (!std::isfinite(value)) {
                        error = "Assimp mesh has a non-finite vertex or material color";
                        return false;
                    }
                    const float linear = std::clamp(value, 0.f, 1.f);
                    converted[channel] = channel == 3 ? linear : linear <= 0.0031308f
                        ? 12.92f * linear : 1.055f * std::pow(linear, 1.f / 2.4f) - 0.055f;
                }
                previous_color = input;
                previous_converted = converted;
                previous_color_ready = true;
            }
            out.precomputed_vertex_colors.push_back(converted);
        }

        if (mesh.HasTextureCoords(0)) {
            const aiVector3D& uv = mesh.mTextureCoords[0][i];
            out.uvs.push_back({uv.x, uv.y});
        } else {
            out.uvs.push_back({0.f, 0.f});
        }
    }

    timing.mark(AssimpImportTiming::Vertices);
    const int material_index = static_cast<int>(mesh.mMaterialIndex);
    for (unsigned int i = 0; i < mesh.mNumFaces; ++i) {
        const aiFace& face = mesh.mFaces[i];
        if (face.mNumIndices != 3)
            continue;
        if (face.mIndices[0] >= mesh.mNumVertices ||
            face.mIndices[1] >= mesh.mNumVertices ||
            face.mIndices[2] >= mesh.mNumVertices) {
            error = "Assimp mesh face index is out of bounds";
            return false;
        }
        out.indices.push_back({
            static_cast<int>(static_cast<size_t>(face.mIndices[0]) + vertex_offset),
            static_cast<int>(static_cast<size_t>(face.mIndices[1]) + vertex_offset),
            static_cast<int>(static_cast<size_t>(face.mIndices[2]) + vertex_offset)});
        out.material_ids.push_back(material_index);
        if (precompute_colors) {
            const auto& indices = out.indices.back();
            std::array<size_t, 3> average;
            for (size_t channel = 0; channel < average.size(); ++channel) {
                const float value = (out.precomputed_vertex_colors[indices[0]][channel] +
                                     out.precomputed_vertex_colors[indices[1]][channel] +
                                     out.precomputed_vertex_colors[indices[2]][channel]) / 3.f * 255.f;
                average[channel] = static_cast<size_t>(std::clamp(value, 0.f, 255.f));
            }
            out.precomputed_face_colors.push_back(average);
        }
    }

    timing.mark(AssimpImportTiming::Faces);
    vertex_offset += mesh.mNumVertices;
    return true;
}

void collect_materials(const aiScene& scene, const boost::filesystem::path& base_dir, TexturedMesh& out)
{
    out.material_texture_map.assign(scene.mNumMaterials, -1);
    out.material_colors.assign(scene.mNumMaterials, {1.f, 1.f, 1.f, 1.f});

    for (unsigned int material_index = 0; material_index < scene.mNumMaterials; ++material_index) {
        const aiMaterial* material = scene.mMaterials[material_index];
        if (!material)
            continue;

        out.material_colors[material_index] = get_material_color(*material);

        aiString texture_path;
        if (!get_material_texture(*material, texture_path))
            continue;

        TextureImage image;
        const aiTexture* embedded_texture = scene.GetEmbeddedTexture(texture_path.C_Str());
        if (embedded_texture) {
            if (!read_embedded_texture(*embedded_texture, image))
                continue;
        } else {
            const boost::filesystem::path resolved = resource_path::resolve_external_resource_path(
                base_dir, texture_path.C_Str(), "Assimp texture");
            if (resolved.empty()) {
                BOOST_LOG_TRIVIAL(warning) << "AssimpImport: texture file not found: "
                                           << texture_path.C_Str();
                continue;
            }
            if (!read_external_texture_file(resolved, image)) {
                BOOST_LOG_TRIVIAL(warning) << "AssimpImport: failed to read texture: "
                                           << resolved;
                continue;
            }
        }

        out.material_texture_map[material_index] = static_cast<int>(out.textures.size());
        out.textures.push_back(std::move(image));
    }
}

std::string scene_failure_summary(const std::string& path, const char* assimp_error)
{
    std::ostringstream ss;
    ss << "Assimp failed to import " << path;
    if (assimp_error && assimp_error[0] != '\0')
        ss << ": " << assimp_error;
    return ss.str();
}

} // namespace

bool load_assimp_textured_model(const std::string& path, TexturedMesh& out, std::string* error_message,
                               std::vector<std::array<float, 4>>* raw_vertex_colors,
                               AssimpRawColorPolicy raw_color_policy,
                               std::vector<AssimpMaterialPreview>* preview_materials)
{
    AssimpImportTiming timing;
    clear_textured_mesh(out);
    if (raw_vertex_colors) raw_vertex_colors->clear();
    if (preview_materials) preview_materials->clear();

    Assimp::Importer importer;
#ifdef _WIN32
    const bool uri_dependencies = boost::iends_with(path, ".gltf");
    if (uri_dependencies || path.rfind("\\\\?\\", 0) == 0)
        importer.SetIOHandler(new ExtendedAssimpIO(uri_dependencies));
#endif
    const unsigned int flags = assimp_import_flags(path);
    configure_importer(importer, path, flags);

    timing.mark(AssimpImportTiming::Setup);
    const aiScene* scene = importer.ReadFile(path, flags);
    timing.mark(AssimpImportTiming::ReadFile);
    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
        const std::string message = scene_failure_summary(path, importer.GetErrorString());
        BOOST_LOG_TRIVIAL(error) << "AssimpImport: " << message;
        set_error_message(error_message, message);
        return false;
    }

    if (scene->mNumMeshes == 0) {
        const std::string message = "Assimp scene has no meshes: " + path;
        BOOST_LOG_TRIVIAL(error) << "AssimpImport: " << message;
        set_error_message(error_message, message);
        return false;
    }

    collect_materials(*scene, boost::filesystem::path(path).parent_path(), out);
    if (preview_materials) {
        preview_materials->resize(scene->mNumMaterials);
        for (unsigned i=0;i<scene->mNumMaterials;++i) {
            const auto* material=scene->mMaterials[i];if(!material)continue;
            auto& preview=(*preview_materials)[i];
            aiString mode; if(material->Get(AI_MATKEY_GLTF_ALPHAMODE,mode)==AI_SUCCESS)
                preview.alpha_mode=mode.C_Str();
            material->Get(AI_MATKEY_GLTF_ALPHACUTOFF,preview.alpha_cutoff);
            aiString texture_path;
            const auto type=material->GetTextureCount(aiTextureType_BASE_COLOR)>0
                ?aiTextureType_BASE_COLOR:aiTextureType_DIFFUSE;
            preview.has_color_texture=material->GetTexture(type,0,&texture_path)==AI_SUCCESS;
            if(!preview.has_color_texture)continue;
            int wrap;
            auto gl_wrap=[](int value) {
                return value==aiTextureMapMode_Clamp?33071:value==aiTextureMapMode_Mirror?33648:10497;
            };
            if(material->Get(AI_MATKEY_MAPPINGMODE_U(type,0),wrap)==AI_SUCCESS)preview.wrap_s=gl_wrap(wrap);
            if(material->Get(AI_MATKEY_MAPPINGMODE_V(type,0),wrap)==AI_SUCCESS)preview.wrap_t=gl_wrap(wrap);
            material->Get(AI_MATKEY_GLTF_MAPPINGFILTER_MIN(type,0),preview.min_filter);
            material->Get(AI_MATKEY_GLTF_MAPPINGFILTER_MAG(type,0),preview.mag_filter);

        }
    }

    timing.mark(AssimpImportTiming::Materials);

    // Precomputed colors bypass texture sampling. Only use them for a glTF
    // scene with COLOR_0 and no color textures, including on other meshes.
    bool has_vertex_colors = false;
    bool has_color_texture = false;
    for (unsigned int i = 0; i < scene->mNumMeshes; ++i) {
        const aiMesh* mesh = scene->mMeshes[i];
        if (!mesh || !mesh->HasPositions())
            continue;
        has_vertex_colors |= mesh->HasVertexColors(0);
        aiString texture_path;
        if (mesh->mMaterialIndex < scene->mNumMaterials && scene->mMaterials[mesh->mMaterialIndex])
            has_color_texture |= get_material_texture(*scene->mMaterials[mesh->mMaterialIndex], texture_path);
    }
    const bool precompute_colors = has_vertex_colors && !has_color_texture &&
        (boost::algorithm::iends_with(path, ".glb") || boost::algorithm::iends_with(path, ".gltf"));
    if (precompute_colors && raw_color_policy == AssimpRawColorPolicy::FallbackOnly)
        raw_vertex_colors = nullptr;

    // GLB scenes can contain many material primitives. Reserve once for the
    // whole scene; reserving at each primitive copies every prior large array.
    if (boost::algorithm::iends_with(path, ".glb")) {
        size_t vertices = 0, faces = 0;
        bool bounded = true;
        for (unsigned int i = 0; i < scene->mNumMeshes; ++i) {
            const aiMesh* mesh = scene->mMeshes[i];
            if (!mesh || !mesh->HasPositions()) continue;
            if (mesh->mNumVertices > 8'000'000 - vertices || mesh->mNumFaces > 4'000'000 - faces) {
                bounded = false;
                break;
            }
            vertices += mesh->mNumVertices;
            faces += mesh->mNumFaces;
        }
        if (bounded) {
            out.vertices.reserve(vertices);
            out.uvs.reserve(vertices);
            out.indices.reserve(faces);
            out.material_ids.reserve(faces);
            if (raw_vertex_colors) raw_vertex_colors->reserve(vertices);
            if (precompute_colors) {
                out.precomputed_vertex_colors.reserve(vertices);
                out.precomputed_face_colors.reserve(faces);
            }
        }
    }

    timing.mark(AssimpImportTiming::Reserve);
    size_t vertex_offset = 0;
    for (unsigned int mesh_index = 0; mesh_index < scene->mNumMeshes; ++mesh_index) {
        const aiMesh* mesh = scene->mMeshes[mesh_index];
        if (!mesh || !mesh->HasPositions())
            continue;
        std::string mesh_error;
        if (!collect_mesh(*mesh, vertex_offset, out, mesh_error, raw_vertex_colors, precompute_colors, timing)) {
            const std::string message = mesh_error + ": " + path;
            BOOST_LOG_TRIVIAL(error) << "AssimpImport: " << message;
            set_error_message(error_message, message);
            clear_textured_mesh(out);
            return false;
        }
    }

    if (out.vertices.empty() || out.indices.empty()) {
        const std::string message = "Assimp extracted no valid triangles: " + path;
        BOOST_LOG_TRIVIAL(error) << "AssimpImport: " << message;
        set_error_message(error_message, message);
        clear_textured_mesh(out);
        return false;
    }

    BOOST_LOG_TRIVIAL(info) << "AssimpImport: loaded " << out.vertices.size()
                            << " vertices, " << out.indices.size()
                            << " triangles, " << out.textures.size()
                            << " textures from " << path;
    return true;
}

} // namespace Slic3r
