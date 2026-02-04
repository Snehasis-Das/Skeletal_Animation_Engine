#pragma once

#include <vector>
#include <cstdint>

#include <glm/glm.hpp>
#include <GL/glew.h>

namespace graphics
{
    struct Vertex
    {
        glm::vec3 position;
        glm::ivec4 joints;   // JOINTS_0
        glm::vec4  weights;  // WEIGHTS_0
    };

    class Mesh
    {
    public:
        Mesh();
        ~Mesh();

        // CPU-side data (filled by loaders)
        std::vector<Vertex> vertices;
        std::vector<uint32_t> indices;

        // Upload CPU data to GPU
        void upload();

        // Draw the mesh
        void draw() const;

    private:
        GLuint m_vao = 0;
        GLuint m_vbo = 0;
        GLuint m_ebo = 0;

        bool m_uploaded = false;
    };
}
