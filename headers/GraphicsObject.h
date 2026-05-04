#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include <string>

class GraphicsObject
{
public:
    // GraphicsObject destructor
    virtual ~GraphicsObject() {}

    // Pure abstract methods
    virtual void Initialise(const std::string& shaderPath, const std::string& texturePath) = 0;
    virtual void Update(float deltaTime) = 0;
    virtual void Draw(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& cameraPos) = 0;
    virtual void Cleanup() = 0;
    virtual int GetIndexCount() const = 0;

	const glm::mat4& GetTransform() const { return transform; } // transformation matrix
	GLuint GetVAO() const { return VAO; } // vertex array object

protected:
	glm::mat4 transform = glm::mat4(1.0f); // model transformation matrix
    GLuint VBO = 0;
    GLuint VAO = 0; 
};