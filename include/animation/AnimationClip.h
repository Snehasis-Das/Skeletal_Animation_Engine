#pragma once

#include <vector>
#include <string>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

namespace animation
{
    struct KeyframeVec3
    {
        float time;
        glm::vec3 value;
    };

    struct KeyframeQuat
    {
        float time;
        glm::quat value;
    };

    struct BoneTrack
    {
        // One track per bone
        std::vector<KeyframeVec3> translations;
        std::vector<KeyframeQuat> rotations;
        std::vector<KeyframeVec3> scales;
    };

    class AnimationClip
    {
    public:
        std::string name;
        float duration = 0.0f;   // max time of animation

        // Indexed by bone index (same order as Skeleton.bones)
        std::vector<BoneTrack> tracks;
    };
}
