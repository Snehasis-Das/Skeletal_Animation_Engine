#include "gltf/GltfLoader.h"
#include "gltf/GltfTypes.h"
#include "animation/Skeleton.h"

#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <iostream>
#include <vector>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace gltf
{
    static bool readBinaryFile(const std::string& path,
                              std::vector<uint8_t>& outData)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file) return false;

        file.seekg(0, std::ios::end);
        size_t size = file.tellg();
        file.seekg(0, std::ios::beg);

        outData.resize(size);
        file.read(reinterpret_cast<char*>(outData.data()), size);
        return true;
    }

    static void readFloatAccessor(
        const std::vector<uint8_t>& bin,
        const gltf::Accessor& acc,
        const gltf::BufferView& view,
        std::vector<float>& out)
    {
        const float* ptr =
            reinterpret_cast<const float*>(
                bin.data() + view.byteOffset + acc.byteOffset);

        out.assign(ptr, ptr + acc.count);
    }

    static void readVec3Accessor(
        const std::vector<uint8_t>& bin,
        const gltf::Accessor& acc,
        const gltf::BufferView& view,
        std::vector<glm::vec3>& out)
    {
        const float* ptr =
            reinterpret_cast<const float*>(
                bin.data() + view.byteOffset + acc.byteOffset);

        out.resize(acc.count);
        for (uint32_t i = 0; i < acc.count; ++i)
            out[i] = glm::vec3(ptr[i * 3 + 0], ptr[i * 3 + 1], ptr[i * 3 + 2]);
    }

    static void readQuatAccessor(
        const std::vector<uint8_t>& bin,
        const gltf::Accessor& acc,
        const gltf::BufferView& view,
        std::vector<glm::quat>& out)
    {
        const float* ptr =
            reinterpret_cast<const float*>(
                bin.data() + view.byteOffset + acc.byteOffset);

        out.resize(acc.count);
        for (uint32_t i = 0; i < acc.count; ++i)
            out[i] = glm::quat(
                ptr[i * 4 + 3], // w
                ptr[i * 4 + 0],
                ptr[i * 4 + 1],
                ptr[i * 4 + 2]
            );
    }

    // ============================================================
    // MESH
    // ============================================================
    bool GltfLoader::loadMesh(const std::string& gltfPath,
                              graphics::Mesh& outMesh)
    {
        std::ifstream file(gltfPath);
        if (!file) return false;

        json j;
        file >> j;

        std::string baseDir =
            gltfPath.substr(0, gltfPath.find_last_of("/\\") + 1);

        std::vector<uint8_t> bin;
        if (!readBinaryFile(baseDir + j["buffers"][0]["uri"].get<std::string>(), bin))
            return false;

        // ---- BufferViews ----
        std::vector<BufferView> bufferViews;
        for (auto& bv : j["bufferViews"]) {
            BufferView v;
            v.buffer = bv["buffer"];
            v.byteOffset = bv.value("byteOffset", 0);
            v.byteLength = bv["byteLength"];
            v.byteStride = bv.value("byteStride", 0);
            bufferViews.push_back(v);
        }

        // ---- Accessors ----
        std::vector<Accessor> accessors;
        for (auto& a : j["accessors"]) {
            Accessor acc;
            acc.bufferView = a["bufferView"];
            acc.byteOffset = a.value("byteOffset", 0);
            acc.count = a["count"];
            acc.componentType = a["componentType"];
            acc.type = a["type"];
            accessors.push_back(acc);
        }

        auto& prim = j["meshes"][0]["primitives"][0];

        const Accessor& posAcc = accessors[prim["attributes"]["POSITION"]];
        const Accessor& jointAcc = accessors[prim["attributes"]["JOINTS_0"]];
        const Accessor& weightAcc = accessors[prim["attributes"]["WEIGHTS_0"]];
        const Accessor& idxAcc = accessors[prim["indices"]];

        const BufferView& posView = bufferViews[posAcc.bufferView];
        const BufferView& jointView = bufferViews[jointAcc.bufferView];
        const BufferView& weightView = bufferViews[weightAcc.bufferView];
        const BufferView& idxView = bufferViews[idxAcc.bufferView];

        // ---- Vertices ----
        outMesh.vertices.resize(posAcc.count);

        const float* posPtr =
            reinterpret_cast<const float*>(
                bin.data() + posView.byteOffset + posAcc.byteOffset);

        const uint8_t* jointPtr =
            reinterpret_cast<const uint8_t*>(
                bin.data() + jointView.byteOffset + jointAcc.byteOffset);

        const float* weightPtr =
            reinterpret_cast<const float*>(
                bin.data() + weightView.byteOffset + weightAcc.byteOffset);

        for (uint32_t i = 0; i < posAcc.count; ++i) {
            outMesh.vertices[i].position = {
                posPtr[i * 3 + 0],
                posPtr[i * 3 + 1],
                posPtr[i * 3 + 2]
            };

            outMesh.vertices[i].joints = glm::ivec4(
                jointPtr[i * 4 + 0],
                jointPtr[i * 4 + 1],
                jointPtr[i * 4 + 2],
                jointPtr[i * 4 + 3]
            );

            glm::vec4 w(
                weightPtr[i * 4 + 0],
                weightPtr[i * 4 + 1],
                weightPtr[i * 4 + 2],
                weightPtr[i * 4 + 3]
            );

            // normalize weights (GLTF allows non-normalized)
            float sum = w.x + w.y + w.z + w.w;
            outMesh.vertices[i].weights = (sum > 0.0f) ? w / sum : w;
        }

        // ---- Indices ----
        outMesh.indices.resize(idxAcc.count);
        const uint8_t* idxBase =
            bin.data() + idxView.byteOffset + idxAcc.byteOffset;

        if (idxAcc.componentType == 5123) {
            const uint16_t* p = reinterpret_cast<const uint16_t*>(idxBase);
            for (uint32_t i = 0; i < idxAcc.count; ++i)
                outMesh.indices[i] = p[i];
        }
        else if (idxAcc.componentType == 5125) {
            const uint32_t* p = reinterpret_cast<const uint32_t*>(idxBase);
            for (uint32_t i = 0; i < idxAcc.count; ++i)
                outMesh.indices[i] = p[i];
        }
        else {
            std::cerr << "Unsupported index type\n";
            return false;
        }

        return true;
    }

    // ============================================================
    // SKELETON
    // ============================================================
    static void readMat4Accessor(const std::vector<uint8_t>& bin,
                                 const Accessor& acc,
                                 const BufferView& view,
                                 std::vector<glm::mat4>& out)
    {
        const float* ptr =
            reinterpret_cast<const float*>(
                bin.data() + view.byteOffset + acc.byteOffset);

        out.resize(acc.count);
        for (uint32_t i = 0; i < acc.count; ++i)
            memcpy(glm::value_ptr(out[i]), ptr + i * 16, sizeof(float) * 16);
    }

    static glm::mat4 computeGlobal(int i,
                                   const std::vector<Node>& nodes,
                                   std::vector<glm::mat4>& cache)
    {
        if (cache[i] != glm::mat4(0.0f))
            return cache[i];

        if (nodes[i].parent == -1)
            cache[i] = nodes[i].localTransform;
        else
            cache[i] = computeGlobal(nodes[i].parent, nodes, cache) *
                       nodes[i].localTransform;

        return cache[i];
    }

    bool GltfLoader::loadSkeleton(const std::string& gltfPath,
                                  animation::Skeleton& outSkeleton)
    {
        std::ifstream file(gltfPath);
        if (!file) return false;

        json j;
        file >> j;

        std::string baseDir =
            gltfPath.substr(0, gltfPath.find_last_of("/\\") + 1);

        std::vector<uint8_t> bin;
        if (!readBinaryFile(baseDir + j["buffers"][0]["uri"].get<std::string>(), bin))
            return false;
            
        // ---- BufferViews ----
        std::vector<BufferView> bufferViews;
        for (auto& bv : j["bufferViews"]) {
            BufferView v;
            v.buffer     = bv["buffer"];
            v.byteOffset = bv.value("byteOffset", 0);
            v.byteLength = bv["byteLength"];
            bufferViews.push_back(v);
        }

        // ---- Accessors ----
        std::vector<Accessor> accessors;
        for (auto& a : j["accessors"]) {
            Accessor acc;
            acc.bufferView    = a["bufferView"];
            acc.byteOffset    = a.value("byteOffset", 0);
            acc.count         = a["count"];
            acc.componentType = a["componentType"];
            acc.type          = a["type"];
            accessors.push_back(acc);
        }

        // ---- Nodes ----
        std::vector<Node> nodes(j["nodes"].size());
        for (size_t i = 0; i < nodes.size(); ++i) {
            auto& n = j["nodes"][i];
            nodes[i].name = n.value("name", "");

            if (n.contains("children"))
                nodes[i].children = n["children"].get<std::vector<int>>();

            glm::vec3 t(0), s(1);
            glm::quat r(1, 0, 0, 0);

            if (n.contains("translation"))
                t = glm::make_vec3(n["translation"].get<std::vector<float>>().data());
            if (n.contains("rotation"))
                r = glm::make_quat(n["rotation"].get<std::vector<float>>().data());
            if (n.contains("scale"))
                s = glm::make_vec3(n["scale"].get<std::vector<float>>().data());

            nodes[i].localTransform =
                glm::translate(glm::mat4(1.0f), t) *
                glm::mat4_cast(r) *
                glm::scale(glm::mat4(1.0f), s);
        }

        for (size_t i = 0; i < nodes.size(); ++i)
            for (int c : nodes[i].children)
                nodes[c].parent = (int)i;

        // ---- Skin ----
        auto& skinJson = j["skins"][0];
        std::vector<int> joints = skinJson["joints"].get<std::vector<int>>();

        // ---- Inverse bind matrices ----
        int ibAccessorIndex = skinJson["inverseBindMatrices"].get<int>();

        const Accessor& ibAcc = accessors[ibAccessorIndex];
        const BufferView& ibView = bufferViews[ibAcc.bufferView];

        std::vector<glm::mat4> inverseBind;
        readMat4Accessor(bin, ibAcc, ibView, inverseBind);

        // ---- Global bind transforms ----
        std::vector<glm::mat4> global(nodes.size(), glm::mat4(0.0f));
        for (size_t i = 0; i < nodes.size(); ++i)
            computeGlobal((int)i, nodes, global);

        // ---- Skeleton ----
        outSkeleton.bones.clear();
        outSkeleton.bones.reserve(joints.size());

        for (size_t i = 0; i < joints.size(); ++i) {
            int node = joints[i];

            animation::Bone b;
            b.name = nodes[node].name;
            b.inverseBindMatrix = inverseBind[i];
            b.bindGlobalMatrix = global[node];

            b.parentIndex = -1;
            int parentNode = nodes[node].parent;
            for (size_t j = 0; j < joints.size(); ++j)
                if (joints[j] == parentNode)
                    b.parentIndex = (int)j;

            outSkeleton.bones.push_back(b);
        }

        return true;
    }

    bool GltfLoader::loadAnimation(
        const std::string& gltfPath,
        const animation::Skeleton& skeleton,
        animation::AnimationClip& outClip)
    {
        std::ifstream file(gltfPath);
        if (!file) return false;

        json j;
        file >> j;

        if (!j.contains("animations"))
            return false;

        std::string baseDir =
            gltfPath.substr(0, gltfPath.find_last_of("/\\") + 1);

        std::vector<uint8_t> bin;
        if (!readBinaryFile(baseDir + j["buffers"][0]["uri"].get<std::string>(), bin))
            return false;

        // ---- BufferViews ----
        std::vector<BufferView> bufferViews;
        for (auto& bv : j["bufferViews"]) {
            BufferView v;
            v.buffer = bv["buffer"];
            v.byteOffset = bv.value("byteOffset", 0);
            v.byteLength = bv["byteLength"];
            bufferViews.push_back(v);
        }

        // ---- Accessors ----
        std::vector<Accessor> accessors;
        for (auto& a : j["accessors"]) {
            Accessor acc;
            acc.bufferView = a["bufferView"];
            acc.byteOffset = a.value("byteOffset", 0);
            acc.count = a["count"];
            acc.componentType = a["componentType"];
            acc.type = a["type"];
            accessors.push_back(acc);
        }

        // ---- Node → Bone mapping ----
        // skin.joints order == skeleton.bones order
        std::unordered_map<int, int> nodeToBone;
        for (size_t i = 0; i < skeleton.bones.size(); ++i)
            nodeToBone[skeleton.bones[i].parentIndex == -1
                    ? j["skins"][0]["joints"][i].get<int>()
                    : j["skins"][0]["joints"][i].get<int>()] = (int)i;

        auto& anim = j["animations"][0];
        outClip.name = anim.value("name", "");
        outClip.tracks.resize(skeleton.bones.size());

        // ---- Samplers ----
        struct SamplerData {
            std::vector<float> times;
            std::vector<glm::vec3> vec3;
            std::vector<glm::quat> quat;
        };

        std::vector<SamplerData> samplers(anim["samplers"].size());

        for (size_t i = 0; i < samplers.size(); ++i) {
            int inAcc = anim["samplers"][i]["input"];
            int outAcc = anim["samplers"][i]["output"];

            const Accessor& inA = accessors[inAcc];
            const BufferView& inV = bufferViews[inA.bufferView];

            readFloatAccessor(bin, inA, inV, samplers[i].times);

            outClip.duration =
                std::max(outClip.duration,
                        samplers[i].times.back());

            const Accessor& outA = accessors[outAcc];
            const BufferView& outV = bufferViews[outA.bufferView];

            if (outA.type == "VEC3")
                readVec3Accessor(bin, outA, outV, samplers[i].vec3);
            else if (outA.type == "VEC4")
                readQuatAccessor(bin, outA, outV, samplers[i].quat);
        }

        // ---- Channels ----
        for (auto& ch : anim["channels"]) {
            int samplerIndex = ch["sampler"];
            int nodeIndex = ch["target"]["node"];
            std::string path = ch["target"]["path"];

            if (!nodeToBone.count(nodeIndex))
                continue;

            int boneIndex = nodeToBone[nodeIndex];
            auto& track = outClip.tracks[boneIndex];
            auto& s = samplers[samplerIndex];

            if (path == "translation") {
                for (size_t i = 0; i < s.times.size(); ++i)
                    track.translations.push_back({ s.times[i], s.vec3[i] });
            }
            else if (path == "rotation") {
                for (size_t i = 0; i < s.times.size(); ++i)
                    track.rotations.push_back({ s.times[i], s.quat[i] });
            }
            else if (path == "scale") {
                for (size_t i = 0; i < s.times.size(); ++i)
                    track.scales.push_back({ s.times[i], s.vec3[i] });
            }
        }

        return true;
    }
}