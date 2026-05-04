#include "../headers/SphereObject.h"
#include "../headers/Sphere.h"
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#define STB_IMAGE_IMPLEMENTATION
#include "../include/stb_image.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <cmath>

// constructor and destructor
SphereObject::SphereObject() {}
SphereObject::~SphereObject() { Cleanup(); }

void SphereObject::SetScale(float s) { scale = s; }
void SphereObject::SetPosition(float x, float y, float z) { position = glm::vec3(x, y, z); }
void SphereObject::SetSpinSpeed(float s) { spinSpeed = s; }
void SphereObject::SetOrbitRadius(float r) { orbitRadius = r; }
void SphereObject::SetOrbitSpeed(float s) { orbitSpeed = s; }
void SphereObject::SetOrbitCentre(glm::vec3 c) { orbitCentre = c; }
void SphereObject::SetOrbitParent(SphereObject* p) { orbitParent = p; }
void SphereObject::AdjustSpinSpeed(float d) { spinSpeed += d; }
void SphereObject::AdjustOrbitSpeed(float d) { orbitSpeed += d; }
void SphereObject::SetLightInfo(glm::vec3 dd, glm::vec3 dc, glm::vec3 pp, glm::vec3 pc)
{
    directionalLightDir = dd; directionalLightColor = dc;
    pointLightPos = pp; pointLightColor = pc;
}
void SphereObject::SetShadowInfo(const glm::mat4& lsm, int unit)
{
    lightSpaceMatrix = lsm;
    shadowMapUnit = unit;
}

void SphereObject::Initialise(const std::string& shaderPath, const std::string& texturePath)
{
    Sphere sphere(1.0f, 36, 18);
    indexCount = (int)sphere.getIndexCount();

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sphere.getInterleavedVertexSize(), sphere.getInterleavedVertices(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sphere.getIndexSize(), sphere.getIndices(), GL_STATIC_DRAW);
    int stride = sphere.getInterleavedStride();
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);

    shaderProgram = CreateShader(shaderPath + ".vert", shaderPath + ".frag");
    textureID = LoadTexture(texturePath);
}

void SphereObject::Update(float deltaTime)
{
    spinAngle += spinSpeed * deltaTime;
    if (orbitRadius > 0.0f)
    {
        orbitAngle += orbitSpeed * deltaTime;
        glm::vec3 centre = orbitParent ? orbitParent->GetPosition() : orbitCentre;
        position.x = centre.x + orbitRadius * cos(orbitAngle);
        position.z = centre.z + orbitRadius * sin(orbitAngle);
        position.y = centre.y;
    }
    transform = glm::mat4(1.0f);
    transform = glm::translate(transform, position);
    transform = glm::rotate(transform, spinAngle, glm::vec3(0, 1, 0));
    transform = glm::scale(transform, glm::vec3(scale));
}

void SphereObject::Draw(const glm::mat4& view, const glm::mat4& projection, const glm::vec3& camPos)
{
    glUseProgram(shaderProgram);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(transform));
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniform3fv(glGetUniformLocation(shaderProgram, "camPos"), 1, glm::value_ptr(camPos));
    glUniform3fv(glGetUniformLocation(shaderProgram, "dirLightDir"), 1, glm::value_ptr(directionalLightDir));
    glUniform3fv(glGetUniformLocation(shaderProgram, "dirLightColor"), 1, glm::value_ptr(directionalLightColor));
    glUniform3fv(glGetUniformLocation(shaderProgram, "pointLightPos"), 1, glm::value_ptr(pointLightPos));
    glUniform3fv(glGetUniformLocation(shaderProgram, "pointLightColor"), 1, glm::value_ptr(pointLightColor));
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "lightSpaceMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));
    glUniform1i(glGetUniformLocation(shaderProgram, "shadowMap"), shadowMapUnit);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glUniform1i(glGetUniformLocation(shaderProgram, "tex"), 0);
    glUniform1f(glGetUniformLocation(shaderProgram, "texScale"), 1.0f);
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void SphereObject::Cleanup()
{
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteTextures(1, &textureID);
    glDeleteProgram(shaderProgram);
}

GLuint SphereObject::LoadTexture(const std::string& path)
{
    GLuint id; glGenTextures(1, &id);
    stbi_set_flip_vertically_on_load(true);
    int w, h, ch;
    unsigned char* data = stbi_load(path.c_str(), &w, &h, &ch, 0);
    if (data)
    {
        GLenum fmt = (ch == 4) ? GL_RGBA : GL_RGB;
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        std::cout << "Texture OK: " << path << "\n";
    }
    else
    {
        // Fallback: 1x1 white
        std::cerr << "FAILED texture: " << path << " - using white\n";
        glBindTexture(GL_TEXTURE_2D, id);
        unsigned char white[] = { 255,255,255 };
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, white);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    stbi_image_free(data);
    return id;
}

GLuint SphereObject::CreateShader(const std::string& vp, const std::string& fp)
{
    auto read = [](const std::string& p) {
        std::ifstream f(p);
        if (!f.is_open()) std::cerr << "Cannot open: " << p << "\n";
        std::stringstream ss; ss << f.rdbuf(); return ss.str();
        };
    std::string vs = read(vp), fs = read(fp);
    const char* vc = vs.c_str(), * fc = fs.c_str();
    int ok; char log[512];
    GLuint vert = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vert, 1, &vc, nullptr); glCompileShader(vert);
    glGetShaderiv(vert, GL_COMPILE_STATUS, &ok);
    if (!ok) { glGetShaderInfoLog(vert, 512, nullptr, log); std::cerr << "Vert:" << log << "\n"; }
    GLuint frag = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(frag, 1, &fc, nullptr); glCompileShader(frag);
    glGetShaderiv(frag, GL_COMPILE_STATUS, &ok);
    if (!ok) { glGetShaderInfoLog(frag, 512, nullptr, log); std::cerr << "Frag:" << log << "\n"; }
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vert); glAttachShader(prog, frag); glLinkProgram(prog);
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) { glGetProgramInfoLog(prog, 512, nullptr, log); std::cerr << "Link:" << log << "\n"; }
    glDeleteShader(vert); glDeleteShader(frag);
    return prog;
}