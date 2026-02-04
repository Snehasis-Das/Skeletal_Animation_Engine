#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iostream>
#include <vector>

#include "graphics/Mesh.h"
#include "graphics/Shader.h"
#include "gltf/GltfLoader.h"
#include "animation/Skeleton.h"
#include "animation/AnimationClip.h"
#include "animation/Animator.h"

int main()
{
    // --- GLFW ---
    if (!glfwInit()) {
        std::cerr << "GLFW init failed\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window =
        glfwCreateWindow(800, 600, "Skeletal Animation Test", nullptr, nullptr);

    if (!window) {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    // --- GLEW ---
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "GLEW init failed\n";
        return -1;
    }

    glViewport(0, 0, 800, 600);
    glEnable(GL_DEPTH_TEST);

    // --- Shader ---
    graphics::Shader shader;
    shader.loadFromFiles(
        "shaders/red_vert.glsl",
        "shaders/red_frag.glsl"
    );

    // --- Mesh + Skeleton ---
    graphics::Mesh mesh;
    animation::Skeleton skeleton;

    if (!gltf::GltfLoader::loadMesh(
            "assets/models/test_model/simple_bones.gltf", mesh))
    {
        std::cerr << "Failed to load mesh\n";
        return -1;
    }

    if (!gltf::GltfLoader::loadSkeleton(
            "assets/models/test_model/simple_bones.gltf", skeleton))
    {
        std::cerr << "Failed to load skeleton\n";
        return -1;
    }

    mesh.upload();

    // --- Animation ---
    animation::AnimationClip clip;
    if (!gltf::GltfLoader::loadAnimation(
            "assets/models/test_model/simple_bones.gltf",
            skeleton,
            clip))
    {
        std::cerr << "Failed to load animation\n";
        return -1;
    }

    animation::Animator animator(&skeleton);
    animator.play(&clip);

    // --- MVP ---
    glm::mat4 proj = glm::perspective(
        glm::radians(60.0f),
        800.0f / 600.0f,
        0.1f,
        100.0f
    );

    glm::mat4 view = glm::lookAt(
        glm::vec3(5, 5, 6),
        glm::vec3(0, 2, 0),
        glm::vec3(0, 1, 0)
    );

    glm::mat4 model = glm::mat4(1.0f);
    glm::mat4 mvp = proj * view * model;

    // --- Timing ---
    float lastTime = (float)glfwGetTime();

    // --- Loop ---
    while (!glfwWindowShouldClose(window)) {
        float now = (float)glfwGetTime();
        float dt = now - lastTime;
        lastTime = now;

        animator.update(dt);

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.bind();
        shader.setMat4("MVP", mvp);

        const auto& bones = animator.getBoneMatrices();
        glUniformMatrix4fv(
            glGetUniformLocation(shader.id(), "uBones"),
            (GLsizei)bones.size(),
            GL_FALSE,
            &bones[0][0][0]
        );

        mesh.draw();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
