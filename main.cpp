#include <iostream>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>
#include <cmath>
#include <string>

double half_t = 0.04; // half-life for velocity decay
float circlesRadius = 0.005f;
float force_factor = 10.00f; // force factor
int n_circles = 1000;
int seed = 49;
//51 for oscilator
//50 for snakes
float matrix_inverse_amplification = 1.0f; // higher means weaker interactions
// float cri_distance = 0.035f; // critical distance for strong repulsion
const float max_distance_interaction = 0.13f; // beyond this distance, no interaction
const int n_classes = 6;
float delta_t=0.02f;
const int width = 800;
const int height = width;




float cellSize = (2.0f * max_distance_interaction);
int nCells;
// std::vector<std::vector<std::vector<int>>> grid;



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





unsigned int getShaderProgramID(); 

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

        this->window = glfwCreateWindow(width, height, "GLFW Window", nullptr, nullptr);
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
        //in the future make this work with n classes perfectly
    "   if (vClass == 0) {\n"
    "       FragColor = vec4(1.0f, 0.5f, 0.2f, 1.0f); // Orange\n"
    "   } else if (vClass == 1) {\n"
    "       FragColor = vec4(0.2f, 0.6f, 1.0f, 1.0f); // Blue\n"
    "   } else if (vClass == 2) {\n"
    "       FragColor = vec4(0.8f, 0.1f, 0.3f, 1.0f); // Red\n"
    "   } else if (vClass == 3) {\n"
    "       FragColor = vec4(0.2f, 0.8f, 0.3f, 1.0f); // Green\n"
    "   } else if (vClass == 4) {\n"
    "       FragColor = vec4(0.6f, 0.2f, 0.8f, 1.0f); // Purple\n"
    "  } else if (vClass == 5) {\n"
    "       FragColor = vec4(1.0f, 1.0f, 0.2f, 1.0f); // Yellow\n"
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
        velocity = velocity * glm::exp(-glm::log(2.0f) * static_cast<float>(delta_t/half_t)) +acceleration * (float)dt;
        position += velocity * (float)dt;
        //friction
        velocity *= 1.0f;

        //add cyclic boundary conditions
        if (position.x > 1.0f) position.x -= 2.0f;
        if (position.x < -1.0f) position.x += 2.0;
        if (position.y > 1.0f) position.y -= 2.0f;
        if (position.y < -1.0f) position.y += 2.0f;

    }
};

// ADD THE MISSING FUNCTIONS HERE:
float getForceMagnitude(float r, float m) {
    float critic_distance=0.3f;
    if (r < critic_distance) {
        return (r/critic_distance-1)*force_factor; // Very strong repulsive force
    } else if (r < 1) {
        return m * (1-std::abs(2*r-1-critic_distance)/(1-critic_distance))*force_factor; // Linearly decreasing force
    } else {
        return 0.0f; // No force
    }
}

// void circleInteraction(Circle &a, Circle &b, float m1, float m2, float critic_distance, float interaction_distance) {
//     glm::vec2 diff = b.position - a.position;
//     float distance = glm::length(diff);
//     if (distance < interaction_distance && distance > 0.0f) {
//         glm::vec2 direction = glm::normalize(diff);
//         float forceA = getForceMagnitude(distance/interaction_distance, m1, critic_distance);
//         float forceB = getForceMagnitude(distance/interaction_distance, m2, critic_distance);
//         a.acceleration += direction * forceA / a.mass;
//         b.acceleration -= direction * forceB / b.mass; // Equal and opposite force
//     }
// }

glm::vec2 getCyclicDistance(Circle &a, Circle &b) {
    float diff_x = b.position.x - a.position.x;
    float diff_y = b.position.y - a.position.y;
    if (diff_x > 1.0f) diff_x -= 2.0f;
    if (diff_x < -1.0f) diff_x += 2.0f;
    if (diff_y > 1.0f) diff_y -= 2.0f;
    if (diff_y < -1.0f) diff_y += 2.0f;
    return glm::vec2(diff_x, diff_y);
}

// function cyclicDiff(a, b) {
//   let dx = b.x - a.x;
//   let dy = b.y - a.y;
//   if (dx > 1.0) dx -= 2.0;
//   if (dx < -1.0) dx += 2.0;
//   if (dy > 1.0) dy -= 2.0;
//   if (dy < -1.0) dy += 2.0;
//   return createVector(dx, dy);
// }

void circleUpdateForces(std::vector<Circle> &circles, Circle &circle, std::vector<std::vector<std::vector<int>>> &lgrid, glm::vec2 cellPos, float interaction_distance, float interaction_matrix[n_classes][n_classes]) {
    circle.acceleration = glm::vec2(0.0f);
    int cell_x = static_cast<int>(cellPos.x);
    int cell_y = static_cast<int>(cellPos.y);
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int r = (cell_y + dy + nCells) % nCells;
            int c = (cell_x + dx + nCells) % nCells;
            for (int index : lgrid[r][c]){
                Circle &other_circle = circles[index];
                if(&circle != &other_circle) {
                    // glm::vec2 diff = other_circle.position - circle.position;
                    glm::vec2 diff = getCyclicDistance(circle, other_circle);
                    float distance = glm::length(diff);
                    if (distance < interaction_distance && distance > 0.0f) {
                        glm::vec2 direction = glm::normalize(diff);
                        float normalized_distance = distance / interaction_distance;
                        float force = getForceMagnitude(normalized_distance, 
                                                    interaction_matrix[circle.classification][other_circle.classification]);
                        circle.acceleration += direction * force * interaction_distance/ circle.mass;
                    }
                    }
            }

            // for(auto &other_circle : circles) {
            //     if(&circle != &other_circle) {
            //         // glm::vec2 diff = other_circle.position - circle.position;
            //         glm::vec2 diff = getCyclicDistance(circle, other_circle);
            //         float distance = glm::length(diff);
            //         if (distance < interaction_distance && distance > 0.0f) {
            //             glm::vec2 direction = glm::normalize(diff);
            //             float normalized_distance = distance / interaction_distance;
            //             float force = getForceMagnitude(normalized_distance, 
            //                                         interaction_matrix[circle.classification][other_circle.classification]);
            //             circle.acceleration += direction * force * interaction_distance/ circle.mass;
            //         }
            //     }
            // }
        }
    }
}

void setupBuffers(unsigned int &VBO, unsigned int &VAO, unsigned int &instanceVBO, std::vector<float> &vertices, std::vector<Circle> &circles) {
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





void assignCell(int index, glm::vec2 position, std::vector<std::vector<std::vector<int>>> &lgrid) {
    int cell_x = static_cast<int>(std::floor((position.x + 1.0f) / cellSize)) % nCells;
    int cell_y = static_cast<int>(std::floor((position.y + 1.0f) / cellSize)) % nCells;
    // int cell_x = static_cast<int>(std::floor((position.x + 1.0f) / cellSize));
    // int cell_y = static_cast<int>(std::floor((position.y + 1.0f) / cellSize));
    lgrid[cell_y][cell_x].push_back(index);
}


glm::vec2 getGridPosition(glm::vec2 position){
    int cell_x = static_cast<int>(std::floor((position.x + 1.0f) / cellSize));
    int cell_y = static_cast<int>(std::floor((position.y + 1.0f) / cellSize));
    return glm::vec2(cell_x, cell_y);
}

int main() {
    Engine engine;
    glfwSwapInterval(0);
    // glViewport(0, 0, 1000, 800);

    std::cout << "OpenGL Version: " << glGetString(GL_VERSION) << std::endl;
    std::cout << "Shader Program ID: " << engine.program_ID << std::endl;

    // Create circles
    srand(seed);
    std::vector<Circle> circles;

    
    nCells = static_cast<int>(ceil(2.0f / cellSize));

    std::vector<std::vector<std::vector<int>>> grid(
        nCells, 
        std::vector<std::vector<int>>(nCells)
    );

    for(int i = 0; i < n_circles; i++) {
        float radius = circlesRadius; // Smaller radius
        glm::vec2 position = glm::vec2(
            static_cast<float>(rand() % 200 - 100) / 100.0f, 
            static_cast<float>(rand() % 200 - 100) / 100.0f
        );
        glm::vec2 velocity = glm::vec2(0.0f, 0.0f);
        int classification = rand() % 6; // Random classification between 0 and 3
        // if (classification < 25) classification = 0;
        // else if (classification < 50) classification = 1;
        // else if (classification < 75) classification = 2;
        // else classification = 3;
        circles.emplace_back(radius, position, velocity, classification);
    }

    //matrix of interactions

    float interaction_matrix[n_classes][n_classes]; // 4 classes
    for(int i = 0; i < n_classes; i++) {
        for(int j = 0; j < n_classes; j++) {
            interaction_matrix[i][j] = (( rand() % 20)/10.0f - 1.0f)/matrix_inverse_amplification; // Random values between -1 and 1
            std::cout << interaction_matrix[i][j] << " ";
        }
        std::cout << std::endl;
    }

    // Create circle geometry (unit circle)
    std::vector<float> circleVertices = createCircleVertices(50);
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

        //glClearColor(0.9f, 0.8f, 0.7f, 0.2f);
        glClearColor(0.1f, 0.1f, 0.1f, 0.2f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Update physics
        // for(auto &circle : circles) {
        //     circle.acceleration = glm::vec2(0.0f, 0.0f); // Reset acceleration
            
        //     // Handle collisions with borders
        //     // if(circle.position.x + circle.radius > 1.0f || circle.position.x - circle.radius < -1.0f) {
        //     //     circle.velocity.x = -circle.velocity.x;
        //     // }
        //     // if(circle.position.y + circle.radius > 1.0f || circle.position.y - circle.radius < -1.0f) {
        //     //     circle.velocity.y = -circle.velocity.y;
        //     // }

        //     // Circle interactions
        //     // for(auto &other_circle : circles) {
        //     //     if(&circle != &other_circle) {
        //     //         circleInteraction(circle, other_circle, 
        //     //             interaction_matrix[circle.classification][other_circle.classification], 
        //     //             interaction_matrix[other_circle.classification][circle.classification],
        //     //             0.07f,
        //     //             0.2f);
        //     //     }
        //     // }

        //     // glm::vec2 gridPos = getGridPosition(circle.position);


        //     circleUpdateForces(circles, circle,grid, getGridPosition(circle.position) , max_distance_interaction, interaction_matrix);

        //     circle.update(delta_t);
        // }
        for (int i = 0; i < circles.size(); i++) {
        assignCell(i, circles[i].position, grid);
    }

        for(int i=0; i<circles.size(); i++){
            circles[i].acceleration = glm::vec2(0.0f);
            circleUpdateForces(circles, circles[i],grid, getGridPosition(circles[i].position) , max_distance_interaction, interaction_matrix);
            circles[i].update(delta_t);
            // assignCell(i, circles[i].position, grid);
        }

        for(int i=0; i<grid.size(); i++){
            for(int j=0; j<grid[i].size(); j++){
                grid[i][j].clear();
            }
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