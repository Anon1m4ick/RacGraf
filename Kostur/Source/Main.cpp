#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <vector>
#include <cmath> 
#include <algorithm>

#include "../Header/Util.h"



// Main fajl funkcija sa osnovnim komponentama OpenGL programa

// Projekat je dozvoljeno pisati počevši od ovog kostura
// Toplo se preporučuje razdvajanje koda po fajlovima (i eventualno potfolderima) !!!
// Srećan rad!

bool klimaOn = false;
float waterLevel = 0.0f;

float klimaX = 0.0f;
float klimaY = 0.6f;
float klimaW = 0.9f;
float klimaH = 0.25f;

float lampOffsetX = klimaW / 2.0f - 0.05f;
float lampOffsetY = -klimaH / 2.0f + 0.05f;
float lampR = 0.04f;

float flapHeight = 0.0f;
float flapMH = 0.1f;
float flapSpeed = 0.0015f;

float waterH = 0.0f;
float waterSpeed = 0.00005f;

int targetTemp = 24;
float currentTemp = 31.0f;
float tempSpeed = 0.0005f;

float screenY = 0.63f;
float screenW = 0.18f;
float screenH = 0.085f;
float screen1X = -0.28f;
float screen2X = 0.00f;
float screen3X = 0.28f;

GLFWcursor* cursorOff = nullptr;

unsigned int VAO, VBO;
unsigned int tankVAO, tankVBO;
unsigned int lampVAO, lampVBO;
unsigned int waterVAO, waterVBO;

unsigned int fireTex, snowTex, okTex;
unsigned int texShader;
unsigned int nameTex;


void preprocessTexture(unsigned& texture, const char* filepath) {
    texture = loadImageToTexture(filepath); // Učitavanje teksture
    if (texture == 0) {
        std::cout << "незагрузилась текстура: " << filepath << std::endl;
    }
    glBindTexture(GL_TEXTURE_2D, texture); // Vezujemo se za teksturu kako bismo je podesili

    // Generisanje mipmapa - predefinisani različiti formati za lakše skaliranje po potrebi (npr. da postoji 32 x 32 verzija slike, ali i 16 x 16, 256 x 256...)
    glGenerateMipmap(GL_TEXTURE_2D);

    // Podešavanje strategija za wrap-ovanje - šta da radi kada se dimenzije teksture i poligona ne poklapaju
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); // S - tekseli po x-osi
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT); // T - tekseli po y-osi

    // Podešavanje algoritma za smanjivanje i povećavanje rezolucije: nearest - bira najbliži piksel, linear - usrednjava okolne piksele
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
}

void initRectangle()
{
    float vertices[] = {
        // pos      // tex
        -0.5f,-0.5f, 0.0f,0.0f,
         0.5f,-0.5f, 1.0f,0.0f,
         0.5f, 0.5f, 1.0f,1.0f,

         0.5f, 0.5f, 1.0f,1.0f,
        -0.5f, 0.5f, 0.0f,1.0f,
        -0.5f,-0.5f, 0.0f,0.0f
    };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // aPos
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // aTex
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float),
        (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

void initLamp()
{
    const int segments = 60;
    float vertices[segments * 2];

    for (int i = 0; i < segments; i++)
    {
        float angle = 2.0f * 3.1415926f * i / segments;
        vertices[i * 2] = cos(angle);
        vertices[i * 2 + 1] = sin(angle);
    }

    glGenVertexArrays(1, &lampVAO);
    glGenBuffers(1, &lampVBO);

    glBindVertexArray(lampVAO);
    glBindBuffer(GL_ARRAY_BUFFER, lampVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

void initTank()
{
    float tankVertices[] = {
        -0.4f, -0.4f,
         0.4f, -0.4f,
         0.25f, -0.75f,
        -0.25f, -0.75f
    };

    glGenVertexArrays(1, &tankVAO);
    glGenBuffers(1, &tankVBO);

    glBindVertexArray(tankVAO);
    glBindBuffer(GL_ARRAY_BUFFER, tankVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(tankVertices), tankVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

void drawTexture(unsigned int shader, unsigned int texture,
    float x, float y, float w, float h)
{
    glUseProgram(shader);

    glUniform2f(glGetUniformLocation(shader, "uOffset"), x, y);
    glUniform2f(glGetUniformLocation(shader, "uScale"), w, h);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(glGetUniformLocation(shader, "uTexture"), 0);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

void drawStatusIcon()
{
    if (!klimaOn) return;

    if (targetTemp > currentTemp)
        drawTexture(texShader, fireTex, screen3X, screenY, screenW * 0.8f, screenH * 0.8f);
    else if (targetTemp < currentTemp)
        drawTexture(texShader, snowTex, screen3X, screenY, screenW * 0.8f, screenH * 0.8f);
    else
        drawTexture(texShader, okTex, screen3X, screenY, screenW * 0.8f, screenH * 0.8f);
}

void drawRect(unsigned int shader, float x, float y, float w, float h,
    float r, float g, float b, float a)
{
    glUseProgram(shader);
    glUniform2f(glGetUniformLocation(shader, "uOffset"), x, y);
    glUniform2f(glGetUniformLocation(shader, "uScale"), w, h);
    glUniform4f(glGetUniformLocation(shader, "uColor"), r, g, b, a);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

void drawLamp(unsigned int shader)
{
    float lampX = klimaX + lampOffsetX;
    float lampY = klimaY + lampOffsetY;

    glUseProgram(shader);
    glUniform2f(glGetUniformLocation(shader, "uOffset"), lampX, lampY);
    glUniform2f(glGetUniformLocation(shader, "uScale"), lampR, lampR);

    if (klimaOn)
        glUniform4f(glGetUniformLocation(shader, "uColor"), 1, 0, 0, 1); 
    else
        glUniform4f(glGetUniformLocation(shader, "uColor"), 0.2f, 0.2f, 0.2f, 1);

    glBindVertexArray(lampVAO);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 60);
    glBindVertexArray(0);
}

void drawTank(unsigned int shader)
{
    glUseProgram(shader);
    glUniform2f(glGetUniformLocation(shader, "uOffset"), 0.0f, 0.0f);
    glUniform2f(glGetUniformLocation(shader, "uScale"), 1.0f, 1.0f);
    glUniform4f(glGetUniformLocation(shader, "uColor"), 1.0f, 1.0f, 1.0f, 0.35f);

    glBindVertexArray(tankVAO);
    glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    glBindVertexArray(0);
}

void drawFlap(unsigned int shader)
{
    float flapX = klimaX;
    float flapY = klimaY - klimaH / 2.0f - flapHeight / 2.0f;
    float flapW = klimaW;
    float flapH = flapHeight;

    drawRect(shader, flapX, flapY, flapW, flapH, 0.6f, 0.6f, 0.6f, 1.0f);
}

void drawWater(unsigned int shader)
{
    float tankTop = -0.4f;
    float tankBottom = -0.75f;
    float tankHeight = tankTop - tankBottom;

    float waterTopY = tankBottom + waterLevel * tankHeight;

    float bottomWidth = 0.5f; 
    float topWidth = 0.8f; 

    float currentWidth = bottomWidth + waterLevel * (topWidth - bottomWidth);

    float waterLeft = -currentWidth / 2.0f;
    float waterRight = currentWidth / 2.0f;

    float vertices[] = {
        -0.25f, tankBottom,
         0.25f, tankBottom,
         waterRight, waterTopY,

         waterRight, waterTopY,
         waterLeft,  waterTopY,
        -0.25f, tankBottom
    };

    glUseProgram(shader);
    glUniform4f(glGetUniformLocation(shader, "uColor"), 0.4f, 0.7f, 1.0f, 0.6f);
    glUniform2f(glGetUniformLocation(shader, "uOffset"), 0, 0);
    glUniform2f(glGetUniformLocation(shader, "uScale"), 1, 1);

    glBindVertexArray(waterVAO);
    glBindBuffer(GL_ARRAY_BUFFER, waterVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}
bool digits[10][7] = {
    {1,1,1,1,1,1,0}, // 0
    {0,1,1,0,0,0,0}, // 1
    {1,1,0,1,1,0,1}, // 2
    {1,1,1,1,0,0,1}, // 3
    {0,1,1,0,0,1,1}, // 4
    {1,0,1,1,0,1,1}, // 5
    {1,0,1,1,1,1,1}, // 6
    {1,1,1,0,0,0,0}, // 7
    {1,1,1,1,1,1,1}, // 8
    {1,1,1,1,0,1,1}  // 9
};

void drawSegment(unsigned int shader, float cx, float cy, float w, float h, bool on) {
    if (on)
        drawRect(shader, cx, cy, w, h, 0.9f, 0.2f, 0.2f, 1.0f); 
    else
        drawRect(shader, cx, cy, w, h, 0.2f, 0.0f, 0.0f, 1.0f); 
}

void drawDigit(unsigned int shader, int digit, float x, float y, float w, float h) {
    if (digit < 0 || digit > 9) return;

    bool* seg = digits[digit];
    float sw = w / 6;  
    float sh = h / 12; 
    float gx = sw / 2, gy = sh / 2; 

    // Segmants: 0-up,1-up right,2-down right,3-down,4-down left,5-up left,6-between
    drawSegment(shader, x, y + h / 2 - sh / 2 - gy, w - 2 * gx, sh, seg[0]); 
    drawSegment(shader, x + w / 2 - sw / 2, y + h / 4, sw, h / 2 - sh - gy, seg[1]); 
    drawSegment(shader, x + w / 2 - sw / 2, y - h / 4, sw, h / 2 - sh - gy, seg[2]); 
    drawSegment(shader, x, y - h / 2 + sh / 2 + gy, w - 2 * gx, sh, seg[3]); 
    drawSegment(shader, x - w / 2 + sw / 2, y - h / 4, sw, h / 2 - sh - gy, seg[4]);
    drawSegment(shader, x - w / 2 + sw / 2, y + h / 4, sw, h / 2 - sh - gy, seg[5]); 
    drawSegment(shader, x, y, w - 2 * gx, sh, seg[6]); 
}

void drawNumberClamped(unsigned int shader, int number, float x, float y, float w, float h)
{
    int digits[3]; 
    int n = 0;
    bool isNegative = number < 0;

    int absNumber = std::abs(number);

    if (absNumber >= 10) {
        digits[0] = absNumber / 10;
        digits[1] = absNumber % 10;
        n = 2;
    }
    else {
        digits[0] = absNumber;
        n = 1;
    }

    int totalSymbols = n + (isNegative ? 1 : 0);
    float digitWidth = w / 3.5f; 
    float spacing = digitWidth * 0.1f;

    float startX = x - (totalSymbols - 1) * (digitWidth + spacing) / 2.0f;

    int offset = 0;
    if (isNegative) {
        drawRect(shader, startX, y, digitWidth, h / 8, 1, 0, 0, 1);
        offset = 1;
    }

    for (int i = 0; i < n; ++i) {
        drawDigit(shader, digits[i], startX + (i + offset) * (digitWidth + spacing), y, digitWidth, h);
    }
}


void drawScreen(unsigned int shader, float x, float y, float w, float h, int temp) {
    drawRect(shader, x, y, w, h, 0, 0, 0, 1);

    if (klimaOn) {
        drawNumberClamped(shader, temp, x, y, w, h);
    }
}

void temperature_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS && klimaOn) {
        if (key == GLFW_KEY_UP) {
            targetTemp++;
            if (targetTemp > 40) targetTemp = 40; 
        }
        else if (key == GLFW_KEY_DOWN) {
            targetTemp--;
            if (targetTemp < -10) targetTemp = -10; 
        }
    }
}

void getMouseGL(GLFWwindow* window, float& x, float& y)
{
    double mx, my;
    int w, h;
    glfwGetCursorPos(window, &mx, &my);
    glfwGetWindowSize(window, &w, &h);

    x = (float)(mx / w) * 2.0f - 1.0f;
    y = 1.0f - (float)(my / h) * 2.0f;
}

bool isInsideLamp(float mx, float my)
{
    float lampX = klimaX + lampOffsetX;
    float lampY = klimaY + lampOffsetY;

    float dx = mx - lampX;
    float dy = my - lampY;
    return (dx * dx + dy * dy) <= (lampR * lampR);
}

void drawTextureTopRight(unsigned int shader, unsigned int texture, float width, float height) {
    float x = 1.0f - width / 2.0f;  
    float y = 1.0f - height / 2.0f;  
    drawTexture(shader, texture, x, y, width, height);
}




int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 800, "Klima SV85/2023", NULL, NULL);
    if (window == NULL) return endProgram("Prozor nije uspeo da se kreira.");
    glfwMakeContextCurrent(window);

    if (glewInit() != GLEW_OK) return endProgram("GLEW nije uspeo da se inicijalizuje.");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    unsigned int shader = createShader("basic.vert", "basic.frag");
    texShader = createShader("texture.vert", "texture.frag");

    preprocessTexture(fireTex, "Resources/fire.png");
    preprocessTexture(snowTex, "Resources/snow.png");
    preprocessTexture(okTex, "Resources/ok.png");
    cursorOff = loadImageToCursor("Resources/on.png");
    glfwSetCursor(window, cursorOff);
    preprocessTexture(nameTex, "Resources/name.png");

    initRectangle();
    initLamp();
	initTank();
    glGenVertexArrays(1, &waterVAO);
    glGenBuffers(1, &waterVBO);

    glBindVertexArray(waterVAO);
    glBindBuffer(GL_ARRAY_BUFFER, waterVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 12, nullptr, GL_DYNAMIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
    glClearColor(0.2f, 0.8f, 0.6f, 1.0f);
    static bool wasPressed = false;
    glfwSetKeyCallback(window, temperature_callback);

    while (!glfwWindowShouldClose(window))
    {
        glClear(GL_COLOR_BUFFER_BIT);
        drawRect(shader, klimaX, klimaY, klimaW, klimaH, 1, 1, 1, 1);
        drawLamp(shader);
		drawTank(shader);
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, true);
        }

        if (waterLevel > 0.0f)
            drawWater(shader);
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
            waterLevel = 0.0f;
        drawFlap(shader);
        if (klimaOn && flapHeight < flapMH)
            flapHeight += flapSpeed;
        else if (!klimaOn && flapHeight > 0.0f)
            flapHeight -= flapSpeed;

        if (klimaOn && waterLevel < 1.0f)
            waterLevel += waterSpeed;

        if (waterLevel >= 1.0f)
        {
            waterLevel = 1.0f;
            klimaOn = false;
        }

        float mx, my;
        getMouseGL(window, mx, my);

        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
        {
            if (!wasPressed && isInsideLamp(mx, my))
            {
                klimaOn = !klimaOn;
                std::cout << (klimaOn ? "KLIMA ON\n" : "KLIMA OFF\n");
            }
            wasPressed = true;
        }
        else
        {
            wasPressed = false;
        }
        if (klimaOn) {
            if (currentTemp < targetTemp) {
                currentTemp += tempSpeed;
                if (currentTemp > targetTemp) currentTemp = targetTemp;
            }
            else if (currentTemp > targetTemp) {
                currentTemp -= tempSpeed;
                if (currentTemp < targetTemp) currentTemp = targetTemp;
            }
        }

        

        drawScreen(shader, screen1X, screenY, screenW, screenH, targetTemp); 
        drawScreen(shader, screen2X, screenY, screenW, screenH, (int)currentTemp); 
        drawRect(shader, screen3X, screenY, screenW, screenH, 0, 0, 0, 1);
        drawStatusIcon();
        drawTextureTopRight(texShader, nameTex, 0.2f, 0.1f);


       


        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}