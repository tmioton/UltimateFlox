module;
#include "pch.hpp"
export module FlockRenderer;

import Common;

import Boid;
import Camera;


export class Object {
public:
    Object(
        const std::span<const float> vertices,
        const std::span<const unsigned int> indices,
        const lwvl::PrimitiveMode    mode
    )
        : m_drawMode(mode) {
        m_vertices.append_range(vertices);
        m_indices.append_range(indices);
    }

    Object(Object &&other) noexcept
        : m_drawMode(other.m_drawMode),
          m_vertices(std::move(other.m_vertices)),
          m_indices(std::move(other.m_indices)) {}

    Object& operator=(Object &&rhs) noexcept {
        m_drawMode = rhs.m_drawMode;

        m_vertices = std::move(rhs.m_vertices);
        m_indices = std::move(rhs.m_indices);

        return *this;
    }

    [[nodiscard]] std::span<const float> vertices() const {
        return m_vertices;
    }

    [[nodiscard]] std::span<float> vertices() {
        return m_vertices;
    }

    [[nodiscard]] size_t vertexCount() const {
        return m_vertices.size();
    }

    [[nodiscard]] std::span<const unsigned int> indices() const {
        return m_indices;
    }

    [[nodiscard]] std::span<unsigned int> indices() {
        return m_indices;
    }

    [[nodiscard]] size_t indexCount() const {
        return m_indices.size();
    }

    [[nodiscard]] lwvl::PrimitiveMode drawMode() const {
        return m_drawMode;
    }

private:
    lwvl::PrimitiveMode m_drawMode;

    std::vector<float>        m_vertices;
    std::vector<unsigned int> m_indices;
};

export Object loadObject(
    const std::span<const float>        vertices,
    const std::span<const unsigned int> indices,
    const lwvl::PrimitiveMode           mode
) {
    Object obj{vertices, indices, mode};
    return obj;
}


export constexpr std::array<float, 12> boidShape{
    1.0f, 0.0f, 0.0f,
    -0.707107f, 0.707107f, 0.0f,
    -0.5f, 0.0f, 0.0f,
    -0.707107f, -0.707107f, 0.0f
};

export constexpr std::array<unsigned int, 10> classicIndices{
    0, 1, 1, 2, 2, 3, 2, 0, 3, 0
};

export constexpr std::array<unsigned int, 6> filledIndices{
    0, 1, 2,
    2, 3, 0
};

export constexpr std::array<float, 51> visionShape{
    1.0f, 0.0f, 0.0f,
    0.92388f, 0.38268f, 0.0f,
    0.70711f, 0.70711f, 0.0f,
    0.38268f, 0.92388f, 0.0f,
    0.0f, 1.0f, 0.0f,
    -0.38268f, 0.92388f, 0.0f,
    -0.70711f, 0.70711f, 0.0f,
    -0.92388f, 0.38268f, 0.0f,
    -1.0f, 0.0f, 0.0f,
    -0.92388f, -0.38268f, 0.0f,
    -0.70711f, -0.70711f, 0.0f,
    -0.38268f, -0.92388f, 0.0f,
    -0.0f, -1.0f, 0.0f,
    0.38268f, -0.92388f, 0.0f,
    0.70711f, -0.70711f, 0.0f,
    0.92388f, -0.38268f, 0.0f,
    1.0f, 0.0f, 0.0f
};

export constexpr std::array<unsigned int, 34> visionIndices{
    0, 1, 1, 2, 2, 3,
    3, 4, 4, 5, 5, 6,
    6, 7, 7, 8, 8, 9,
    9, 10, 10, 11, 11, 12,
    12, 13, 13, 14, 14, 15,
    15, 16, 16, 0
};

export constexpr std::array<float, 24> boxVertices{
    -1.0f, -1.0f, -1.0f,
    1.0f, -1.0f, -1.0f,
    1.0f, 1.0f, -1.0f,
    -1.0f, 1.0f, -1.0f,
    -1.0f, -1.0f, 1.0f,
    1.0f, -1.0f, 1.0f,
    1.0f, 1.0f, 1.0f,
    -1.0f, 1.0f, 1.0f
};

export constexpr std::array<unsigned int, 24> boxIndices{
    0, 1, 1, 2, 2, 3, 3, 0,
    0, 4, 1, 5, 2, 6, 3, 7,
    4, 5, 5, 6, 6, 7, 7, 4
};


export class Model {
public:
    explicit Model(Object const &object)
        : mode(object.drawMode()), count(static_cast<int>(object.indexCount())) {
        vertices.store(object.vertices());
        layout.array(vertices, 0, 0, 3 * sizeof(float));
        layout.attribute(0, 0, 3, lwvl::ByteFormat::Float, 0);

        indices.store(object.indices().begin(), object.indices().end());
        layout.element(indices);
    }

    void draw(const size_t instances) const {
        layout.drawElements(mode, count, lwvl::ByteFormat::UnsignedInt, static_cast<int>(instances));
    }

    lwvl::VertexArray   layout;
    lwvl::Buffer        vertices;
    lwvl::Buffer        indices;
    lwvl::PrimitiveMode mode;
    int32_t             count;
    int16_t             binding = 0;
    int16_t             attribute = 0;
};

export void attachBoidData(Model *model, const lwvl::Buffer &buffer) {
    model->layout.array(buffer, 1, 0, sizeof(Boid));
    model->layout.attribute(1, 1, Vector::length(), lwvl::ByteFormat::Float, offsetof(Boid, position));
    model->layout.attribute(1, 2, Vector::length(), lwvl::ByteFormat::Float, offsetof(Boid, velocity));
    model->layout.divisor(1, 1);
}


export class BoidShader {
public:
    virtual ~BoidShader() = default;

    void draw(Model const *model, const int instances) const {
        control.bind();
        model->draw(instances);
        lwvl::Program::clear();
    }

protected:
    lwvl::Program control;
};


export class DefaultBoidShader : public BoidShader {
public:
    explicit DefaultBoidShader() {
        control.link(
            lwvl::VertexShader::readFile("Data/Shaders/boid.vert"),
            lwvl::FragmentShader::readFile("Data/Shaders/boid.frag")
        );

        control.bind();
        control.uniform("scale").setF(Boid::scale);
        control.uniform("color").setF(1.0f, 1.0f, 1.0f);
    }

    ~DefaultBoidShader() override = default;

    void setColor(const Color color) {
        control.bind();
        control.uniform("color").setF(color.r, color.g, color.b);
        lwvl::Program::clear();
    }
};


export class SpeedDebugShader : public BoidShader {
public:
    explicit SpeedDebugShader() {
        control.link(
            lwvl::VertexShader::readFile("Data/Shaders/speeddebug.vert"),
            lwvl::FragmentShader::readFile("Data/Shaders/speeddebug.frag")
        );

        control.bind();
        control.uniform("scale").setF(Boid::scale);
        control.uniform("maxSpeed").setF(Boid::maxSpeed);
    }

    ~SpeedDebugShader() override = default;
};


export class VisionShader : public BoidShader {
public:
    explicit VisionShader() {
        control.link(
            lwvl::VertexShader::readFile("Data/Shaders/vision.vert"),
            lwvl::FragmentShader::readFile("Data/Shaders/default.frag")
        );
    }

    ~VisionShader() override = default;

    void radius(const float radius) {
        control.bind();
        control.uniform("scale").setF(radius);
    }

private:
    lwvl::Uniform u_radius;
};


export class FlockRenderer {
public:
    explicit FlockRenderer(const size_t size)
        : flockSize(size) {
        data.store<float>(
            nullptr,
            static_cast<GLsizeiptr>(size * sizeof(Boid)),
            lwvl::bits::Dynamic | lwvl::bits::Client
        );
    }

    void update(const std::span<const Boid> array) {
        data.update(array);
    }

    void resize(const size_t size) {
        data.store<float>(
            nullptr,
            static_cast<GLsizeiptr>(size * sizeof(Boid)),
            lwvl::bits::Dynamic | lwvl::bits::Client
        );
        flockSize = size;
    }

    void attachData(Model *model) {
        attachBoidData(model, data);
    }

    void draw(Model const *model, BoidShader const *shader) const {
        shader->draw(model, static_cast<int>(flockSize));
    }

private:
    lwvl::Buffer data;
    size_t       flockSize;
};
