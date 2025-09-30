#include <iostream>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vector>

//functions that returns an array
unsigned int getShaderProgramID(); // forward declaration


std::vector<float> createCircleVertices(float radius, int numSegments) {
    std::vector<float> vertices;

    for (int i = 0; i <= numSegments*2; ++i) {
        float theta = 2.0f * 3.1415926f * float(i) / float(numSegments); // Angle
        float x = radius * cosf(theta); // X coordinate
        float y = radius * sinf(theta); // Y coordinate
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(0.0f); // Z coordinate
        
        //Go back to center
        vertices.push_back(0.0f);
        vertices.push_back(0.0f);
        vertices.push_back(0.0f); // Z coordinate

        //Next point on the circle
        theta = 2.0f * 3.1415926f * float(i + 1) / float(numSegments); // Angle
        x = radius * cosf(theta); // X coordinate
        y = radius * sinf(theta); // Y coordinate
        
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(0.0f); // Z coordinate
    }
    return vertices;
}

struct Engine{

    GLFWwindow* window;
    unsigned int program_ID;
    unsigned int VBO, VAO, instanceVBO;
    
    Engine(){
    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        exit(-1);
    }

    //Le dice a GLFW qué version de OPENGL usar
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);


    //Crear una ventana con el tamaño especificado
    this->window = glfwCreateWindow(1000, 800, "GLFW Window", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
    }

    glfwMakeContextCurrent(window);

    // Initialize GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
    }

    program_ID = getShaderProgramID();
}
};

unsigned int getShaderProgramID(){

    const char* vertexShaderSource = "#version 330 core\n"
        "layout (location = 0) in vec3 aPos;\n"
        "layout (location = 1) in vec2 instancePos;\n"
        "layout (location = 2) in float instanceRadius;\n"
        "void main()\n"
        "{\n"
        "   vec3 scalePos = aPos * instanceRadius;\n"
        "   vec3 finalPos = scalePos + vec3(instancePos, 0.0);\n"
        "   gl_Position = vec4(finalPos, 1.0);\n"
        "}\0";

    unsigned int vertexShader;
    vertexShader = glCreateShader(GL_VERTEX_SHADER);

    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    

    const char* fragmentShaderSource = "#version 330 core\n"
        "out vec4 FragColor;\n"
        "void main()\n"
        "{\n"
        "   FragColor = vec4(1.0f, 0.5f, 0.2f, 1.0f);\n"
        "}\n\0";

    unsigned int fragmentShader;
    fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

     glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
    }

    unsigned int program_ID = glCreateProgram();
    glAttachShader(program_ID, vertexShader);
    glAttachShader(program_ID, fragmentShader);
    glLinkProgram(program_ID);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    glGetProgramiv(program_ID, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(program_ID, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
    }
    return program_ID;
};

struct Circle
{
    float radius;
    glm::vec2 position;
    glm::vec2 velocity;
    glm::vec2 acceleration;
    float mass; //define later
    int classification; //define later

    Circle(float r, glm::vec2 pos, glm::vec2 vel) : radius(r), position(pos), velocity(vel) {
    }

    void update(double dt) {
        velocity += acceleration * (float)dt ;
        position += velocity*(float)dt ;
    }
};

float getForceMagnitude(glm::vec2 &diff, float m, float critic_distance, float interaction_distance){
    float distance = glm::length(diff);
    if (distance < critic_distance) {
        return distance-critic_distance; // Very strong repulsive force
    } else if (distance < critic_distance+(interaction_distance-critic_distance)/2) {
        return m*distance-m*m; // Linearly decreasing force
    } else if (distance < interaction_distance) {
        return -m*distance+m*m; // Linearly increasing attractive force
    } else {
        return 0.0f; // No force
    }
}

void circleInteraction(Circle &a, Circle &b, float m1, float m2, float critic_distance, float interaction_distance){
    glm::vec2 diff = b.position - a.position;
    float distance = glm::length(diff);
    if (distance < interaction_distance && distance > 0.0f) {
        glm::vec2 direction = glm::normalize(diff);
        a.acceleration += direction*getForceMagnitude(diff, m1, critic_distance, interaction_distance) / a.mass;
        b.acceleration += direction*getForceMagnitude(diff, m2, critic_distance, interaction_distance) / b.mass; // Equal and opposite force
    }
}
void set_VBO_VAO(unsigned int &VBO, unsigned int &VAO, unsigned int &instanceVBO, std::vector<float> &vertices, std::vector<Circle> circles){


    //Genera el id del VAO
    glGenVertexArrays(1, &VAO);
    
    //Genera el id del VBO
    glGenBuffers(1, &VBO);

    //Une el vertex array object al id VAO
    glBindVertexArray(VAO);


    //Une lo que se encuentra en el id VBO al tipo de buffer que se le indica
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    //Vertex Shader
    
    glBufferData(GL_ARRAY_BUFFER, circles.size()*sizeof(Circle), vertices.data(), GL_STATIC_DRAW);


    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

    glEnableVertexAttribArray(0);

    glGenBuffers(1, &instanceVBO);
    glBindBuffer(GL_ARRAY_BUFFER, instanceVBO);
    glBufferData(GL_ARRAY_BUFFER, circles.size() * sizeof(Circle), circles.data(), GL_DYNAMIC_DRAW);

    // position attribute
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Circle), (void*)offsetof(Circle, position));
    glEnableVertexAttribArray(1);
    glVertexAttribDivisor(1, 1); // advance per instance

    // radius attribute
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(Circle), (void*)(offsetof(Circle, radius)));
    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1);

    glBindVertexArray(0);

}




int main() {
    Engine engine;
    glfwSwapInterval(1);  // Enable V-Sync

    srand(58);

    std::cout << "Shader Program ID: " << engine.program_ID << std::endl;
    
    std::vector<Circle> circles;

    std::vector<float> circleVertices = createCircleVertices(1.0f, 50);

    int n_circles = 100;

    for(int i=0; i<n_circles; i++){
        float radius = 0.005f; // Radio entre 0.1 y 0.3
        glm::vec2 position = glm::vec2(static_cast<float>(rand() % 200 - 100) / 100.0f, static_cast<float>(rand() % 200 - 100) / 100.0f); // Posición aleatoria
        //glm::vec2 velocity = glm::vec2(static_cast<float>(rand() % 20 - 10) / 100.0f, static_cast<float>(rand() % 20 - 10) / 100.0f); // Velocidad aleatoria
        glm::vec2 velocity = glm::vec2(0.0f, 0.0f);
        circles.emplace_back(radius, position, velocity);
        }

    // int numSegments = 50; // Número de segmentos para aproximar el círculo
    // float radius = 0.5f; // Radio del círculo

    // std::vector<float> vertices = createCircleVertices(radius, numSegments)



    for (auto &circle : circles){
        std::cout << "Circle radius: " << circle.radius << " Position: (" << circle.position.x << ", " << circle.position.y << ") Velocity: (" << circle.velocity.x << ", " << circle.velocity.y << ")" << std::endl;
    }
    //prints the vertices from a certain offset

    set_VBO_VAO(engine.VBO, engine.VAO, engine.instanceVBO, circleVertices, circles);

    glUseProgram(engine.program_ID);

    double deltatime = 0.0f;
    double lastFrame = 0.0f;

    while(!glfwWindowShouldClose(engine.window)) {
        // // Clear the screen
        // glClear(GL_COLOR_BUFFER_BIT);

        double currentFrame = glfwGetTime();
        deltatime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        glClearColor(0.01f, 0.01f, 0.01f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);


        // glUseProgram(engine.program_ID);
        // glBindVertexArray(engine.VAO);
        // glDrawArrays(GL_TRIANGLES, 0, 50*3);


        for(auto &circle : circles){
            circle.update(deltatime);

            //Manejo de colisiones con los bordes
            if(circle.position.x + circle.radius > 1.0f || circle.position.x - circle.radius < -1.0f){
                circle.velocity.x = -circle.velocity.x;
            }
            if(circle.position.y + circle.radius > 1.0f || circle.position.y - circle.radius < -1.0f){
                circle.velocity.y = -circle.velocity.y;
            }

            circle.acceleration = glm::vec2(0.0f, 0.0f); // Reset acceleration
            //Makes the interaction between circles
            for(auto &other_circle : circles){
                if(&circle != &other_circle){
                    circleInteraction(circle, other_circle, 2.0f, 2.0f, 2.0f, 5.0f);
                }
            }

            //Dibujar el círculo
            
        
            // std::cout<< circle.position.x << " " << circle.position.y << std::endl;

            // glm::mat4 transform = glm::mat4(1.0f);
            // transform = glm::translate(transform, glm::vec3(circle.position.x, circle.position.y, 0.0f));
            // unsigned int transformLoc = glGetUniformLocation(engine.program_ID, "transform");
            // glUniformMatrix4fv(transformLoc, 1, GL_FALSE, &transform[0][0]);

                   }

         glBindVertexArray(engine.VAO);
        glBindBuffer(GL_ARRAY_BUFFER, engine.instanceVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, circles.size() * sizeof(Circle), circles.data());

        glDrawArraysInstanced(GL_TRIANGLES,0 , (GLsizei)circleVertices.size() / 3, (GLsizei)circles.size());

        // // Swap buffers and poll events
        // glfwSwapBuffers(window);
        glfwSwapBuffers(engine.window);
        glfwPollEvents();
    }

    glfwDestroyWindow(engine.window);
    glfwTerminate();
    return 0;
}