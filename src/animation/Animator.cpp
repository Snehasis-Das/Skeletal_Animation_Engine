#include "animation/Animator.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>

animation::Animator::Animator(const Skeleton* skeleton)
    : m_skeleton(skeleton)
{
    size_t count = skeleton->bones.size();

    m_localTranslation.resize(count, glm::vec3(0.0f));
    m_localRotation.resize(count, glm::quat(1, 0, 0, 0));
    m_localScale.resize(count, glm::vec3(1.0f));

    m_globalPose.resize(count, glm::mat4(1.0f));
    m_finalMatrices.resize(count, glm::mat4(1.0f));
}

void animation::Animator::play(const AnimationClip* clip)
{
    m_clip = clip;
    m_time = 0.0f;
}

static glm::vec3 sampleVec3(
    const std::vector<animation::KeyframeVec3>& keys,
    float time)
{
    if (keys.empty()) return glm::vec3(0.0f);
    if (time <= keys.front().time) return keys.front().value;
    if (time >= keys.back().time) return keys.back().value;

    for (size_t i = 0; i + 1 < keys.size(); ++i) {
        if (time < keys[i + 1].time) {
            float t = (time - keys[i].time) /
                      (keys[i + 1].time - keys[i].time);
            return glm::mix(keys[i].value, keys[i + 1].value, t);
        }
    }
    return keys.back().value;
}

static glm::quat sampleQuat(
    const std::vector<animation::KeyframeQuat>& keys,
    float time)
{
    if (keys.empty()) return glm::quat(1, 0, 0, 0);
    if (time <= keys.front().time) return keys.front().value;
    if (time >= keys.back().time) return keys.back().value;

    for (size_t i = 0; i + 1 < keys.size(); ++i) {
        if (time < keys[i + 1].time) {
            float t = (time - keys[i].time) /
                      (keys[i + 1].time - keys[i].time);
            return glm::normalize(
                glm::slerp(keys[i].value, keys[i + 1].value, t)
            );
        }
    }
    return glm::normalize(keys.back().value);
}

void animation::Animator::evaluateLocalPose()
{
    for (size_t i = 0; i < m_skeleton->bones.size(); ++i) {
        const auto& track = m_clip->tracks[i];

        m_localTranslation[i] =
            sampleVec3(track.translations, m_time);

        m_localRotation[i] =
            sampleQuat(track.rotations, m_time);

        m_localScale[i] =
            sampleVec3(track.scales, m_time);
    }
}

void animation::Animator::buildGlobalPose()
{
    for (size_t i = 0; i < m_skeleton->bones.size(); ++i) {
        glm::mat4 local =
            glm::translate(glm::mat4(1.0f), m_localTranslation[i]) *
            glm::mat4_cast(m_localRotation[i]) *
            glm::scale(glm::mat4(1.0f), m_localScale[i]);

        int parent = m_skeleton->bones[i].parentIndex;

        if (parent == -1)
            m_globalPose[i] = local;
        else
            m_globalPose[i] = m_globalPose[parent] * local;
    }
}

void animation::Animator::update(float deltaTime)
{
    if (!m_clip) return;

    m_time += deltaTime;

    // loop animation
    if (m_time > m_clip->duration)
        m_time = fmod(m_time, m_clip->duration);

    evaluateLocalPose();
    buildGlobalPose();

    for (size_t i = 0; i < m_skeleton->bones.size(); ++i) {
        m_finalMatrices[i] =
            m_globalPose[i] *
            m_skeleton->bones[i].inverseBindMatrix;
    }
}

const std::vector<glm::mat4>& animation::Animator::getBoneMatrices() const
{
    return m_finalMatrices;
}
