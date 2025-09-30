#include <iostream>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <cmath>

double half_t = 0.2; // half-life for velocity decay


// Simple struct to hold instance data for GPU
struct InstanceData {
    glm::vec2 position;
    float radius;
    int classification;
};

// Remove the radius parameter since we're creating a unit circle
std::vector<float> createCircleVertices(int numSegments) {
    std::vector<float> vertices;
    
    // Center vertex
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    vertices.push_back(0.0f);
    
    // Perimeter vertices (unit circle)
    for (int i = 0; i <= numSegments; ++i) {
        float theta = 2.0f * 3.1415926f * i / numSegments;
        float x = cosf(theta);
        float y = sinf(theta);
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(0.0f);
    }
    
    return vertices;
}

unsigned int getShaderProgramID(); // forward declaration

struct Engine {
    GLFWwindow* window;
    unsigned int program_ID;
    unsigned int VBO, VAO, instanceVBO;
    
    Engine() {
        if (!glfwInit()) {
            std::cerr << "Failed to initialize GLFW" << std::endl;
            exit(-1);
        }

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

        this->window = glfwCreateWindow(1000, 800, "GLFW Window", nullptr, nullptr);
        if (!window) {
            std::cerr << "Failed to create GLFW window" << std::endl;
            glfwTerminate();
            exit(-1);
        }

        glfwMakeContextCurrent(window);

        if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
            std::cerr << "Failed to initialize GLAD" << std::endl;
            exit(-1);
        }

        program_ID = getShaderProgramID();
    }
};

unsigned int getShaderProgramID() {
    const char* vertexShaderSource = "#version 330 core\n"
        "layout (location = 0) in vec3 aPos;\n"
        "layout (location = 1) in vec2 instancePos;\n"
        "layout (location = 2) in float instanceRadius;\n"
        "layout (location = 3) in int instanceClass;\n"
        "flat out int vClass;\n"
        "void main()\n"
        "{\n"
        "   vec3 scaledPos = aPos * instanceRadius;\n"
        "   gl_Position = vec4(scaledPos.x + instancePos.x, scaledPos.y + instancePos.y, scaledPos.z, 1.0);\n"
        "   vClass = instanceClass;\n"
        "}\0";

    const char* fragmentShaderSource = "#version 330 core\n"
        "flat in int vClass;\n"
        "out vec4 FragColor;\n"
        "void main()\n"
        "{\n"
    "   if (vClass == 0) {\n"
    "       FragColor = vec4(1.0f, 0.5f, 0.2f, 1.0f); // Orange\n"
    "   } else if (vClass == 1) {\n"
    "       FragColor = vec4(0.2f, 0.6f, 1.0f, 1.0f); // Blue\n"
    "   } else if (vClass == 2) {\n"
    "       FragColor = vec4(0.8f, 0.1f, 0.3f, 1.0f); // Red\n"
    "   } else if (vClass == 3) {\n"
    "       FragColor = vec4(0.2f, 0.8f, 0.3f, 1.0f); // Green\n"
    "   } else {\n"
    "       FragColor = vec4(0.9f, 0.9f, 0.9f, 1.0f); // White (default)\n"
    "   }\n"
        "}\n\0";

    // Compile vertex shader
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    
    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    // Compile fragment shader
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    
    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    // Link shader program
    unsigned int program_ID = glCreateProgram();
    glAttachShader(program_ID, vertexShader);
    glAttachShader(program_ID, fragmentShader);
    glLinkProgram(program_ID);
    
    glGetProgramiv(program_ID, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(program_ID, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }
    
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    
    return program_ID;
}

struct Circle {
    float radius;
    glm::vec2 position;
    glm::vec2 velocity;
    glm::vec2 acceleration;
    float mass = 1.0f;
    int classification;

    Circle(float r, glm::vec2 pos, glm::vec2 vel, int classification=0) : radius(r), position(pos), velocity(vel), classification(classification) {
        acceleration = glm::vec2(0.0f);
    }

    void update(double dt) {
        velocity = velocity * glm::exp(-glm::log(2.0f) * static_cast<float>(dt/half_t)) +acceleration * (float)dt;
        position += velocity * (float)dt;
        //friction
        velocity *= 0.9f;
    }
};

// ADD THE MISSING FUNCTIONS HERE:
float getForceMagnitude(glm::vec2 &diff, float m, float critic_distance, float interaction_distance) {
    float distance = glm::length(diff);
    if (distance < critic_distance) {
        return 3*(distance - critic_distance); // Very strong repulsive force
    } else if (distance < critic_distance + (interaction_distance - critic_distance) / 2) {
        return m * distance - m * m; // Linearly decreasing force
    } else if (distance < interaction_distance) {
        return -m * distance + m * m; // Linearly increasing attractive force
    } else {
        return 0.0f; // No force
    }
}

void circleInteraction(Circle &a, Circle &b, float m1, float m2, float critic_distance, float interaction_distance) {
    glm::vec2 diff = b.position - a.position;
    float distance = glm::length(diff);
    if (distance < interaction_distance && distance > 0.0f) {
        glm::vec2 direction = glm::normalize(diff);
        float forceA = getForceMagnitude(diff, m1, critic_distance, interaction_distance);
        float forceB = getForceMagnitude(diff, m2, critic_distance, interaction_distance);
        a.acceleration += direction * forceA / a.mass;
        b.acceleration -= direction * forceB / b.mass; // Equal and opposite force
    }
}

void setupBuffers(unsigned int &VBO, unsigned int &VAO, unsigned int &instanceVBO, 
                  std::vector<float> &vertices, std::vector<Circle> &circles) {
    // Create instance data
    std::vector<InstanceData> instanceData;
    for (const auto& circle : circles) {
        instanceData.push_back({circle.position, circle.radius, circle.classification});
    }

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &instanceVBO);
    
    glBindVertexArray(VAO);

    // Setup circle vertices VBO
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
    
    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Setup instance VBO
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, instanceData.size() * sizeof(InstanceData), instanceData.data(), GL_DYNAMIC_DRAW);

    // Instance position attribute
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(InstanceData), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribDivisor(1, 1); // This means this attribute advances once per instance

    // Instance radius attribute  
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(InstanceData), (void*)offsetof(InstanceData, radius));
    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1); // This means this attribute advances once per instance

    // Instance classification attribute
    glVertexAttribIPointer(3, 1, GL_INT, sizeof(InstanceData), (void*)offsetof(InstanceData, classification));
    glEnableVertexAttribArray(3);
    glVertexAttribDivisor(3, 1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void updateInstanceBuffer(unsigned int instanceVBO, const std::vector<Circle> &circles) {
    std::vector<InstanceData> instanceData;
    for (const auto& circle : circles) {
        instanceData.push_back({circle.position, circle.radius, circle.classification});
    }
    
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, instanceData.size() * sizeof(InstanceData), instanceData.data(), GL_DYNAMIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

int main() {
    Engine engine;
    glfwSwapInterval(0);
    glViewport(0, 0, 1000, 800);

    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "Shader Program ID: " << engine.program_ID << std::endl;

    // Create circles
    srand(80);
    std::vector<Circle> circles;
    int n_circles = 1000;

    for(int i = 0; i < n_circles; i++) {
        float radius = 0.005f; // Smaller radius
        glm::vec2 position = glm::vec2(
            static_cast<float>(rand() % 200 - 100) / 100.0f, 
            static_cast<float>(rand() % 200 - 100) / 100.0f
        );
        glm::vec2 velocity = glm::vec2(0.0f, 0.0f);
        int classification = rand() % 100; // Random classification between 0 and 3
        if (classification < 60) classification = 0;
        else if (classification < 70) classification = 1;
        else if (classification < 75) classification = 2;
        else classification = 3;
        circles.emplace_back(radius, position, velocity, classification);
    }

    //matrix of interactions

    float interaction_matrix[4][4]; // 4 classes
    for(int i = 0; i < 4; i++) {
        for(int j = 0; j < 4; j++) {
            interaction_matrix[i][j] = (( rand() % 10)/10.0f - 1)/4.0f; // Random values between -1 and 1
            std::cout << interaction_matrix[i][j] << " ";
        }
        std::cout << std::endl;
    }

    // Create circle geometry (unit circle)
    std::vector<float> circleVertices = createCircleVertices(30);
    std::cout << "Number of vertices: " << circleVertices.size() / 3 << std::endl;
    std::cout << "Number of circles: " << circles.size() << std::endl;

    // Setup buffers
    setupBuffers(engine.VBO, engine.VAO, engine.instanceVBO, circleVertices, circles);

    double deltatime = 0.0f;
    double lastFrame = 0.0f;

    while(!glfwWindowShouldClose(engine.window)) {
        double currentFrame = glfwGetTime();
        deltatime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        glClearColor(0.01f, 0.01f, 0.01f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Update physics
        for(auto &circle : circles) {
            circle.acceleration = glm::vec2(0.0f, 0.0f); // Reset acceleration
            
            // Handle collisions with borders
            if(circle.position.x + circle.radius > 1.0f || circle.position.x - circle.radius < -1.0f) {
                circle.velocity.x = -circle.velocity.x;
            }
            if(circle.position.y + circle.radius > 1.0f || circle.position.y - circle.radius < -1.0f) {
                circle.velocity.y = -circle.velocity.y;
            }

            // Circle interactions
            for(auto &other_circle : circles) {
                if(&circle != &other_circle) {
                    circleInteraction(circle, other_circle, 
                        interaction_matrix[circle.classification][other_circle.classification], 
                        interaction_matrix[other_circle.classification][circle.classification],
                        0.07f,
                        0.2f);
                }
            }

            circle.update(deltatime);
        }

        // Update instance data on GPU
        updateInstanceBuffer(engine.instanceVBO, circles);

        // Render
        glUseProgram(engine.program_ID);
        glBindVertexArray(engine.VAO);
        glDrawArraysInstanced(GL_TRIANGLE_FAN, 0, (GLsizei)circleVertices.size() / 3, (GLsizei)circles.size());

        // Check for OpenGL errors
        GLenum err;
        while ((err = glGetError()) != GL_NO_ERROR) {
            std::cerr << "OpenGL error: " << err << std::endl;
        }

        glfwSwapBuffers(engine.window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &engine.VAO);
    glDeleteBuffers(1, &engine.VBO);
    glDeleteBuffers(1, &engine.instanceVBO);
    glDeleteProgram(engine.program_ID);
    
    glfwDestroyWindow(engine.window);
    glfwTerminate();
    return 0;
}