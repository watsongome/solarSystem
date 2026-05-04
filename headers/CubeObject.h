#pragma once
#include "../headers/GraphicsObject.h"
#include <glm/glm.hpp>
#include <string>

class CubeObject : public GraphicsObject
{
public:
    CubeObject();
    ~CubeObject();

    // Inherited methods from GraphicObject.h
    void Initialise(const std::string& shaderPath, const std::string& texturePath) override;
    void Update(float deltaTime) override;
    void Draw(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& cameraPos) override;
    void Cleanup() override;
    int GetIndexCount() const override { return indexCount; }

    void SetScale(float x, float y, float z);
    void SetPosition(float x, float y, float z);
    void SetLightInfo(glm::vec3 diriectionalLightDir, glm::vec3 directionalLightColor,
    glm::vec3 pointLightPos, glm::vec3 pointLightColor);
    void SetShadowInfo(const glm::mat4& lightSpaceMatrix, int shadowMapUnit);

private:
    GLuint EBO = 0;
    GLuint textureID = 0;
    GLuint shaderProgram = 0;
    int indexCount = 0;

    glm::vec3 scale = glm::vec3(1.0f);
    glm::vec3 position = glm::vec3(0.0f);

    glm::vec3 directionalLightDir = glm::vec3(-1.0f, -1.0f, -1.0f);
    glm::vec3 directionalLightColor = glm::vec3(1.0f, 1.0f, 0.8f);
    glm::vec3 pointLightPos = glm::vec3(0.0f, 8.0f, 0.0f);
    glm::vec3 pointLightColor = glm::vec3(0.2f, 0.4f, 1.0f);
    glm::mat4 lightSpaceMatrix = glm::mat4(1.0f);
    int shadowMapUnit = 1;

    GLuint LoadTexture(const std::string& path);
    GLuint CreateShader(const std::string& vertPath, const std::string& fragPath);
};