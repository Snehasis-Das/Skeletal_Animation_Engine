#version 330 core

layout (location = 0) in vec3 aPos;
layout (location = 1) in ivec4 aJoints;
layout (location = 2) in vec4  aWeights;

uniform mat4 MVP;
uniform mat4 uBones[64]; // enough for now

void main()
{
    mat4 skin =
          aWeights.x * uBones[aJoints.x]
        + aWeights.y * uBones[aJoints.y]
        + aWeights.z * uBones[aJoints.z]
        + aWeights.w * uBones[aJoints.w];

    vec4 skinnedPos = skin * vec4(aPos, 1.0);
    gl_Position = MVP * skinnedPos;
}
