#include "CloudManager.h"
#include "Camera.h"

#include <cstddef>
#include <cmath>
#include <cstdlib>

CloudManager::~CloudManager()
{
    if (m_vbo) glDeleteBuffers(1, &m_vbo);
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
}

void CloudManager::Init(float terrainWidth, float terrainDepth, int count)
{
    m_shader = std::make_shared<Shader>();
    if (!m_shader->loadFromFiles("shaders/cloud_vert.glsl", "shaders/cloud_frag.glsl")) {
        m_shader.reset();
        return;
    }

    srand(42);
    auto rnd = [](float lo, float hi) {
        return lo + static_cast<float>(rand()) / RAND_MAX * (hi - lo);
    };

    const float cx = terrainWidth  * 0.5f;
    const float cz = terrainDepth  * 0.5f;
    const float spread = terrainWidth * 0.75f;

    for (int i = 0; i < count; ++i) {
        Cloud c;
        c.center    = vec3(cx + rnd(-spread, spread),
                           rnd(260.0f, 420.0f),
                           cz + rnd(-spread, spread));
        c.size      = vec2(rnd(140.0f, 320.0f), rnd(55.0f, 120.0f));
        c.noiseSeed = rnd(0.0f, 100.0f);
        c.opacity   = rnd(0.65f, 0.92f);
        m_clouds.push_back(c);
    }

    BuildVBO();
}

void CloudManager::BuildVBO()
{
    static const vec2 corners[6] = {
        {-1,-1}, { 1,-1}, { 1, 1},
        {-1,-1}, { 1, 1}, {-1, 1}
    };

    std::vector<CloudVertex> verts;
    verts.reserve(m_clouds.size() * 6);

    for (const auto& c : m_clouds) {
        for (const auto& corner : corners) {
            verts.push_back({c.center, corner, c.size, c.noiseSeed, c.opacity});
        }
    }

    m_vertexCount = static_cast<GLsizei>(verts.size());

    glGenVertexArrays(1, &m_vao);
    glBindVertexArray(m_vao);

    glGenBuffers(1, &m_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(CloudVertex), verts.data(), GL_STATIC_DRAW);

    auto stride = static_cast<GLsizei>(sizeof(CloudVertex));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride,
        reinterpret_cast<void*>(offsetof(CloudVertex, center)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, stride,
        reinterpret_cast<void*>(offsetof(CloudVertex, corner)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride,
        reinterpret_cast<void*>(offsetof(CloudVertex, size)));
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, stride,
        reinterpret_cast<void*>(offsetof(CloudVertex, noiseSeed)));
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, stride,
        reinterpret_cast<void*>(offsetof(CloudVertex, opacity)));

    glBindVertexArray(0);
}

void CloudManager::Render(const mat4& viewProjMatrix, const Camera& camera,
                          const vec3& sunDirection, const vec3& skyColor, float timeSeconds)
{
    if (!m_shader || !m_shader->isValid() || m_vertexCount == 0) return;

    mat4 view = camera.GetViewMatrix();
    vec3 right(view[0][0], view[1][0], view[2][0]);
    vec3 up   (view[0][1], view[1][1], view[2][1]);

    m_shader->use();
    m_shader->setUniform("gVP",          viewProjMatrix);
    m_shader->setUniform("gCameraRight", right);
    m_shader->setUniform("gCameraUp",    up);
    m_shader->setUniform("gTime",        timeSeconds);
    m_shader->setUniform("gSkyColor",    skyColor);
    m_shader->setUniform("gSunDir",      sunDirection);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);

    glBindVertexArray(m_vao);
    glDrawArrays(GL_TRIANGLES, 0, m_vertexCount);
    glBindVertexArray(0);

    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);
}
