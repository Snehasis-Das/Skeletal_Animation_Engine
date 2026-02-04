#pragma once

#include <string>

#include "graphics/Mesh.h"
#include "animation/Skeleton.h"
#include "animation/AnimationClip.h"

namespace gltf
{
    class GltfLoader
    {
    public:
        // Loads a GLTF mesh (positions + indices only, for now)
        // Returns true on success
        static bool loadMesh(
            const std::string& gltfPath,
            graphics::Mesh& outMesh
        );

        static bool loadSkeleton(
            const std::string& gltfPath,
            animation::Skeleton& outSkeleton
        );

        static bool loadAnimation(
            const std::string& gltfPath,
            const animation::Skeleton& skeleton,
            animation::AnimationClip& outClip
        );
    };
}
