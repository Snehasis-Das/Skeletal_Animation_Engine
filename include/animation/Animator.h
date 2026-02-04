#pragma once

#include <vector>

#include <glm/glm.hpp>

#include "animation/Skeleton.h"
#include "animation/AnimationClip.h"

namespace animation
{
    class Animator
    {
    public:
        Animator(const Skeleton* skeleton);

        void play(const AnimationClip* clip);
        void update(float deltaTime);

        // Final matrices sent to GPU
        const std::vector<glm::mat4>& getBoneMatrices() const;

    private:
        const Skeleton* m_skeleton = nullptr;
        const AnimationClip* m_clip = nullptr;

        float m_time = 0.0f;

        // Local pose per bone
        std::vector<glm::vec3> m_localTranslation;
        std::vector<glm::quat> m_localRotation;
        std::vector<glm::vec3> m_localScale;

        // Global pose per bone
        std::vector<glm::mat4> m_globalPose;

        // Final skinning matrices
        std::vector<glm::mat4> m_finalMatrices;

        void evaluateLocalPose();
        void buildGlobalPose();
    };
}
