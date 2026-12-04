#include "lwvl/lwvl.hpp"
#ifndef _WIN32
#include <iostream>
#endif


/* ****** Uniform ****** */
lwvl::Uniform::Uniform(const GLuint program_id, const int location) : m_program{program_id}, m_location{location} {}

void lwvl::Uniform::setI(const GLint v0) {
    glProgramUniform1i(m_program, m_location, v0);
}

void lwvl::Uniform::setI(const GLint v0, const GLint v1) {
    glProgramUniform2i(m_program, m_location, v0, v1);
}

void lwvl::Uniform::setI(const GLint v0, const GLint v1, const GLint v2) {
    glProgramUniform3i(m_program, m_location, v0, v1, v2);
}

void lwvl::Uniform::setI(const GLint v0, const GLint v1, const GLint v2, const GLint v3) {
    glProgramUniform4i(m_program, m_location, v0, v1, v2, v3);
}

void lwvl::Uniform::setF(const GLfloat v0) {
    glProgramUniform1f(m_program, m_location, v0);
}

void lwvl::Uniform::setF(const GLfloat v0, const GLfloat v1) {
    glProgramUniform2f(m_program, m_location, v0, v1);
}

void lwvl::Uniform::setF(const GLfloat v0, const GLfloat v1, const GLfloat v2) {
    glProgramUniform3f(m_program, m_location, v0, v1, v2);
}

void lwvl::Uniform::setF(const GLfloat v0, const GLfloat v1, const GLfloat v2, const GLfloat v3) {
    glProgramUniform4f(m_program, m_location, v0, v1, v2, v3);
}

void lwvl::Uniform::setU(const GLuint v0) {
    glProgramUniform1ui(m_program, m_location, v0);
}

void lwvl::Uniform::setU(const GLuint v0, const GLuint v1) {
    glProgramUniform2ui(m_program, m_location, v0, v1);
}

void lwvl::Uniform::setU(const GLuint v0, const GLuint v1, const GLuint v2) {
    glProgramUniform3ui(m_program, m_location, v0, v1, v2);
}

void lwvl::Uniform::setU(const GLuint v0, const GLuint v1, const GLuint v2, const GLuint v3) {
    glProgramUniform4ui(m_program, m_location, v0, v1, v2, v3);
}

void lwvl::Uniform::matrix4F(const std::span<const float, 16> data) {
    glUniformMatrix4fv(m_location, 1, GL_FALSE, data.data());
}

void lwvl::Uniform::ortho(const float top, const float bottom, const float right, const float left, const float far, const float near) {
    float ortho[16] = {
        // top 3 rows
        2.0f / (right - left), 0.0f, 0.0f, 0.0f,
        0.0f, 2.0f / (top - bottom), 0.0f, 0.0f,
        0.0f, 0.0f, 2.0f / (far - near), 0.0f,

        // bottom row
        -(right + left) / (right - left),
        -(top + bottom) / (top - bottom),
        -(far + near) / (far - near),
        1.0f
    };

    glUniformMatrix4fv(m_location, 1, GL_FALSE, ortho);
}

void lwvl::Uniform::ortho2D(const float top, const float bottom, const float right, const float left) {
    float rlStein = 1.0f / (right - left);
    float tbStein = 1.0f / (top - bottom);

    float ortho[16] = {
        // top 3 rows
        2.0f * rlStein, 0.0f, 0.0f, 0.0f,
        0.0f, 2.0f * tbStein, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        -(right + left) * rlStein, -(top + bottom) * tbStein, 0.0f, 1.0f
    };

    glUniformMatrix4fv(m_location, 1, GL_FALSE, ortho);
}

void lwvl::Uniform::ortho2D(const float aspect) {
    float w,       h;
    float xOffset, yOffset;
    if (aspect >= 1.0f) {
        w = aspect;
        h = 1.0f;
        xOffset = -1.0f / aspect;
        yOffset = -1.0f;
    } else {
        w = 1.0f;
        h = 1.0f / aspect;
        xOffset = -1.0f;
        yOffset = -aspect;
    }

    float ortho[16]{
        2.0f / w, 0.0f, 0.0f, 0.0f,
        0.0f, 2.0f / h, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        xOffset, yOffset, 0.0f, 1.0f
    };

    glUniformMatrix4fv(m_location, 1, GL_FALSE, ortho);
}

int lwvl::Uniform::location() const {
    return m_location;
}

bool lwvl::Uniform::exists() const {
    return m_location > -1;
}


/* ****** Shader ****** */
GLuint lwvl::Program::ID::reserve() {
    return glCreateProgram();
}

lwvl::Program::ID::~ID() {
    glDeleteProgram(id);
}

int lwvl::Program::uniformLocation(const char *name) const {
    return glGetUniformLocation(id(), name);
}

GLuint lwvl::Program::id() const {
    return m_offsite_id->id;
}

lwvl::Uniform lwvl::Program::uniform(const char *name) {
    int location = uniformLocation(name);
    return Uniform(m_offsite_id->id, location);
}

void lwvl::Program::link() {
    const GLuint pid = id();
    glLinkProgram(pid);
    // assert(glGetProgramiv(m_offsite_id, GL_LINK_STATUS) == GL_TRUE);

    GLint isLinked = 0;
    glGetProgramiv(pid, GL_LINK_STATUS, &isLinked);
    if (isLinked == GL_FALSE) {
        GLint maxLength = 0;
        glGetProgramiv(pid, GL_INFO_LOG_LENGTH, &maxLength);

        // The maxLength includes the NULL character
        auto *infoLog = new GLchar[maxLength];
        glGetProgramInfoLog(pid, maxLength, &maxLength, &infoLog[0]);

        glDeleteProgram(pid);

        std::stringstream error;
        error << "Failed to link program:" << std::endl << infoLog << std::endl;
        delete[] infoLog;

        throw std::invalid_argument(error.str().c_str());
    }

    // Checks the program against the current GL state (e.g. two sampler types on one texture unit), so passing
    //   here doesn't guarantee it at draw time.
    // https://registry.khronos.org/OpenGL-Refpages/gl4/html/glValidateProgram.xhtml
    glValidateProgram(pid);
    // assert(glGetProgramiv(m_offsite_id, GL_VALIDATION_STATUS) == GL_TRUE);

    GLint isValid = 0;
    glGetProgramiv(pid, GL_VALIDATE_STATUS, &isValid);
    if (isValid == GL_FALSE) {
        GLint maxLength = 0;
        glGetProgramiv(pid, GL_INFO_LOG_LENGTH, &maxLength);

        // The maxLength includes the NULL character
        auto *infoLog = new GLchar[maxLength];
        glGetProgramInfoLog(pid, maxLength, &maxLength, &infoLog[0]);

        glDeleteProgram(pid);

        std::stringstream error;
        error << "Failed to validate program:" << std::endl << infoLog << std::endl;
        delete[] infoLog;

        throw std::invalid_argument(error.str().c_str());
    }
}

void lwvl::Program::link(const VertexShader &vs, const FragmentShader &fs) {
    const GLuint pid = id();
    const GLuint vso = vs.id();
    const GLuint fso = fs.id();
    glAttachShader(pid, vso);
    glAttachShader(pid, fso);

    link();

    glDetachShader(pid, vso);
    glDetachShader(pid, fso);
}

void lwvl::Program::link(std::string const &vertexSource, std::string const &fragmentSource) {
    VertexShader   vs(vertexSource);
    FragmentShader fs(fragmentSource);
    link(vs, fs);
}

void lwvl::Program::bind() const {
    glUseProgram(id());
}

void lwvl::Program::clear() {
    glUseProgram(0);
}

int lwvl::Program::active() {
    GLint temp;
    glGetIntegerv(GL_ACTIVE_PROGRAM, &temp);
    return temp;
}
