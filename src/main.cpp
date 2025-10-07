#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#define STB_IMAGE_IMPLEMENTATION
#include "includes/stb_image.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <deque>
#include <iomanip>
#include <cstdlib>
#include <ctime>
#include <cmath> // For atan2

// --- FORWARD DECLARATIONS & GLOBALS ---
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
GLuint createShaderProgram(const char* vertexPath, const char* fragmentPath);
GLuint loadTexture(const char* path);
struct Mesh { GLuint VAO, VBO, EBO; unsigned int indexCount = 0; };
Mesh loadModel(const char* path);
void processInput(GLFWwindow *window);
glm::vec3 getNewFoodPosition(const std::deque<glm::vec3>& worm_body);

unsigned int SCR_WIDTH = 800;
unsigned int SCR_HEIGHT = 600;
const int PLAY_AREA_SIZE = 19;
float cameraHeight = ( (float)PLAY_AREA_SIZE / tan(glm::radians(45.0f / 2.0f)) ) + 5.0f;
glm::vec3 cameraPos = glm::vec3(0.0f, cameraHeight, 0.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, -1.0f, 0.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 0.0f, -1.0f);
enum Direction { UP, DOWN, LEFT, RIGHT };
Direction wormDir = RIGHT;
bool game_over = false;

// --- MAIN FUNCTION ---
int main() {
    srand(time(NULL));
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Worm Game", NULL, NULL);
    if (window == NULL) { std::cout << "Failed to create GLFW window" << std::endl; glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) { std::cout << "Failed to initialize GLEW" << std::endl; return -1; }
    glEnable(GL_DEPTH_TEST);

    GLuint shaderProgram = createShaderProgram("src/shaders/object.vert", "src/shaders/object.frag");
    
    Mesh headModel = loadModel("assets/models/worm_head.obj");
    Mesh bodyModel = loadModel("assets/models/worm_body.obj");
    Mesh tailModel = loadModel("assets/models/worm_tail.obj");
    Mesh foodModel = loadModel("assets/models/food.obj");
    Mesh groundModel = loadModel("assets/models/ground.obj");
    Mesh wallModel = loadModel("assets/models/wall.obj");
    
    GLuint wormDiffuseMap = loadTexture("assets/textures/worm_diffuse.png");
    GLuint wormNormalMap = loadTexture("assets/textures/worm_normal.png");
    GLuint foodDiffuseMap = loadTexture("assets/textures/food_diffuse.png");
    GLuint groundDiffuseMap = loadTexture("assets/textures/ground_diffuse.png");
    GLuint wallDiffuseMap = loadTexture("assets/textures/wall_diffuse.png");

    std::deque<glm::vec3> worm_body;
    for(int i = 0; i < 3; ++i) worm_body.push_front(glm::vec3(i, 0.0f, 0.0f));

    glm::vec3 foodPos = getNewFoodPosition(worm_body);
    glm::vec3 lightPos = glm::vec3(0.0f, 15.0f, 0.0f);

    float lastTime = 0.0f;
    float timer = 0.0f;
    float moveInterval = 0.2f;

    while (!glfwWindowShouldClose(window)) {
        float currentTime = (float)glfwGetTime();
        timer += currentTime - lastTime;
        lastTime = currentTime;

        processInput(window);

        if (timer > moveInterval && !game_over) {
            timer = 0.0f;
            glm::vec3 new_head_pos = worm_body.front();
            if (wormDir == UP) new_head_pos.z -= 1.0f;
            if (wormDir == DOWN) new_head_pos.z += 1.0f;
            if (wormDir == LEFT) new_head_pos.x -= 1.0f;
            if (wormDir == RIGHT) new_head_pos.x += 1.0f;

            bool ate_food = false;
            if (glm::distance(new_head_pos, foodPos) < 2.1f) {
                ate_food = true;
                foodPos = getNewFoodPosition(worm_body);
            }

            if (abs(new_head_pos.x) > PLAY_AREA_SIZE || abs(new_head_pos.z) > PLAY_AREA_SIZE) { game_over = true; }
            for (size_t i = 1; i < worm_body.size(); ++i) {
                if (glm::distance(new_head_pos, worm_body[i]) < 0.1f) { game_over = true; break; }
            }

            if (!game_over) {
                worm_body.push_front(new_head_pos);
                if (!ate_food) { worm_body.pop_back(); }
            }
        }

        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 1000.0f);
        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniform3fv(glGetUniformLocation(shaderProgram, "lightPos"), 1, glm::value_ptr(lightPos));
        glUniform3fv(glGetUniformLocation(shaderProgram, "viewPos"), 1, glm::value_ptr(cameraPos));
        glUniform1i(glGetUniformLocation(shaderProgram, "diffuseMap"), 0);
        glUniform1i(glGetUniformLocation(shaderProgram, "normalMap"), 1);

        glUniform1i(glGetUniformLocation(shaderProgram, "useNormalMap"), 1);
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, wormDiffuseMap);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, wormNormalMap);
        
        // ### FINAL FIX: INTELLIGENT DRAWING LOOP WITH CORRECT, SIMPLIFIED ROTATION ###
        for (size_t i = 0; i < worm_body.size(); ++i) {
            glm::vec3 segment_pos = worm_body[i];
            glm::vec3 direction_vec = glm::vec3(1.0f, 0.0f, 0.0f); // Default to RIGHT
            Mesh current_mesh;

            if (i == 0) { // HEAD
                current_mesh = headModel;
                if (wormDir == UP) direction_vec = glm::vec3(0.0f, 0.0f, -1.0f);
                else if (wormDir == DOWN) direction_vec = glm::vec3(0.0f, 0.0f, 1.0f);
                else if (wormDir == LEFT) direction_vec = glm::vec3(-1.0f, 0.0f, 0.0f);
                // No 'else' needed, default is RIGHT
            } else { // BODY OR TAIL
                direction_vec = worm_body[i - 1] - segment_pos;
                current_mesh = (i == worm_body.size() - 1) ? tailModel : bodyModel;
            }

            // Use atan2 to get the angle from the direction vector.
            // This works for any direction on the XZ plane.
            float rotation_angle = -glm::degrees(atan2(direction_vec.z, direction_vec.x));
            
            glBindVertexArray(current_mesh.VAO);
            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, segment_pos);
            // Single, correct rotation around the Y-axis (the "up" axis).
            model = glm::rotate(model, glm::radians(rotation_angle), glm::vec3(0.0f, 1.0f, 0.0f));
            
            glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
            glDrawElements(GL_TRIANGLES, current_mesh.indexCount, GL_UNSIGNED_INT, 0);
        }

        // Draw Food, Ground, Walls (no changes)
        // ... (rest of the drawing code is the same)
        glUniform1i(glGetUniformLocation(shaderProgram, "useNormalMap"), 0);
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, foodDiffuseMap);
        glBindVertexArray(foodModel.VAO);
        glm::mat4 model = glm::mat4(1.0f); model = glm::translate(model, foodPos);
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glDrawElements(GL_TRIANGLES, foodModel.indexCount, GL_UNSIGNED_INT, 0);
        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, groundDiffuseMap);
        glBindVertexArray(groundModel.VAO);
        model = glm::mat4(1.0f); model = glm::translate(model, glm::vec3(0.0f, -0.5f, 0.0f));
        model = glm::scale(model, glm::vec3(200.0f, 1.0f, 200.0f));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glDrawElements(GL_TRIANGLES, groundModel.indexCount, GL_UNSIGNED_INT, 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, wallDiffuseMap);
        glBindVertexArray(wallModel.VAO);
        float wall_pos = PLAY_AREA_SIZE + 0.5f;
        float wall_scale = PLAY_AREA_SIZE + 1.0f;
        model = glm::mat4(1.0f); model = glm::translate(model, glm::vec3(0, 0, wall_pos)); model = glm::scale(model, glm::vec3(wall_scale, 1.0f, 1.0f));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glDrawElements(GL_TRIANGLES, wallModel.indexCount, GL_UNSIGNED_INT, 0);
        model = glm::mat4(1.0f); model = glm::translate(model, glm::vec3(0, 0, -wall_pos)); model = glm::scale(model, glm::vec3(wall_scale, 1.0f, 1.0f));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glDrawElements(GL_TRIANGLES, wallModel.indexCount, GL_UNSIGNED_INT, 0);
        model = glm::mat4(1.0f); model = glm::translate(model, glm::vec3(wall_pos, 0, 0)); model = glm::rotate(model, glm::radians(90.0f), glm::vec3(0,1,0)); model = glm::scale(model, glm::vec3(wall_scale, 1.0f, 1.0f));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glDrawElements(GL_TRIANGLES, wallModel.indexCount, GL_UNSIGNED_INT, 0);
        model = glm::mat4(1.0f); model = glm::translate(model, glm::vec3(-wall_pos, 0, 0)); model = glm::rotate(model, glm::radians(90.0f), glm::vec3(0,1,0)); model = glm::scale(model, glm::vec3(wall_scale, 1.0f, 1.0f));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glDrawElements(GL_TRIANGLES, wallModel.indexCount, GL_UNSIGNED_INT, 0);

        glBindVertexArray(0);
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    glfwTerminate();
    return 0;
}

// --- FUNCTION IMPLEMENTATIONS ---

glm::vec3 getNewFoodPosition(const std::deque<glm::vec3>& worm_body) {
    glm::vec3 new_pos;
    bool position_is_safe;
    do {
        position_is_safe = true;
        int spawn_range = (PLAY_AREA_SIZE - 1) * 2;
        new_pos.x = (rand() % spawn_range) - (PLAY_AREA_SIZE - 1);
        new_pos.y = 0.0f;
        new_pos.z = (rand() % spawn_range) - (PLAY_AREA_SIZE - 1);
        for (const auto& segment : worm_body) {
            if (glm::distance(new_pos, segment) < 1.0f) {
                position_is_safe = false;
                break;
            }
        }
    } while (!position_is_safe);
    return new_pos;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
    SCR_WIDTH = width;
    SCR_HEIGHT = height;
}

void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS && wormDir != DOWN) wormDir = UP;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS && wormDir != UP) wormDir = DOWN;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS && wormDir != RIGHT) wormDir = LEFT;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS && wormDir != LEFT) wormDir = RIGHT;
}

GLuint createShaderProgram(const char* vertexPath, const char* fragmentPath) {
    std::string vertexCode; std::string fragmentCode; std::ifstream vShaderFile; std::ifstream fShaderFile;
    vShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit); fShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    try {
        vShaderFile.open(vertexPath); fShaderFile.open(fragmentPath); std::stringstream vShaderStream, fShaderStream;
        vShaderStream << vShaderFile.rdbuf(); fShaderStream << fShaderFile.rdbuf();
        vShaderFile.close(); fShaderFile.close();
        vertexCode = vShaderStream.str(); fragmentCode = fShaderStream.str();
    } catch (std::ifstream::failure& e) { std::cout << "ERROR::SHADER::FILE_NOT_SUCCESFULLY_READ: " << e.what() << std::endl; return 0; }
    const char* vShaderCode = vertexCode.c_str(); const char* fShaderCode = fragmentCode.c_str();
    GLuint vertex, fragment; int success; char infoLog[512];
    vertex = glCreateShader(GL_VERTEX_SHADER); glShaderSource(vertex, 1, &vShaderCode, NULL); glCompileShader(vertex);
    glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
    if (!success) { glGetShaderInfoLog(vertex, 512, NULL, infoLog); std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl; }
    fragment = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(fragment, 1, &fShaderCode, NULL); glCompileShader(fragment);
    glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
    if (!success) { glGetShaderInfoLog(fragment, 512, NULL, infoLog); std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl; }
    GLuint ID = glCreateProgram(); glAttachShader(ID, vertex); glAttachShader(ID, fragment); glLinkProgram(ID);
    glGetProgramiv(ID, GL_LINK_STATUS, &success);
    if (!success) { glGetProgramInfoLog(ID, 512, NULL, infoLog); std::cout << "ERROR::PROGRAM_LINKING_ERROR\n" << infoLog << std::endl; }
    glDeleteShader(vertex); glDeleteShader(fragment);
    return ID;
}

GLuint loadTexture(const char* path) {
    GLuint textureID; glGenTextures(1, &textureID); int width, height, nrComponents; unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data) { GLenum format = GL_RGB; if (nrComponents == 1) format = GL_RED; else if (nrComponents == 4) format = GL_RGBA;
        glBindTexture(GL_TEXTURE_2D, textureID); glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data); glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    } else { std::cout << "Texture failed to load at path: " << path << std::endl; }
    stbi_image_free(data); return textureID;
}

Mesh loadModel(const char* path) {
    Assimp::Importer importer; const aiScene* scene = importer.ReadFile(path, aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_CalcTangentSpace | aiProcess_GenSmoothNormals);
    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode || scene->mNumMeshes < 1) { std::cout << "ERROR::ASSIMP::" << importer.GetErrorString() << " for model " << path << std::endl; return {}; }
    aiMesh* mesh = scene->mMeshes[0]; std::vector<float> vertexData;
    for (unsigned int i = 0; i < mesh->mNumVertices; i++) {
        vertexData.push_back(mesh->mVertices[i].x); vertexData.push_back(mesh->mVertices[i].y); vertexData.push_back(mesh->mVertices[i].z);
        if (mesh->HasNormals()) { vertexData.push_back(mesh->mNormals[i].x); vertexData.push_back(mesh->mNormals[i].y); vertexData.push_back(mesh->mNormals[i].z); }
        if (mesh->mTextureCoords[0]) { vertexData.push_back(mesh->mTextureCoords[0][i].x); vertexData.push_back(mesh->mTextureCoords[0][i].y); }
        if (mesh->HasTangentsAndBitangents()) { vertexData.push_back(mesh->mTangents[i].x); vertexData.push_back(mesh->mTangents[i].y); vertexData.push_back(mesh->mTangents[i].z); }
        if (mesh->HasTangentsAndBitangents()) { vertexData.push_back(mesh->mBitangents[i].x); vertexData.push_back(mesh->mBitangents[i].y); vertexData.push_back(mesh->mBitangents[i].z); }
    }
    std::vector<unsigned int> indices;
    for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
        aiFace face = mesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; j++) indices.push_back(face.mIndices[j]);
    }
    Mesh resultMesh; resultMesh.indexCount = indices.size();
    glGenVertexArrays(1, &resultMesh.VAO); glGenBuffers(1, &resultMesh.VBO); glGenBuffers(1, &resultMesh.EBO);
    glBindVertexArray(resultMesh.VAO); glBindBuffer(GL_ARRAY_BUFFER, resultMesh.VBO); glBufferData(GL_ARRAY_BUFFER, vertexData.size() * sizeof(float), &vertexData[0], GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, resultMesh.EBO); glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), &indices[0], GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(3); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(8 * sizeof(float)));
    glEnableVertexAttribArray(4); glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, 14 * sizeof(float), (void*)(11 * sizeof(float)));
    glBindVertexArray(0); return resultMesh;
}