#include "WaterManager.h"

#include "Core/Camera.h"
#include "Grid/TerrainGrid.h"
#include "stb/stb_image.h"

#include <algorithm>
#include <cstddef>
#include <cmath>
#include <iostream>

namespace {
struct WaterVertex {
    vec3 position;
    vec2 texCoord;
};

GLuint CreateFallbackTexture(const vec3& color)
{
    const unsigned char pixel[] = {
        static_cast<unsigned char>(std::clamp(color.x, 0.0f, 1.0f) * 255.0f),
        static_cast<unsigned char>(std::clamp(color.y, 0.0f, 1.0f) * 255.0f),
        static_cast<unsigned char>(std::clamp(color.z, 0.0f, 1.0f) * 255.0f),
        255
    };

    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return texture;
}
}

WaterManager::WaterManager() = default;

WaterManager::~WaterManager()
{
    DeleteGLResources();
}

bool WaterManager::Init(int gridResolution)
{
    m_shader = std::make_shared<Shader>();
    if (!m_shader->loadFromFiles("shaders/water_vert.glsl", "shaders/water_frag.glsl")) {
        std::cerr << "Failed to load water shaders." << std::endl;
        return false;
    }
    if (!InitSeabedShader()) {
        return false;
    }

    CreateMesh(gridResolution);
    m_dudvTexture = LoadTexture("resources/textures/dudvMap.jpg");
    m_normalTexture = LoadTexture("resources/textures/normalMap.jpg");
    m_sandTexture = LoadTexture("resources/textures/sand.jpg");
    return m_vao != 0 && m_indexCount > 0;
}

bool WaterManager::InitSeabedShader()
{
    m_seabedShader = std::make_shared<Shader>();
    if (!m_seabedShader->loadFromFiles("shaders/seabed_vert.glsl", "shaders/seabed_frag.glsl")) {
        std::cerr << "Failed to load seabed shaders." << std::endl;
        return false;
    }
    return true;
}

void WaterManager::CreateMesh(int gridResolution)
{
    gridResolution = std::max(2, gridResolution);
    std::vector<WaterVertex> vertices;
    std::vector<GLuint> indices;
    vertices.reserve(static_cast<size_t>(gridResolution) * gridResolution);

    for (int z = 0; z < gridResolution; ++z) {
        for (int x = 0; x < gridResolution; ++x) {
            const float u = static_cast<float>(x) / static_cast<float>(gridResolution - 1);
            const float v = static_cast<float>(z) / static_cast<float>(gridResolution - 1);
            vertices.push_back({vec3(u - 0.5f, 0.0f, v - 0.5f), vec2(u, v)});
        }
    }

    for (int z = 0; z < gridResolution - 1; ++z) {
        for (int x = 0; x < gridResolution - 1; ++x) {
            const GLuint topLeft = static_cast<GLuint>(z * gridResolution + x);
            const GLuint topRight = topLeft + 1;
            const GLuint bottomLeft = static_cast<GLuint>((z + 1) * gridResolution + x);
            const GLuint bottomRight = bottomLeft + 1;
            indices.insert(indices.end(), {topLeft, bottomLeft, topRight, topRight, bottomLeft, bottomRight});
        }
    }

    m_indexCount = static_cast<GLsizei>(indices.size());

    glGenVertexArrays(1, &m_vao);
    glBindVertexArray(m_vao);

    glGenBuffers(1, &m_vbo);
    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(WaterVertex), vertices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(WaterVertex),
                          reinterpret_cast<void*>(offsetof(WaterVertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(WaterVertex),
                          reinterpret_cast<void*>(offsetof(WaterVertex, texCoord)));

    glGenBuffers(1, &m_ebo);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

    glBindVertexArray(0);
}

GLuint WaterManager::LoadTexture(const std::string& texturePath)
{
    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_set_flip_vertically_on_load(false);
    unsigned char* data = stbi_load(texturePath.c_str(), &width, &height, &channels, STBI_rgb_alpha);
    if (!data) {
        std::cerr << "Could not load water texture: " << texturePath << ". Using fallback." << std::endl;
        return CreateFallbackTexture(vec3(0.5f, 0.5f, 1.0f));
    }

    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    stbi_image_free(data);
    return texture;
}

void WaterManager::AddWaterBody(const vec3& position, const vec2& size,
                                const vec3& shallowColor, const vec3& deepColor,
                                float waveStrength, float normalScale,
                                const vec4& terrainBounds, float oceanMask, float shoreBand)
{
    m_waterBodies.push_back({position, size, shallowColor, deepColor, waveStrength, normalScale,
                             terrainBounds, oceanMask, shoreBand});
}

void WaterManager::AddLakeBrush(const vec3& position, float radius, float waterLevel)
{
    int minX = static_cast<int>(std::floor((position.x - radius) / m_lakeCellSize));
    int maxX = static_cast<int>(std::ceil((position.x + radius) / m_lakeCellSize));
    int minZ = static_cast<int>(std::floor((position.z - radius) / m_lakeCellSize));
    int maxZ = static_cast<int>(std::ceil((position.z + radius) / m_lakeCellSize));

    for (int z = minZ; z <= maxZ; ++z) {
        for (int x = minX; x <= maxX; ++x) {
            float cellCenterX = (static_cast<float>(x) + 0.5f) * m_lakeCellSize;
            float cellCenterZ = (static_cast<float>(z) + 0.5f) * m_lakeCellSize;
            float dx = cellCenterX - position.x;
            float dz = cellCenterZ - position.z;
            if (std::sqrt(dx * dx + dz * dz) > radius) continue;

            long long key = (static_cast<long long>(x) << 32) ^ (static_cast<unsigned int>(z));
            m_lakeCells[key] = LakeCell{waterLevel};
        }
    }

}

void WaterManager::RebuildLakeMesh()
{
    std::vector<LakeVertex> vertices;
    std::vector<GLuint> indices;
    vertices.reserve(m_lakeCells.size() * 4);
    indices.reserve(m_lakeCells.size() * 6);

    auto hasCell = [&](int cx, int cz) -> bool {
        long long key = (static_cast<long long>(cx) << 32) ^ (static_cast<unsigned int>(cz));
        return m_lakeCells.count(key) > 0;
    };

    for (const auto& entry : m_lakeCells) {
        int x = static_cast<int>(entry.first >> 32);
        int z = static_cast<int>(static_cast<unsigned int>(entry.first & 0xffffffffu));
        float minX = static_cast<float>(x) * m_lakeCellSize;
        float minZ = static_cast<float>(z) * m_lakeCellSize;
        float maxX = minX + m_lakeCellSize;
        float maxZ = minZ + m_lakeCellSize;
        float y = entry.second.height;

        // count orthogonal neighbors to determine if this is an interior or boundary cell
        int neighbors = (hasCell(x-1,z)?1:0) + (hasCell(x+1,z)?1:0)
                      + (hasCell(x,z-1)?1:0) + (hasCell(x,z+1)?1:0);
        float ew = static_cast<float>(neighbors) / 4.0f;

        GLuint base = static_cast<GLuint>(vertices.size());
        vertices.push_back({vec3(minX, y, minZ), vec2(minX, minZ) * 0.018f, ew});
        vertices.push_back({vec3(maxX, y, minZ), vec2(maxX, minZ) * 0.018f, ew});
        vertices.push_back({vec3(minX, y, maxZ), vec2(minX, maxZ) * 0.018f, ew});
        vertices.push_back({vec3(maxX, y, maxZ), vec2(maxX, maxZ) * 0.018f, ew});
        indices.insert(indices.end(), {base, base + 2, base + 1, base + 1, base + 2, base + 3});
    }

    m_lakeIndexCount = static_cast<GLsizei>(indices.size());
    if (m_lakeVAO == 0) {
        glGenVertexArrays(1, &m_lakeVAO);
        glGenBuffers(1, &m_lakeVBO);
        glGenBuffers(1, &m_lakeEBO);
    }

    glBindVertexArray(m_lakeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_lakeVBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(LakeVertex), vertices.data(), GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(LakeVertex),
                          reinterpret_cast<void*>(offsetof(LakeVertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(LakeVertex),
                          reinterpret_cast<void*>(offsetof(LakeVertex, texCoord)));
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(LakeVertex),
                          reinterpret_cast<void*>(offsetof(LakeVertex, edgeWeight)));
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_lakeEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_DYNAMIC_DRAW);
    glBindVertexArray(0);
}

void WaterManager::AddOceanAroundTerrain(const TerrainGrid& terrain, float margin, float waterHeight)
{
    const float terrainWidth = static_cast<float>(terrain.GetWidth() - 1) * terrain.GetWorldScale();
    const float terrainDepth = static_cast<float>(terrain.GetDepth() - 1) * terrain.GetWorldScale();
    const vec3 shallow(0.10f, 0.48f, 0.66f);
    const vec3 deep(0.005f, 0.055f, 0.16f);
    const vec3 center(terrainWidth * 0.5f, waterHeight, terrainDepth * 0.5f);
    const vec2 size(terrainWidth + margin * 2.0f, terrainDepth + margin * 2.0f);
    const vec4 terrainBounds(0.0f, terrainWidth, 0.0f, terrainDepth);

    AddWaterBody(center, size, shallow, deep, 1.65f, 1.15f, terrainBounds, 1.0f, 145.0f);
    m_seabeds.push_back({vec3(center.x, waterHeight - 34.0f, center.z), size,
                         terrainBounds, 1.0f, 170.0f});
}

bool WaterManager::AddWaterAtCursor(const TerrainGrid& terrain, const vec3& worldPoint,
                                    float radius, float heightOffset)
{
    const float maxX = static_cast<float>(terrain.GetWidth() - 1) * terrain.GetWorldScale();
    const float maxZ = static_cast<float>(terrain.GetDepth() - 1) * terrain.GetWorldScale();
    if (worldPoint.x < 0.0f || worldPoint.z < 0.0f || worldPoint.x > maxX || worldPoint.z > maxZ) {
        return false;
    }

    const float waterHeight = terrain.GetHeightAtWorldPos(worldPoint.x, worldPoint.z) + heightOffset;
    AddWaterBody(vec3(worldPoint.x, waterHeight, worldPoint.z), vec2(radius * 2.0f, radius * 2.0f),
                 vec3(0.22f, 0.68f, 0.80f), vec3(0.03f, 0.18f, 0.30f), 1.9f, 1.45f);
    return true;
}

void WaterManager::RenderSeabed(const mat4& viewProjMatrix, const vec3& lightDirection)
{
    if (!m_seabedShader || !m_seabedShader->isValid() || m_seabeds.empty()) {
        return;
    }

    m_seabedShader->use();
    m_seabedShader->setUniform("gVP", viewProjMatrix);
    m_seabedShader->setUniform("gLightDirection", lightDirection);
    m_seabedShader->setUniform("gSandTexture", 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_sandTexture);

    glDisable(GL_CULL_FACE);
    glBindVertexArray(m_vao);
    for (const Seabed& seabed : m_seabeds) {
        const mat4 model = Translate(seabed.position) * Scale(seabed.size.x, 1.0f, seabed.size.y);
        m_seabedShader->setUniform("gModelMatrix", model);
        m_seabedShader->setUniform("gTerrainBounds", seabed.terrainBounds);
        m_seabedShader->setUniform("gOceanMask", seabed.oceanMask);
        m_seabedShader->setUniform("gShoreBand", seabed.shoreBand);
        glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, 0);
    }
    glBindVertexArray(0);
    glEnable(GL_CULL_FACE);
}

void WaterManager::CaptureSceneDepth(int width, int height)
{
    if (width <= 0 || height <= 0) {
        return;
    }

    if (m_sceneDepthTexture == 0) {
        glGenTextures(1, &m_sceneDepthTexture);
    }

    glBindTexture(GL_TEXTURE_2D, m_sceneDepthTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    if (width != m_sceneDepthWidth || height != m_sceneDepthHeight) {
        m_sceneDepthWidth = width;
        m_sceneDepthHeight = height;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0,
                     GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    }

    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, width, height);
}

void WaterManager::CaptureSceneColor(int width, int height)
{
    if (width <= 0 || height <= 0) {
        return;
    }

    if (m_sceneColorTexture == 0) {
        glGenTextures(1, &m_sceneColorTexture);
    }

    glBindTexture(GL_TEXTURE_2D, m_sceneColorTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    if (width != m_sceneColorWidth || height != m_sceneColorHeight) {
        m_sceneColorWidth = width;
        m_sceneColorHeight = height;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
    }

    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, width, height);
}

void WaterManager::Render(const mat4& viewProjMatrix, const Camera& camera,
                          const vec3& lightDirection, const vec3& skyColor, float timeSeconds,
                          int viewportWidth, int viewportHeight)
{
    if (!m_shader || !m_shader->isValid() || (m_waterBodies.empty() && m_lakeIndexCount == 0)) {
        return;
    }

    m_shader->use();
    m_shader->setUniform("gVP", viewProjMatrix);
    m_shader->setUniform("gCameraPosition", camera.GetPosition());
    m_shader->setUniform("gLightDirection", lightDirection);
    m_shader->setUniform("gSkyColor", skyColor);
    m_shader->setUniform("gTime", timeSeconds);
    m_shader->setUniform("gViewportSize", vec2(static_cast<float>(viewportWidth), static_cast<float>(viewportHeight)));
    m_shader->setUniform("gDudvMap", 0);
    m_shader->setUniform("gNormalMap", 1);
    m_shader->setUniform("gSceneDepth", 2);
    m_shader->setUniform("gSceneColor", 3);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_dudvTexture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_normalTexture);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_sceneDepthTexture);
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, m_sceneColorTexture);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);

    glBindVertexArray(m_vao);
    for (const WaterBody& water : m_waterBodies) {
        const mat4 model = Translate(water.position) * Scale(water.size.x, 1.0f, water.size.y);
        m_shader->setUniform("gModelMatrix", model);
        m_shader->setUniform("gWaterSize", water.size);
        m_shader->setUniform("gShallowColor", water.shallowColor);
        m_shader->setUniform("gDeepColor", water.deepColor);
        m_shader->setUniform("gWaveStrength", water.waveStrength);
        m_shader->setUniform("gNormalScale", water.normalScale);
        m_shader->setUniform("gTerrainBounds", water.terrainBounds);
        m_shader->setUniform("gOceanMask", water.oceanMask);
        m_shader->setUniform("gShoreBand", water.shoreBand);
        m_shader->setUniform("gIsLakeMesh", false);
        glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, 0);
    }
    glBindVertexArray(0);

    if (m_lakeIndexCount > 0 && m_lakeVAO != 0) {
        m_shader->setUniform("gModelMatrix", mat4(1.0f));
        m_shader->setUniform("gWaterSize", vec2(512.0f, 512.0f));
        m_shader->setUniform("gShallowColor", m_lakeShallowColor);
        m_shader->setUniform("gDeepColor", m_lakeDeepColor);
        m_shader->setUniform("gWaveStrength", m_lakeWaveStrength);
        m_shader->setUniform("gNormalScale", m_lakeNormalScale);
        m_shader->setUniform("gTerrainBounds", vec4(0.0f));
        m_shader->setUniform("gOceanMask", 0.0f);
        m_shader->setUniform("gShoreBand", 0.0f);
        m_shader->setUniform("gIsLakeMesh", true);
        glBindVertexArray(m_lakeVAO);
        glDrawElements(GL_TRIANGLES, m_lakeIndexCount, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

    glDepthMask(GL_TRUE);
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);
}

void WaterManager::DeleteGLResources()
{
    if (m_dudvTexture != 0) glDeleteTextures(1, &m_dudvTexture);
    if (m_normalTexture != 0) glDeleteTextures(1, &m_normalTexture);
    if (m_sandTexture != 0) glDeleteTextures(1, &m_sandTexture);
    if (m_sceneColorTexture != 0) glDeleteTextures(1, &m_sceneColorTexture);
    if (m_sceneDepthTexture != 0) glDeleteTextures(1, &m_sceneDepthTexture);
    if (m_ebo != 0) glDeleteBuffers(1, &m_ebo);
    if (m_vbo != 0) glDeleteBuffers(1, &m_vbo);
    if (m_vao != 0) glDeleteVertexArrays(1, &m_vao);
    if (m_lakeEBO != 0) glDeleteBuffers(1, &m_lakeEBO);
    if (m_lakeVBO != 0) glDeleteBuffers(1, &m_lakeVBO);
    if (m_lakeVAO != 0) glDeleteVertexArrays(1, &m_lakeVAO);
}
