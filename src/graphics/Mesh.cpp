#include "graphics/Mesh.h"

#include <cassert>

namespace graphics
{
    Mesh::Mesh()
    {
        // GPU resources are created in upload(), not here
    }

    Mesh::~Mesh()
    {
        if (m_ebo) glDeleteBuffers(1, &m_ebo);
        if (m_vbo) glDeleteBuffers(1, &m_vbo);
        if (m_vao) glDeleteVertexArrays(1, &m_vao);
    }

    void Mesh::upload()
    {
        assert(!m_uploaded && "Mesh uploaded twice!");

        // Generate objects
        glGenVertexArrays(1, &m_vao);
        glGenBuffers(1, &m_vbo);
        glGenBuffers(1, &m_ebo);

        //  Bind VAO (records state)
        glBindVertexArray(m_vao);

        //  Upload vertex buffer
        glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
        glBufferData(
            GL_ARRAY_BUFFER,
            vertices.size() * sizeof(Vertex),
            vertices.data(),
            GL_STATIC_DRAW
        );

        //  Upload index buffer
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
        glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            indices.size() * sizeof(uint32_t),
            indices.data(),
            GL_STATIC_DRAW
        );

        //  Vertex layout: position (location = 0)
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(
            0,                      // attribute location
            3,                      // vec3
            GL_FLOAT,               // type
            GL_FALSE,               // normalized?
            sizeof(Vertex),         // stride
            (void*)0                // offset
        );

        // location 1: joints (ivec4)
        glEnableVertexAttribArray(1);
        glVertexAttribIPointer(
            1,
            4,
            GL_INT,
            sizeof(Vertex),
            (void*)offsetof(Vertex, joints)
        );

        // location 2: weights (vec4)
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(
            2,
            4,
            GL_FLOAT,
            GL_FALSE,
            sizeof(Vertex),
            (void*)offsetof(Vertex, weights)
        );

        //  Unbind VAO (good practice)
        glBindVertexArray(0);

        m_uploaded = true;
    }

    void Mesh::draw() const
    {
        assert(m_uploaded && "Attempted to draw mesh before upload!");

        glBindVertexArray(m_vao);
        glDrawElements(
            GL_TRIANGLES,
            static_cast<GLsizei>(indices.size()),
            GL_UNSIGNED_INT,
            nullptr
        );
        glBindVertexArray(0);
    }
}
