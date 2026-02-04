#pragma once

#include <string>
#include <glm/glm.hpp>
#include <GL/glew.h>

namespace graphics
{
    class Shader
    {
    public:
        Shader() = default;
        ~Shader();

        bool loadFromFiles(const std::string& vertexPath,
                           const std::string& fragmentPath);

        void bind() const;
        void unbind() const;

        // Uniform helpers (we’ll expand later)
        void setMat4(const std::string& name, const glm::mat4& mat) const;

        GLuint id() const { return m_program; }

    private:
        GLuint m_program = 0;

        GLuint compile(GLenum type, const std::string& source);
        std::string readFile(const std::string& path) const;
    };
}
