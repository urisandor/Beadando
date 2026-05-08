#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <vector>
#include <cmath>
#include <cstdlib>

const float PI = 3.14159265359f;

// --- SHADEREK ---

// 1. Kocka (es Diffuz feny) Shaderek
const char* cubeVertSource = R"glsl(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
out vec3 FragPos;
out vec3 Normal;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main() {
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;  
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)glsl";

const char* cubeFragSource = R"glsl(
#version 330 core
out vec4 FragColor;
in vec3 FragPos;
in vec3 Normal;
uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 objectColor;
uniform bool lightEnabled;
void main() {
    if(lightEnabled) {
        // AMBIENT: Egy nagyon pici alapfeny, hogy terbelibb legyen
        vec3 ambient = 0.2 * lightColor;
        
        // DIFFUSE: Az iranyitott feny
        vec3 norm = normalize(Normal);
        vec3 lightDir = normalize(lightPos - FragPos);
        float diff = max(dot(norm, lightDir), 0.0);
        vec3 diffuse = diff * lightColor;
        
        // A ketto osszege
        vec3 result = (ambient + diffuse) * objectColor;
        FragColor = vec4(result, 1.0);
    } else {
        // Ha lekapcsolod az 'L' gombbal, feher lesz
        FragColor = vec4(objectColor, 1.0);
    }
}
)glsl";

// 2. Nap (Gomb + Textura) Shaderek
const char* sunVertSource = R"glsl(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoords;
out vec2 TexCoords;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
void main() {
    TexCoords = aTexCoords;
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)glsl";

const char* sunFragSource = R"glsl(
#version 330 core
out vec4 FragColor;
in vec2 TexCoords;
uniform sampler2D sunTexture;
uniform vec3 lightColor;
void main() {
    // Kombinaljuk az anyag szinet a texturaval
    vec4 texColor = texture(sunTexture, TexCoords);
    FragColor = vec4(lightColor, 1.0) * texColor;
}
)glsl";

// --- SEGEDFUGGVENYEK ---

unsigned int compileShader(const char* vCode, const char* fCode) {
    unsigned int v = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(v, 1, &vCode, NULL); glCompileShader(v);
    unsigned int f = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(f, 1, &fCode, NULL); glCompileShader(f);
    unsigned int p = glCreateProgram();
    glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p);
    glDeleteShader(v); glDeleteShader(f);
    return p;
}

// General egy gombot a Naphoz
void createSphere(float radius, int sectorCount, int stackCount, std::vector<float>& vertices) {
    for (int i = 0; i <= stackCount; ++i) {
        float stackAngle = PI / 2 - i * PI / stackCount;
        float xy = radius * cosf(stackAngle);
        float z = radius * sinf(stackAngle);
        for (int j = 0; j <= sectorCount; ++j) {
            float sectorAngle = j * 2 * PI / sectorCount;
            float x = xy * cosf(sectorAngle);
            float y = xy * sinf(sectorAngle);
            vertices.push_back(x); vertices.push_back(y); vertices.push_back(z);
            vertices.push_back((float)j / sectorCount); // U
            vertices.push_back((float)i / stackCount);  // V
        }
    }
}

// Memoriabol generalt "letoltott" Nap textura helyett
unsigned int createSunTexture() {
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    constexpr int width = 32;
    constexpr int height = 32;
    std::vector<unsigned char> data(width * height * 3);

    for (int i = 0; i < width * height; i++) {
        data[i * 3] = 255;                          
        data[i * 3 + 1] = 220 + (rand() % 20);          
        data[i * 3 + 2] = 100 + (rand() % 15);
    }

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return textureID;
}

// --- FOPROGRAM ---

int main() {
    if (!glfwInit()) return -1;
    GLFWwindow* window = glfwCreateWindow(800, 800, "3. Beadando - Kockak es Feny - Uri Mark Sandor", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    if (glewInit() != GLEW_OK) return -1;

    // Z-BUFFER (Melysegteszt) BEKAPCSOLASA (Kotelezo a helyes kirajzolashoz)
    glEnable(GL_DEPTH_TEST);

    unsigned int cubeProgram = compileShader(cubeVertSource, cubeFragSource);
    unsigned int sunProgram = compileShader(sunVertSource, sunFragSource);

    // 1 egysegoldalu kocka csucsai (pozicio + normalvektor)
    float cubeVertices[] = {
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,   0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,   0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,  -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,

        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,   0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,   0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,  -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,

        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,  -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,  -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,

         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,   0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,   0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,   0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,   0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,   0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,  -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,

        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,   0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,   0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,  -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f
    };

    unsigned int cubeVAO, cubeVBO;
    glGenVertexArrays(1, &cubeVAO); glGenBuffers(1, &cubeVBO);
    glBindVertexArray(cubeVAO); glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), cubeVertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);

    std::vector<float> sphereVertices;
    createSphere(0.25f, 36, 18, sphereVertices); // d = 0.5 -> radius = 0.25
    unsigned int sphereVAO, sphereVBO;
    glGenVertexArrays(1, &sphereVAO); glGenBuffers(1, &sphereVBO);
    glBindVertexArray(sphereVAO); glBindBuffer(GL_ARRAY_BUFFER, sphereVBO);
    glBufferData(GL_ARRAY_BUFFER, sphereVertices.size() * sizeof(float), sphereVertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float))); glEnableVertexAttribArray(1);

    unsigned int sunTex = createSunTexture();

    // Kamera parameterek
    float r = 8.0f; // 8 <= r <= 10
    float camAngle = 0.0f;
    float camZ = 0.0f;

    // Feny allapota
    bool lightEnabled = true;
    bool lKeyPressed = false;

    // Fo ciklus
    while (!glfwWindowShouldClose(window)) {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) glfwSetWindowShouldClose(window, true);

        // Kamera mozgasa billentyukkel (Hengerfeluleten)
        if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) camAngle -= 0.005f;  
        if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) camAngle += 0.005f; 
        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) camZ += 0.01f;         
        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) camZ -= 0.01f;       

        // Feny ki/be kapcsolasa (L betuvel)
        if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS) {
            if (!lKeyPressed) { lightEnabled = !lightEnabled; lKeyPressed = true; }
        }
        else { lKeyPressed = false; }

        glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // Z-Buffer torlese is!

        // Kamera beallitasa
        float camX = r * cos(camAngle);
        float camY = r * sin(camAngle);
        glm::vec3 cameraPos = glm::vec3(camX, camY, camZ);
        glm::vec3 cameraTarget = glm::vec3(0.0f, 0.0f, 0.0f);
        glm::vec3 upVector = glm::vec3(0.0f, 0.0f, 1.0f); // UP = (0,0,1)

        glm::mat4 view = glm::lookAt(cameraPos, cameraTarget, upVector);
        glm::mat4 projection = glm::perspective(glm::radians(55.0f), 800.0f / 800.0f, 0.1f, 100.0f); // Perspective 55 fok

        // Fenyforras mozgasa a Z tengely korul z=0 sikon
        float lightAngle = (float)glfwGetTime();
        glm::vec3 lightPos = glm::vec3((2 * r) * cos(lightAngle), (2 * r) * sin(lightAngle), 0.0f);
        glm::vec3 lightColor = glm::vec3(1.0f, 0.5f, 0.0f); // Feherol eltero diffuz szin (Narancssarga)

        // --- 1. KOCKAK KIRAJZOLASA ---
        glUseProgram(cubeProgram);
        glUniformMatrix4fv(glGetUniformLocation(cubeProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(cubeProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniform3fv(glGetUniformLocation(cubeProgram, "lightPos"), 1, glm::value_ptr(lightPos));
        glUniform3fv(glGetUniformLocation(cubeProgram, "lightColor"), 1, glm::value_ptr(lightColor));
        glUniform3f(glGetUniformLocation(cubeProgram, "objectColor"), 1.0f, 1.0f, 1.0f); // Kockak szine: Feher
        glUniform1i(glGetUniformLocation(cubeProgram, "lightEnabled"), lightEnabled);

        glBindVertexArray(cubeVAO);

        // Kozepso kocka (origo)
        glm::mat4 model = glm::mat4(1.0f);
        glUniformMatrix4fv(glGetUniformLocation(cubeProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // Felso kocka (+2 Z) - Hogy pont 1 kockanyi hely maradjon koztuk
        model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 2.0f));
        glUniformMatrix4fv(glGetUniformLocation(cubeProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // Also kocka (-2 Z)
        model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -2.0f));
        glUniformMatrix4fv(glGetUniformLocation(cubeProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
        glDrawArrays(GL_TRIANGLES, 0, 36);

        // --- 2. FENYFORRAS (NAP) KIRAJZOLASA ---
        glUseProgram(sunProgram);
        glUniformMatrix4fv(glGetUniformLocation(sunProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(sunProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        glUniform3fv(glGetUniformLocation(sunProgram, "lightColor"), 1, glm::value_ptr(lightColor));

        model = glm::translate(glm::mat4(1.0f), lightPos);
        glUniformMatrix4fv(glGetUniformLocation(sunProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

        glBindTexture(GL_TEXTURE_2D, sunTex);
        glBindVertexArray(sphereVAO);

        // FINOMHANGOLAS: Vastagabb pontok a tomorebb Napert!
        glPointSize(4.0f);

        int pointsCount = sphereVertices.size() / 5;
        glDrawArrays(GL_POINTS, 0, pointsCount);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
