#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <glm/glm.hpp>

namespace gltf
{
    // ---- Raw buffer (binary blob) ----
    struct Buffer
    {
        std::string uri;
        uint32_t byteLength = 0;
    };

    // ---- View into a buffer ----
    struct BufferView
    {
        uint32_t buffer = 0;
        uint32_t byteOffset = 0;
        uint32_t byteLength = 0;
        uint32_t byteStride = 0; // optional (0 = tightly packed)
    };

    // ---- Typed interpretation of a bufferView ----
    struct Accessor
    {
        uint32_t bufferView = 0;
        uint32_t byteOffset = 0;
        uint32_t count = 0;

        uint32_t componentType = 0; // 5126 = float, 5123 = ushort, etc.
        std::string type;           // "SCALAR", "VEC2", "VEC3", "VEC4"
    };

    // ---- One draw call ----
    struct Primitive
    {
        int positionAccessor = -1;
        int indicesAccessor  = -1;
    };

    // ---- Mesh (collection of primitives) ----
    struct Mesh
    {
        std::vector<Primitive> primitives;
    };

    // ---- Skin (skeleton binding) ----
    struct Skin
    {
        std::vector<int> joints;          // indices into nodes[]
        int inverseBindAccessor = -1;     // accessor index
        int skeletonRoot = -1;             // optional, node index
    };

    // ---- Node (used for skeleton hierarchy) ----
    struct Node
    {
        std::string name;

        int parent = -1;
        std::vector<int> children;

        glm::mat4 localTransform = glm::mat4(1.0f);
    };


} // namespace gltf
