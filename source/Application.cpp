#include "../headers/Application.h"
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <fstream>
#include <sstream>
#include <cmath>

Application* Application::s_Instance = nullptr;

void Application::Initialise(int width, int height, const std::string& windowName)
{
    width = width; height = height;
    s_Instance = this;

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    mainWindow = glfwCreateWindow(width, height, windowName.c_str(), nullptr, nullptr);
    glfwMakeContextCurrent(mainWindow);
    glfwSetFramebufferSizeCallback(mainWindow, FramebufferSizeCallback);
    glfwSetCursorPosCallback(mainWindow, MouseCallback);
    glfwSetInputMode(mainWindow, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);
    glEnable(GL_DEPTH_TEST);

    // Shadow map FBO
    glGenFramebuffers(1, &shadowFBO);
    glGenTextures(1, &shadowMap);
    glBindTexture(GL_TEXTURE_2D, shadowMap);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    float border[] = { 1,1,1,1 };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowMap, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    shadowShader = CreateShadowShader();
    std::cout << "Shadow FBO OK\n"; // testing

    // shader and texture absolute paths
    std::string shaderPath = "shaders/object";
    std::string texturePath = "textures/";

    // Sun
    Sun = new SphereObject();
    Sun->SetScale(3.0f);
    Sun->SetSpinSpeed(0.2f);
    Sun->Initialise(shaderPath, texturePath + "sunmap.jpg");
    solarSystemObjects.push_back(Sun);

    // Mercury
    auto* p1 = new SphereObject();
    p1->SetScale(0.5f); p1->SetSpinSpeed(0.8f);
    p1->SetOrbitRadius(6.0f); p1->SetOrbitSpeed(1.2f);
    p1->Initialise(shaderPath, texturePath + "mercurymap.jpg");
    solarSystemObjects.push_back(p1);

    // Earth
    auto* earth = new SphereObject();
    earth->SetScale(0.8f); earth->SetSpinSpeed(0.6f);
    earth->SetOrbitRadius(10.0f); earth->SetOrbitSpeed(0.7f);
    earth->Initialise(shaderPath, texturePath + "earthmap1k.jpg");
    solarSystemObjects.push_back(earth);

    // Moon (orbits earth)
    Moon = new SphereObject();
    Moon->SetScale(0.2f); Moon->SetSpinSpeed(0.5f);
    Moon->SetOrbitRadius(2.0f); Moon->SetOrbitSpeed(2.0f);
    Moon->SetOrbitParent(earth);
    Moon->Initialise(shaderPath, texturePath + "moon2.jpg");
    solarSystemObjects.push_back(Moon);

    // Mars
    auto* p3 = new SphereObject();
    p3->SetScale(1.2f); p3->SetSpinSpeed(0.4f);
    p3->SetOrbitRadius(15.0f); p3->SetOrbitSpeed(0.4f);
    p3->Initialise(shaderPath, texturePath + "marsmap1k.jpg");
    solarSystemObjects.push_back(p3);

    // Jupiter
    auto* p4 = new SphereObject();
    p4->SetScale(1.8f); p4->SetSpinSpeed(0.3f);
    p4->SetOrbitRadius(21.0f); p4->SetOrbitSpeed(0.2f);
    p4->Initialise(shaderPath, texturePath + "jupitermap.jpg");
    solarSystemObjects.push_back(p4);

    // Floor (required by spec - CubeObject with index buffer)
    auto* floor = new CubeObject();
    floor->SetPosition(0.0f, -5.0f, 0.0f);
    floor->SetScale(60.0f, 0.2f, 60.0f);
    floor->Initialise(shaderPath, texturePath + "marsmap1k.jpg");
    solarSystemObjects.push_back(floor);
}

void Application::Run()
{
    while (!glfwWindowShouldClose(mainWindow))
    {
        float now = (float)glfwGetTime();
        deltaTime = now - lastFrame;
        lastFrame = now;

        ProcessInput();

        // Orbit blue point light around sun
        pointLightAngle += 0.5f * deltaTime;
        glm::vec3 plPos(8.0f * cos(pointLightAngle), 8.0f, 8.0f * sin(pointLightAngle));
        glm::vec3 plColor(0.2f, 0.4f, 1.0f);
        glm::vec3 dlDir(-0.5f, -1.0f, -0.5f);
        glm::vec3 dlColor(1.0f, 1.0f, 0.7f);

        // Update all objects
        for (auto* obj : solarSystemObjects)
        {
            if (auto* s = dynamic_cast<SphereObject*>(obj))
                s->SetLightInfo(dlDir, dlColor, plPos, plColor);
            if (auto* c = dynamic_cast<CubeObject*>(obj))
                c->SetLightInfo(dlDir, dlColor, plPos, plColor);
            obj->Update(deltaTime);
        }

        // Light space matrix - point light looking down at origin
        glm::mat4 lightProj = glm::perspective(glm::radians(90.0f), 1.0f, 1.0f, 100.0f);
        glm::mat4 lightView = glm::lookAt(plPos, glm::vec3(0.0f), glm::vec3(0, 1, 0));
        lightSpaceMatrix = lightProj * lightView;

        
        // Render scene into shadow depth map
        glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
        glBindFramebuffer(GL_FRAMEBUFFER, shadowFBO);
        glClear(GL_DEPTH_BUFFER_BIT);
        glUseProgram(shadowShader);
        glUniformMatrix4fv(glGetUniformLocation(shadowShader, "lightSpaceMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));
        for (int i = 0; i < (int)solarSystemObjects.size(); i++)
        {
            if (solarSystemObjects[i] == Sun) continue; // Sun is the light source - skip it
            glUniformMatrix4fv(glGetUniformLocation(shadowShader, "model"), 1, GL_FALSE, glm::value_ptr(solarSystemObjects[i]->GetTransform()));
            glBindVertexArray(solarSystemObjects[i]->GetVAO());
            glDrawElements(GL_TRIANGLES, solarSystemObjects[i]->GetIndexCount(), GL_UNSIGNED_INT, 0);
        }
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        // Render scene with lighting and shadows
        glViewport(0, 0, width, height);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 view = glm::lookAt(cameraPosition, cameraPosition + cameraFront, cameraUp);
        glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)width / height, 0.1f, 300.0f);

        // Bind shadow map to texture unit 1
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, shadowMap);

        for (auto* object : solarSystemObjects)
        {
            if (auto* s = dynamic_cast<SphereObject*>(object))
                s->SetShadowInfo(lightSpaceMatrix, 1);
            if (auto* c = dynamic_cast<CubeObject*>(object))
                c->SetShadowInfo(lightSpaceMatrix, 1);
            object->Draw(view, proj, cameraPosition);
        }

        glfwSwapBuffers(mainWindow);
        glfwPollEvents();
    }
}

void Application::ProcessInput()
{
    float speed = 5.0f * deltaTime;
    if (glfwGetKey(mainWindow, GLFW_KEY_W) == GLFW_PRESS) cameraPosition += speed * cameraFront;
    if (glfwGetKey(mainWindow, GLFW_KEY_S) == GLFW_PRESS) cameraPosition -= speed * cameraFront;
    if (glfwGetKey(mainWindow, GLFW_KEY_A) == GLFW_PRESS) cameraPosition -= glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;
    if (glfwGetKey(mainWindow, GLFW_KEY_D) == GLFW_PRESS) cameraPosition += glm::normalize(glm::cross(cameraFront, cameraUp)) * speed;
    if (glfwGetKey(mainWindow, GLFW_KEY_UP) == GLFW_PRESS) Sun->AdjustSpinSpeed(0.5f * deltaTime);
    if (glfwGetKey(mainWindow, GLFW_KEY_DOWN) == GLFW_PRESS) Sun->AdjustSpinSpeed(-0.5f * deltaTime);
    if (glfwGetKey(mainWindow, GLFW_KEY_LEFT) == GLFW_PRESS) Moon->AdjustOrbitSpeed(0.5f * deltaTime);
    if (glfwGetKey(mainWindow, GLFW_KEY_RIGHT) == GLFW_PRESS) Moon->AdjustOrbitSpeed(-0.5f * deltaTime);
    if (glfwGetKey(mainWindow, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(mainWindow, true);
}

void Application::ShutDown()
{
    for (auto* object : solarSystemObjects) { object->Cleanup(); delete object; }
    solarSystemObjects.clear();
    glDeleteFramebuffers(1, &shadowFBO);
    glDeleteTextures(1, &shadowMap);
    glDeleteProgram(shadowShader);
    glfwDestroyWindow(mainWindow);
    glfwTerminate();
}

GLuint Application::CreateShadowShader()
{
    auto read = [](const std::string& path) {
        std::ifstream f(path);
        if (!f.is_open()) std::cerr << "Cannot open: " << path << "\n";
        std::stringstream ss; ss << f.rdbuf(); return ss.str();
        };
    std::string shadowVertexShader = read( "shaders/shadow.vert");
    std::string shadowFragmentShader = read( "shaders/shadow.frag");
    const char* vertexSource = shadowVertexShader.c_str(), * fragmentSource = shadowFragmentShader.c_str();

    int ok; char log[512]; // I had path issues ok variable is for testing 
    GLuint vert = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vert, 1, &vertexSource, nullptr); glCompileShader(vert);
    glGetShaderiv(vert, GL_COMPILE_STATUS, &ok);
    if (!ok) { glGetShaderInfoLog(vert, 512, nullptr, log); std::cerr << "Shadow vert:" << log << "\n"; }
    GLuint frag = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(frag, 1, &fragmentSource, nullptr); glCompileShader(frag);
    glGetShaderiv(frag, GL_COMPILE_STATUS, &ok);
    if (!ok) { glGetShaderInfoLog(frag, 512, nullptr, log); std::cerr << "Shadow frag:" << log << "\n"; }
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vert); glAttachShader(prog, frag); glLinkProgram(prog);
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) { glGetProgramInfoLog(prog, 512, nullptr, log); std::cerr << "Shadow link:" << log << "\n"; }
    else std::cout << "Shadow shader OK\n";
    glDeleteShader(vert); glDeleteShader(frag);
    return prog;
}

void Application::MouseCallback(GLFWwindow*, double xpos, double ypos)
{
    if (!s_Instance) return;
    auto& a = *s_Instance;
    if (a.firstMousePosition) { a.cursorLastPosition_X = xpos; a.cursorLastPosition_Y = ypos; a.firstMousePosition = false; }
    float xoff = (xpos - a.cursorLastPosition_X) * 0.05f;
    float yoff = (a.cursorLastPosition_Y - ypos) * 0.05f;
    a.cursorLastPosition_X = xpos; a.cursorLastPosition_Y = ypos;
    a.cameraYaw += xoff; a.cameraPitch += yoff;
    a.cameraPitch = glm::clamp(a.cameraPitch, -89.0f, 89.0f);
    a.cameraFront = glm::normalize(glm::vec3(
        cos(glm::radians(a.cameraYaw)) * cos(glm::radians(a.cameraPitch)),
        sin(glm::radians(a.cameraPitch)),
        sin(glm::radians(a.cameraYaw)) * cos(glm::radians(a.cameraPitch))
    ));
}

void Application::FramebufferSizeCallback(GLFWwindow*, int w, int h)
{
    glViewport(0, 0, w, h);
    if (s_Instance) { s_Instance->width = w; s_Instance->height = h; }
}