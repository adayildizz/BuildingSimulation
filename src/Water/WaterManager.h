#pragma once

#include "Angel.h"
#include "Core/Shader.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

class Camera;
class TerrainGrid;
class Texture;

class WaterManager {
public:
    struct WaterBody {
        vec3 position;
        vec2 size;
        vec3 shallowColor;
        vec3 deepColor;
        float waveStrength;
        float normalScale;
        vec4 terrainBounds;
        float oceanMask;
        float shoreBand;
    };

    struct Seabed {
        vec3 position;
        vec2 size;
        vec4 terrainBounds;
        float oceanMask;
        float shoreBand;
    };

    WaterManager();
    ~WaterManager();

    bool Init(int gridResolution = 160);
    void AddWaterBody(const vec3& position, const vec2& size,
                      const vec3& shallowColor = vec3(0.18f, 0.62f, 0.78f),
                      const vec3& deepColor = vec3(0.02f, 0.14f, 0.30f),
                      float waveStrength = 1.0f,
                      float normalScale = 1.0f,
                      const vec4& terrainBounds = vec4(0.0f),
                      float oceanMask = 0.0f,
                      float shoreBand = 0.0f);
    void AddLakeBrush(const vec3& position, float radius, float waterLevel);
    void AddOceanAroundTerrain(const TerrainGrid& terrain, float margin, float waterHeight);
    bool AddWaterAtCursor(const TerrainGrid& terrain, const vec3& worldPoint,
                          float radius, float heightOffset);
    void RenderSeabed(const mat4& viewProjMatrix, const vec3& lightDirection);
    void CaptureSceneColor(int width, int height);
    void CaptureSceneDepth(int width, int height);
    void Render(const mat4& viewProjMatrix, const Camera& camera,
                const vec3& lightDirection, const vec3& skyColor, float timeSeconds,
                int viewportWidth, int viewportHeight);

    bool HasWaterBodies() const { return !m_waterBodies.empty(); }
    bool HasLake() const { return m_lakeIndexCount > 0; }
    void RebuildLakeMeshPublic() { RebuildLakeMesh(); }

private:
    void CreateMesh(int gridResolution);
    bool InitSeabedShader();
    GLuint LoadTexture(const std::string& texturePath);
    void RebuildLakeMesh();
    void DeleteGLResources();

    struct LakeCell {
        float height;
    };

    struct LakeVertex {
        vec3 position;
        vec2 texCoord;
        float edgeWeight; // 0=boundary, 1=interior
    };

    std::shared_ptr<Shader> m_shader;
    std::shared_ptr<Shader> m_seabedShader;
    std::vector<WaterBody> m_waterBodies;
    std::vector<Seabed> m_seabeds;

    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_ebo = 0;
    GLuint m_lakeVAO = 0;
    GLuint m_lakeVBO = 0;
    GLuint m_lakeEBO = 0;
    GLuint m_dudvTexture = 0;
    GLuint m_normalTexture = 0;
    GLuint m_sandTexture = 0;
    GLuint m_sceneColorTexture = 0;
    GLuint m_sceneDepthTexture = 0;
    int m_sceneColorWidth = 0;
    int m_sceneColorHeight = 0;
    int m_sceneDepthWidth = 0;
    int m_sceneDepthHeight = 0;
    GLsizei m_indexCount = 0;
    GLsizei m_lakeIndexCount = 0;
    float m_lakeCellSize = 7.0f;
    vec3 m_lakeShallowColor = vec3(0.20f, 0.58f, 0.70f);
    vec3 m_lakeDeepColor = vec3(0.015f, 0.09f, 0.18f);
    float m_lakeWaveStrength = 0.34f;
    float m_lakeNormalScale = 0.76f;
    std::unordered_map<long long, LakeCell> m_lakeCells;
};
