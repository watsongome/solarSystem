#include "../headers/CubeObject.h"
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "../include/stb_image.h"
#include <fstream>
#include <sstream>
#include <iostream>

CubeObject::CubeObject() {}
CubeObject::~CubeObject() { Cleanup(); }

void CubeObject::SetScale(float x, float y, float z) { scale = glm::vec3(x, y, z); }
void CubeObject::SetPosition(float x, float y, float z) { position = glm::vec3(x, y, z); }
void CubeObject::SetLightInfo(glm::vec3 dd, glm::vec3 dc, glm::vec3 pp, glm::vec3 pc)
{
    directionalLightDir = dd; directionalLightColor = dc;
    pointLightPos = pp; pointLightColor = pc;
}
void CubeObject::SetShadowInfo(const glm::mat4& lsm, int unit)
{
    lightSpaceMatrix = lsm;
    shadowMapUnit = unit;
}

void CubeObject::Initialise(const std::string& shaderPath, const std::string& texturePath)
{
    float vertices[] = {
        // pos              // normal         // uv
        -0.5f,-0.5f, 0.5f,  0, 0, 1,  0,0,   0.5f,-0.5f, 0.5f,  0, 0, 1,  1,0,
         0.5f, 0.5f, 0.5f,  0, 0, 1,  1,1,  -0.5f, 0.5f, 0.5f,  0, 0, 1,  0,1,
        -0.5f,-0.5f,-0.5f,  0, 0,-1,  1,0,  -0.5f, 0.5f,-0.5f,  0, 0,-1,  1,1,
         0.5f, 0.5f,-0.5f,  0, 0,-1,  0,1,   0.5f,-0.5f,-0.5f,  0, 0,-1,  0,0,
        -0.5f,-0.5f,-0.5f, -1, 0, 0,  0,0,  -0.5f,-0.5f, 0.5f, -1, 0, 0,  1,0,
        -0.5f, 0.5f, 0.5f, -1, 0, 0,  1,1,  -0.5f, 0.5f,-0.5f, -1, 0, 0,  0,1,
         0.5f,-0.5f, 0.5f,  1, 0, 0,  0,0,   0.5f,-0.5f,-0.5f,  1, 0, 0,  1,0,
         0.5f, 0.5f,-0.5f,  1, 0, 0,  1,1,   0.5f, 0.5f, 0.5f,  1, 0, 0,  0,1,
        -0.5f, 0.5f, 0.5f,  0, 1, 0,  0,0,   0.5f, 0.5f, 0.5f,  0, 1, 0,  1,0,
         0.5f, 0.5f,-0.5f,  0, 1, 0,  1,1,  -0.5f, 0.5f,-0.5f,  0, 1, 0,  0,1,
        -0.5f,-0.5f,-0.5f,  0,-1, 0,  0,0,   0.5f,-0.5f,-0.5f,  0,-1, 0,  1,0,
         0.5f,-0.5f, 0.5f,  0,-1, 0,  1,1,  -0.5f,-0.5f, 0.5f,  0,-1, 0,  0,1,
    };
    unsigned int indices[] = {
         0, 1, 2,  2, 3, 0,   4, 5, 6,  6, 7, 4,
         8, 9,10, 10,11, 8,  12,13,14, 14,15,12,
        16,17,18, 18,19,16,  20,21,22, 22,23,20,
    };
    indexCount = 36;

    glGenVertexArrays(1, &VAO); glGenBuffers(1, &VBO); glGenBuffers(1, &EBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    int stride = 8 * sizeof(float);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void*)0);             glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(6 * sizeof(float))); glEnableVertexAttribArray(2);
    glBindVertexArray(0);

    shaderProgram = CreateShader(shaderPath + ".vert", shaderPath + ".frag");
    textureID = LoadTexture(texturePath);
}

void CubeObject::Update(float)
{
    transform = glm::mat4(1.0f);
    transform = glm::translate(transform, position);
    transform = glm::scale(transform, scale);
}

void CubeObject::Draw(const glm::mat4& view, const glm::mat4& proj, const glm::vec3& camPos)
{
    glUseProgram(shaderProgram);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(transform));
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(proj));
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
    glUniform1f(glGetUniformLocation(shaderProgram, "texScale"), 20.0f);
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void CubeObject::Cleanup()
{
    glDeleteVertexArrays(1, &VAO); glDeleteBuffers(1, &VBO); glDeleteBuffers(1, &EBO);
    glDeleteTextures(1, &textureID); glDeleteProgram(shaderProgram);
}

GLuint CubeObject::LoadTexture(const std::string& path)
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
    }
    else
    {
        std::cerr << "FAILED texture: " << path << "\n"; // print if texture file is corrupted
        glBindTexture(GL_TEXTURE_2D, id);
        unsigned char white[] = { 255,255,255 };
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, white);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    stbi_image_free(data);
    return id;
}

GLuint CubeObject::CreateShader(const std::string& vp, const std::string& fp)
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