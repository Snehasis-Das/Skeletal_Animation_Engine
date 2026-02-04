#pragma once

#include <string>
#include <vector>

#include <glm/glm.hpp>

namespace animation
{
    struct Bone
    {
        std::string name;
        int parentIndex;              // -1 for root
        glm::mat4 inverseBindMatrix;  // from GLTF
        glm::mat4 bindGlobalMatrix;
    };

    class Skeleton
    {
    public:
        std::vector<Bone> bones;

        size_t size() const { return bones.size(); }
        bool empty() const { return bones.empty(); }
    };
}
