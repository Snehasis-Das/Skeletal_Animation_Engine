#include "graphics/Shader.h"

#include <fstream>
#include <sstream>
#include <iostream>

namespace graphics
{
    Shader::~Shader()
    {
        if (m_program)
            glDeleteProgram(m_program);
    }

    std::string Shader::readFile(const std::string& path) const
    {
        std::ifstream file(path);
        if (!file.is_open()) {
            std::cerr << "Failed to open shader file: " << path << "\n";
            return {};
        }

        std::stringstream ss;
        ss << file.rdbuf();
        return ss.str();
    }

    GLuint Shader::compile(GLenum type, const std::string& source)
    {
        GLuint shader = glCreateShader(type);
        const char* src = source.c_str();
        glShaderSource(shader, 1, &src, nullptr);
        glCompileShader(shader);

        GLint success = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            char log[1024];
            glGetShaderInfoLog(shader, 1024, nullptr, log);
            std::cerr << "Shader compile error:\n" << log << "\n";
            glDeleteShader(shader);
            return 0;
        }

        return shader;
    }

    bool Shader::loadFromFiles(const std::string& vertexPath,
                               const std::string& fragmentPath)
    {
        std::string vertSrc = readFile(vertexPath);
        std::string fragSrc = readFile(fragmentPath);

        if (vertSrc.empty() || fragSrc.empty())
            return false;

        GLuint vs = compile(GL_VERTEX_SHADER, vertSrc);
        GLuint fs = compile(GL_FRAGMENT_SHADER, fragSrc);
        if (!vs || !fs)
            return false;

        m_program = glCreateProgram();
        glAttachShader(m_program, vs);
        glAttachShader(m_program, fs);
        glLinkProgram(m_program);

        glDeleteShader(vs);
        glDeleteShader(fs);

        GLint success = 0;
        glGetProgramiv(m_program, GL_LINK_STATUS, &success);
        if (!success) {
            char log[1024];
            glGetProgramInfoLog(m_program, 1024, nullptr, log);
            std::cerr << "Shader link error:\n" << log << "\n";
            glDeleteProgram(m_program);
            m_program = 0;
            return false;
        }

        return true;
    }

    void Shader::bind() const
    {
        glUseProgram(m_program);
    }

    void Shader::unbind() const
    {
        glUseProgram(0);
    }

    void Shader::setMat4(const std::string& name,
                         const glm::mat4& mat) const
    {
        GLint loc = glGetUniformLocation(m_program, name.c_str());
        if (loc != -1)
            glUniformMatrix4fv(loc, 1, GL_FALSE, &mat[0][0]);
    }
}
