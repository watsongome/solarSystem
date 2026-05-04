#pragma once
#include "../headers/GraphicsObject.h"
#include "../headers/SphereObject.h"
#include "../headers/CubeObject.h"
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <vector>
#include <string>

class Application
{
public:
    void Initialise(int width, int height, const std::string& windowName);
    void Run();
    void ShutDown();

private:
    void ProcessInput();

    GLFWwindow* mainWindow = nullptr;

	// vector of all objects in the solar system
    std::vector<GraphicsObject*> solarSystemObjects;

    // direct pointers to objects that need to be controlled
    SphereObject* Sun = nullptr;
    SphereObject* Moon = nullptr;

    // Camera
    glm::vec3 cameraPosition = glm::vec3(0.0f, 15.0f, 35.0f);
    glm::vec3 cameraFront = glm::vec3(0.0f, -0.2f, -1.0f);
    glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
    float cameraYaw = -90.0f;
    float cameraPitch = -10.0f;
    float cursorLastPosition_X = 400.0f;
    float cursorLastPosition_Y = 300.0f;
    bool  firstMousePosition = true;

    // Timing
    float deltaTime = 0.0f;
    float lastFrame = 0.0f;

    // Point light orbit
    float pointLightAngle = 0.0f;

    // Shadow map
    GLuint shadowFBO = 0;
    GLuint shadowMap = 0;
    GLuint shadowShader = 0;
    const unsigned int SHADOW_WIDTH = 2048;
    const unsigned int SHADOW_HEIGHT = 2048;
    glm::mat4 lightSpaceMatrix = glm::mat4(1.0f);

    GLuint CreateShadowShader();

    int width = 800;
    int height = 600;

    static void MouseCallback(GLFWwindow* window, double xpos, double ypos);
    static void FramebufferSizeCallback(GLFWwindow* window, int w, int h);
    static Application* s_Instance;
};