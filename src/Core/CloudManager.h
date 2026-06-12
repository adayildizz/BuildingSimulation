#pragma once

#include "Angel.h"
#include "Shader.h"

#include <memory>
#include <vector>

class Camera;

class CloudManager {
public:
    CloudManager() = default;
    ~CloudManager();

    void Init(float terrainWidth, float terrainDepth, int count = 22);
    void Render(const mat4& viewProjMatrix, const Camera& camera,
                const vec3& sunDirection, const vec3& skyColor, float timeSeconds);

private:
    struct Cloud {
        vec3  center;
        vec2  size;
        float noiseSeed;
        float opacity;
    };

    struct CloudVertex {
        vec3  center;
        vec2  corner;
        vec2  size;
        float noiseSeed;
        float opacity;
    };

    void BuildVBO();

    std::shared_ptr<Shader> m_shader;
    std::vector<Cloud> m_clouds;

    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLsizei m_vertexCount = 0;
};
