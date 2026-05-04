#pragma once
#include "../headers/GraphicsObject.h"
#include <glm/glm.hpp>
#include <string>

class SphereObject : public GraphicsObject
{
public:
    SphereObject();
    ~SphereObject();

    void Initialise(const std::string& shaderPath, const std::string& texturePath) override;
    void Update(float deltaTime) override;
    void Draw(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& cameraPos) override;
    void Cleanup() override;
    int GetIndexCount() const override { return indexCount; }

    void SetScale(float scale);
    void SetPosition(float x, float y, float z);
    void SetSpinSpeed(float speed);
    void SetOrbitRadius(float radius);
    void SetOrbitSpeed(float speed);
    void SetOrbitCentre(glm::vec3 centre);
    void SetOrbitParent(SphereObject* parent);
    void AdjustSpinSpeed(float delta);
    void AdjustOrbitSpeed(float delta);
    void SetLightInfo(glm::vec3 directionaLightDir, glm::vec3 directionalLightColor,
    glm::vec3 pointLightPos, glm::vec3 pointLightColor);
    void SetShadowInfo(const glm::mat4& lightSpaceMatrix, int shadowMapUnit);

    glm::vec3 GetPosition() const { return position; }

private:
    GLuint EBO = 0;
    GLuint textureID = 0;
    GLuint shaderProgram = 0;
    int indexCount = 0;

    float scale = 1.0f;
    glm::vec3 position = glm::vec3(0.0f);
    float spinSpeed = 0.5f;
    float spinAngle = 0.0f;
    float orbitSpeed = 0.0f;
    float orbitRadius = 0.0f;
    float orbitAngle = 0.0f;
    glm::vec3 orbitCentre = glm::vec3(0.0f);
    SphereObject* orbitParent = nullptr;

    // Light information set each frame by Application
    glm::vec3 directionalLightDir = glm::vec3(-1.0f, -1.0f, -1.0f);
    glm::vec3 directionalLightColor = glm::vec3(1.0f, 1.0f, 0.8f);
    glm::vec3 pointLightPos = glm::vec3(0.0f, 8.0f, 0.0f);
    glm::vec3 pointLightColor = glm::vec3(0.2f, 0.4f, 1.0f);
    glm::mat4 lightSpaceMatrix = glm::mat4(1.0f);
    int shadowMapUnit = 1;

    GLuint LoadTexture(const std::string& path);
    GLuint CreateShader(const std::string& vertPath, const std::string& fragPath);
};