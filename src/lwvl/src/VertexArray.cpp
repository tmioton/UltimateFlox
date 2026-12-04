#include "lwvl/lwvl.hpp"
#include <iostream>

GLuint lwvl::VertexArray::ID::reserve() {
    GLuint temp;
    glCreateVertexArrays(1, &temp);
    return temp;
}

lwvl::VertexArray::ID::~ID() {
    glDeleteVertexArrays(1, &id);
}

void lwvl::VertexArray::_format(
    const GLuint vao, const GLuint index, const uint8_t dimensions, ByteFormat type, const GLuint offset
) {
    switch (type) {
        case ByteFormat::Int:
        case ByteFormat::Int_2_10_10_10:
        case ByteFormat::UnsignedInt:
        case ByteFormat::UnsignedInt_2_10_10_10:
        case ByteFormat::UnsignedInt_10F_11F_11F: {
            glVertexArrayAttribIFormat(vao, index, dimensions, static_cast<GLenum>(type), offset);
            break;
        }
        case ByteFormat::Float:
        case ByteFormat::HalfFloat:
        default: {
            glVertexArrayAttribFormat(vao, index, dimensions, static_cast<GLenum>(type), GL_FALSE, offset);
            break;
        }
    }
}

GLuint lwvl::VertexArray::id() const {
    return m_offsite_id->id;
}

void lwvl::VertexArray::bind() {
    glBindVertexArray(id());
}

void lwvl::VertexArray::clear() {
    glBindVertexArray(0);
}

void lwvl::VertexArray::array(
    Buffer const &buffer, const GLuint binding, const GLintptr offset, const GLsizei stride
) {
    glVertexArrayVertexBuffer(id(), binding, buffer.id(), offset, stride);
}

void lwvl::VertexArray::element(Buffer const &buffer) {
    glVertexArrayElementBuffer(id(), buffer.id());
}

void lwvl::VertexArray::attribute(
    const GLuint attribute, const uint8_t dimensions, const ByteFormat type, const GLuint offset
) {
    const GLuint vao = id();
    glEnableVertexArrayAttrib(vao, attribute); // One would assume setting a format enables it.
    _format(vao, attribute, dimensions, type, offset);
}

void lwvl::VertexArray::attribute(
    const GLuint binding, const GLuint attribute, const uint8_t dimensions, const ByteFormat type,
    const GLuint offset
) {
    const GLuint vao = id();
    glEnableVertexArrayAttrib(vao, attribute);
    _format(vao, attribute, dimensions, type, offset);
    glVertexArrayAttribBinding(vao, attribute, binding);
}

void lwvl::VertexArray::attach(const GLuint binding, const GLuint attribute) {
    glVertexArrayAttribBinding(id(), attribute, binding);
}

void lwvl::VertexArray::divisor(const GLuint binding, const GLuint divisor) {
    glVertexArrayBindingDivisor(id(), binding, divisor);
}

void lwvl::VertexArray::enable(const GLuint attribute) {
    glEnableVertexArrayAttrib(id(), attribute);
}

void lwvl::VertexArray::disable(const GLuint attribute) {
    glDisableVertexArrayAttrib(id(), attribute);
}

void lwvl::VertexArray::drawArrays(const PrimitiveMode mode, const int count, const int instances) const {
    GLint currentVAO;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &currentVAO);
    glBindVertexArray(id());
    if (instances > 1) {
        glDrawArraysInstanced(static_cast<GLenum>(mode), 0, count, instances);
    } else {
        glDrawArrays(static_cast<GLenum>(mode), 0, count);
    }
    glBindVertexArray(currentVAO);
}

void lwvl::VertexArray::drawElements(
    const PrimitiveMode mode, const int count, const ByteFormat type, const int instances
) const {
    GLint currentVAO;
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &currentVAO);
    glBindVertexArray(id());
    if (instances > 1) {
        glDrawElementsInstanced(
            static_cast<GLenum>(mode),
            count,
            static_cast<GLenum>(type),
            nullptr,
            static_cast<GLsizei>(instances)
        );
    } else {
        glDrawElements(static_cast<GLenum>(mode), count, static_cast<GLenum>(type), nullptr);
    }
    glBindVertexArray(currentVAO);
}
