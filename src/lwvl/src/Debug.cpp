#include "lwvl/lwvl.hpp"

void lwvl::debug::simpleDebugCallback(const GLDEBUGPROC callback, void *userPtr) {
    glDebugMessageCallback(callback, userPtr);
}

void lwvl::debug::clearErrors() {
    while (glGetError() != GL_NO_ERROR) {}
}

#ifdef _WIN32
void __stdcall lwvl::debug::glDebugCallback(
    #else
    void lwvl::debug::glDebugCallback(
    #endif
    const GLenum  source, const GLenum type, const GLuint id, const GLenum severity, const GLsizei length,
    const GLchar *message, const void *state
) {
    static_cast<const GLEventListener*>(state)->invoke(source, type, id, severity, length, message);
}

void lwvl::debug::GLEventListener::assign() {
    glDebugMessageCallback(glDebugCallback, this);
}

lwvl::debug::GLEventListener::GLEventListener(void *userPtr, const LWVLDebugProc callback, const bool enabled)
    : m_callback(callback), m_userPtr(userPtr) {
    assign();
    if (enabled) {
        control(true);
    }
}

lwvl::debug::GLEventListener::GLEventListener(const LWVLDebugProc callback, const bool enabled)
    : m_callback(callback), m_userPtr(nullptr) {
    assign();
    if (enabled) {
        control(true);
    }
}

lwvl::debug::GLEventListener::~GLEventListener() {
    glDebugMessageCallback(nullptr, nullptr);
}

void lwvl::debug::GLEventListener::control(
    Source sourceFilter, Type typeFilter, Severity severityFilter, const GLsizei count, const bool enabled
) {
    if (enabled) {
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    } else {
        glDisable(GL_DEBUG_OUTPUT);
        glDisable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    }

    glDebugMessageControl(
        static_cast<GLenum>(sourceFilter),
        static_cast<GLenum>(typeFilter),
        static_cast<GLenum>(severityFilter),
        count,
        &m_unusedIDs,
        enabled
    );
}

void lwvl::debug::GLEventListener::control(bool enabled) {
    control(
        Source::DONT_CARE,
        Type::DONT_CARE,
        Severity::DONT_CARE,
        0,
        std::forward<bool>(enabled)
    );
}

void lwvl::debug::GLEventListener::invoke(
    GLenum source, GLenum type, const GLuint id, GLenum severity, const GLsizei length, const GLchar *message
) const {
    m_callback(
        static_cast<Source>(source),
        static_cast<Type>(type),
        static_cast<Severity>(severity),
        id,
        length,
        message,
        m_userPtr
    );
}
