#include "lwvl/lwvl.hpp"


GLuint lwvl::Texture::ID::reserve(const GLenum target) {
    GLuint tempID;
    glCreateTextures(target, 1, &tempID);
    return tempID;
}

lwvl::Texture::ID::ID(Target target) : id(reserve(static_cast<GLenum>(target))) {}

lwvl::Texture::ID::~ID() {
    glDeleteTextures(1, &id);
}

lwvl::Region::Region(const GLsizei l, const GLint o) : length(l), offset(o) {}

GLuint lwvl::Texture::id() const {
    return m_offsite_id->id;
}

lwvl::Texture::Target lwvl::Texture::target() const {
    return m_target;
}


lwvl::Texture::Texture() :
    m_offsite_id(std::make_shared<const ID>(Target::Texture2D)),
    m_target(Target::Texture2D) {}

lwvl::Texture::Texture(Target t) :
    m_offsite_id(std::make_shared<const ID>(t)),
    m_target(t) {}

void lwvl::Texture::format(const GLsizei width, ChannelLayout layout, const GLsizei levels) {
    glTextureStorage1D(id(), levels, static_cast<GLenum>(layout), width);
}

void lwvl::Texture::format(const GLsizei width, const GLsizei height, ChannelLayout layout, const GLsizei levels) {
    glTextureStorage2D(id(), levels, static_cast<GLenum>(layout), width, height);
}

void lwvl::Texture::format(const GLsizei width, const GLsizei height, const GLsizei depth, ChannelLayout layout, const GLsizei levels) {
    glTextureStorage3D(id(), levels, static_cast<GLenum>(layout), width, height, depth);
}

void lwvl::Texture::format(Buffer const &buffer, ChannelLayout layout) {
    glTextureBuffer(id(), static_cast<GLenum>(layout), buffer.id());
}

void lwvl::Texture::format(Buffer const &buffer, ChannelLayout layout, const GLsizeiptr size, const GLintptr offset) {
    glTextureBufferRange(id(), static_cast<GLenum>(layout), buffer.id(), offset, size);
}

void lwvl::Texture::filter(Filter value) {
    const auto GLFilter = static_cast<GLint>(value);
    glTextureParameteri(id(), GL_TEXTURE_MIN_FILTER, GLFilter);
    glTextureParameteri(id(), GL_TEXTURE_MAG_FILTER, GLFilter);
}

void lwvl::Texture::bind(const GLuint slot) {
    glBindTextureUnit(slot, id());
}

void lwvl::Texture::clear(const GLuint slot) {
    glBindTextureUnit(slot, 0);
}

void lwvl::Texture::construct(
    const Region x, const GLsizei level,
    ChannelOrder order, ByteFormat type,
    const void *pixels
) {
    glTextureSubImage1D(
        id(), level,
        x.offset,
        x.length,
        static_cast<GLenum>(order),
        static_cast<GLenum>(type),
        pixels
    );
}

void lwvl::Texture::construct(
    const Region x, const Region y, const GLsizei level,
    ChannelOrder order, ByteFormat type,
    void const *pixels
) {
    glTextureSubImage2D(
        id(), level,
        x.offset, y.offset,
        x.length, y.length,
        static_cast<GLenum>(order),
        static_cast<GLenum>(type),
        pixels
    );
}

void lwvl::Texture::construct(
    const Region x, const Region y, const Region z,
    const GLsizei level, ChannelOrder order, ByteFormat type,
    const void *pixels
) {
    glTextureSubImage3D(
        id(), level,
        x.offset, y.offset, z.offset,
        x.length, y.length, z.length,
        static_cast<GLenum>(order),
        static_cast<GLenum>(type),
        pixels
    );
}

void lwvl::Texture::construct(
    const GLsizei width, const GLsizei level,
    ChannelOrder order, ByteFormat type,
    void const *pixels
) {
    glTextureSubImage1D(
        id(), level, 0, width,
        static_cast<GLenum>(order),
        static_cast<GLenum>(type),
        pixels
    );
}

void lwvl::Texture::construct(
    const GLsizei width, const GLsizei height, const GLsizei level,
    ChannelOrder order, ByteFormat type,
    const void *pixels
) {
    glTextureSubImage2D(
        id(), level, 0, 0, width, height,
        static_cast<GLenum>(order),
        static_cast<GLenum>(type),
        pixels
    );
}

void lwvl::Texture::construct(
    const GLsizei width, const GLsizei height, const GLsizei depth, const GLsizei level,
    ChannelOrder order, ByteFormat type,
    const void *pixels
) {
    glTextureSubImage3D(
        id(), level, 0, 0, 0,
        width, height, depth,
        static_cast<GLenum>(order),
        static_cast<GLenum>(type),
        pixels
    );
}
