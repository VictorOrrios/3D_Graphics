#include <IGL/BOX.h>
#include <IGL/auxiliar.h>

#include <cmath>
#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <iostream>

#define PI 3.141592f

//////////////////////////////////////////////////////////////
// Data stored in CPU memory
//////////////////////////////////////////////////////////////

// Window
GLFWwindow *window = NULL;
int window_width = 500;
int window_height = 500;

// Matrices
glm::mat4 proj = glm::mat4(1.0f);
glm::mat4 view = glm::mat4(1.0f);
glm::mat4 model = glm::mat4(1.0f);

// Camera
const float speed = 1.f;
const float sensitivity = PI / 1000.0f;
const glm::vec3 up(0, 1, 0);
glm::vec3 eye(0, 0, -6);
glm::vec3 center(0, 0, 1);

// Light
const float light_move_delta = 0.1f;
const float light_intensity_delta = 0.1f;
glm::vec3 light_pos(0.0, 0.0, -5.0);
float light_intensity = 1.0;

// Mouse
bool mousePressed = false;
glm::vec2 lastMousePos(0.0f);

//////////////////////////////////////////////////////////////
// Variables to access OpenGL Objects
//////////////////////////////////////////////////////////////
unsigned int vshader;
unsigned int fshader;
unsigned int program;

// VAO
unsigned int vao;

// VBOs que forman parte del objeto
unsigned int posVBO;
unsigned int colorVBO;
unsigned int normalVBO;
unsigned int texCoordVBO;
unsigned int tangentVBO;
unsigned int triangleIndexVBO;

// Texturas
unsigned int colorTexId;
unsigned int specularTexId;
unsigned int emiTexId;
unsigned int normalTexId;

// Texturas Uniform
int uColorTex;
int uSpecularTex;
int uEmiTex;
int uNormalTex;

// Variables Uniform
int uModelViewMat;
int uModelViewProjMat;
int uNormalMat;
int uLightPosition;
int uLightIntensity;

// Atributos
int inPos;
int inColor;
int inNormal;
int inTexCoord;
int inTangent;

//////////////////////////////////////////////////////////////
// Auxiliar Functions
//////////////////////////////////////////////////////////////

// CB declaration
// renderFunc and idleFunc are called from the render loop; the rest are
// registered in GLFW, hence their signatures
void renderFunc();
void idleFunc();
void resizeFunc(GLFWwindow *w, int width, int height);
void keyboardFunc(GLFWwindow *w, unsigned int codepoint);
void mouseFunc(GLFWwindow *w, int button, int action, int mods);
void mouseMoveFunc(GLFWwindow *window, double xpos, double ypos);

// Initialization and destruction functions
void initContext(int argc, char **argv);
void initOGL();
void initShader(const char *vname, const char *fname);
void initObj();
void destroy();

// Runtime funcs
void setProjMat() {
  proj = glm::perspective(glm::radians(60.0f),
                          float(window_width) / window_height, 0.1f, 50.0f);
}
void setViewMat() { view = glm::lookAt(eye, eye + center, up); }

// Load the specified shader & return shader ID
// TO BE IMPLEMENTED
GLuint loadShader(const char *fileName, GLenum type);

// Texture creation, configuration and upload to OpenGL
// Return texture ID
// TO BE IMPLEMENTED
unsigned int loadTex(const char *fileName);

int main(int argc, char **argv) {
#ifdef _WIN32
  std::locale::global(std::locale("spanish")); // Spanish accents
#endif

  initContext(argc, argv);
  initOGL();
  std::string vertexShader = std::string(SHADERS_PATH) + "/disney2012.vert";
  std::string fragmentShader = std::string(SHADERS_PATH) + "/disney2012.frag";
  initShader(vertexShader.c_str(), fragmentShader.c_str());
  initObj();

  while (!glfwWindowShouldClose(window)) {
    idleFunc();
    renderFunc();
    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  destroy();

  return 0;
}

//////////////////////////////////////////
// Auxiliar functions
void initContext(int argc, char **argv) {
  if (!glfwInit()) {
    std::cout << "Error: could not initialize GLFW" << std::endl;
    exit(-1);
  }

  const int requestedVersions[][2] = {{4, 6}, {4, 3}, {3, 3}};
  const int nRequestedVersions = 3;
  for (int i = 0; i < nRequestedVersions && window == NULL; i++) {
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, requestedVersions[i][0]);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, requestedVersions[i][1]);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
    glfwWindowHint(GLFW_DOUBLEBUFFER, GLFW_TRUE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    window = glfwCreateWindow(window_width, window_height, "G3D Exercises",
                              NULL, NULL);
  }
  if (!window) {
    std::cout << "Error: could not create the window" << std::endl;
    glfwTerminate();
    exit(-1);
  }
  glfwMakeContextCurrent(window);
  glfwSwapInterval(1);

  if (gladLoadGL(glfwGetProcAddress) == 0) {
    std::cout << "Error: could not load the OpenGL functions" << std::endl;
    exit(-1);
  }
  const GLubyte *oglVersion = glGetString(GL_VERSION);
  std::cout << "This system supports OpenGL Version: " << oglVersion
            << std::endl;

  glfwSetFramebufferSizeCallback(window, resizeFunc);
  glfwSetCharCallback(window, keyboardFunc);
  glfwSetMouseButtonCallback(window, mouseFunc);
  glfwSetCursorPosCallback(window, mouseMoveFunc);
}
void initOGL() {
  glEnable(GL_DEPTH_TEST);
  glClearColor(0.2f, 0.2f, 0.2f, 0.0f);

  glFrontFace(GL_CCW);
  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
  glEnable(GL_CULL_FACE);

  setProjMat();
  setViewMat();
}
void destroy() {
  if (inPos != -1)
    glDeleteBuffers(1, &posVBO);
  if (inColor != -1)
    glDeleteBuffers(1, &colorVBO);
  if (inNormal != -1)
    glDeleteBuffers(1, &normalVBO);
  if (inTexCoord != -1)
    glDeleteBuffers(1, &texCoordVBO);
  if (inTangent != -1)
    glDeleteBuffers(1, &tangentVBO);
  glDeleteBuffers(1, &triangleIndexVBO);
  glDeleteVertexArrays(1, &vao);

  glDeleteTextures(1, &colorTexId);
  glDeleteTextures(1, &specularTexId);
  glDeleteTextures(1, &emiTexId);
  glDeleteTextures(1, &normalTexId);

  glDetachShader(program, vshader);
  glDetachShader(program, fshader);
  glDeleteShader(vshader);
  glDeleteShader(fshader);
  glDeleteProgram(program);

  glfwDestroyWindow(window);
  glfwTerminate();
}
void initShader(const char *vname, const char *fname) {
  vshader = loadShader(vname, GL_VERTEX_SHADER);
  fshader = loadShader(fname, GL_FRAGMENT_SHADER);

  program = glCreateProgram();

  glAttachShader(program, vshader);
  glAttachShader(program, fshader);
  glLinkProgram(program);

  int linked;
  glGetProgramiv(program, GL_LINK_STATUS, &linked);
  if (!linked) {
    // Calculamos una cadena de error
    GLint logLen;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLen);
    char *logString = new char[logLen];
    glGetProgramInfoLog(program, logLen, NULL, logString);
    std::cout << "Error: " << logString << std::endl;
    delete[] logString;
    glDeleteProgram(program);
    program = 0;
    exit(-1);
  }

  // Attributes
  glBindAttribLocation(program, 0, "inPos");
  glBindAttribLocation(program, 1, "inColor");
  glBindAttribLocation(program, 2, "inNormal");
  glBindAttribLocation(program, 3, "inTexCoord");
  glBindAttribLocation(program, 4, "inTangent");
  inPos = glGetAttribLocation(program, "inPos");
  inColor = glGetAttribLocation(program, "inColor");
  inNormal = glGetAttribLocation(program, "inNormal");
  inTexCoord = glGetAttribLocation(program, "inTexCoord");
  inTangent = glGetAttribLocation(program, "inTangent");

  // Uniforms
  uNormalMat = glGetUniformLocation(program, "normal");
  uModelViewMat = glGetUniformLocation(program, "modelView");
  uModelViewProjMat = glGetUniformLocation(program, "modelViewProj");
  uLightPosition = glGetUniformLocation(program, "lightPosition");
  uLightIntensity = glGetUniformLocation(program, "lightIntensity");

  uColorTex = glGetUniformLocation(program, "colorTex");
  uSpecularTex = glGetUniformLocation(program, "specularTex");
  uEmiTex = glGetUniformLocation(program, "emiTex");
  uNormalTex = glGetUniformLocation(program, "normalTex");
}
void initObj() {
  glGenVertexArrays(1, &vao);
  glBindVertexArray(vao);

  if (inPos != -1) {
    glGenBuffers(1, &posVBO);
    glBindBuffer(GL_ARRAY_BUFFER, posVBO);
    glBufferData(GL_ARRAY_BUFFER, cubeNVertex * sizeof(float) * 3,
                 cubeVertexPos, GL_STATIC_DRAW);
    glVertexAttribPointer(inPos, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(inPos);
  }
  if (inColor != -1) {
    glGenBuffers(1, &colorVBO);
    glBindBuffer(GL_ARRAY_BUFFER, colorVBO);
    glBufferData(GL_ARRAY_BUFFER, cubeNVertex * sizeof(float) * 3,
                 cubeVertexColor, GL_STATIC_DRAW);
    glVertexAttribPointer(inColor, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(inColor);
  }
  if (inNormal != -1) {
    glGenBuffers(1, &normalVBO);
    glBindBuffer(GL_ARRAY_BUFFER, normalVBO);
    glBufferData(GL_ARRAY_BUFFER, cubeNVertex * sizeof(float) * 3,
                 cubeVertexNormal, GL_STATIC_DRAW);
    glVertexAttribPointer(inNormal, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(inNormal);
  }
  if (inTexCoord != -1) {
    glGenBuffers(1, &texCoordVBO);
    glBindBuffer(GL_ARRAY_BUFFER, texCoordVBO);
    glBufferData(GL_ARRAY_BUFFER, cubeNVertex * sizeof(float) * 2,
                 cubeVertexTexCoord, GL_STATIC_DRAW);
    glVertexAttribPointer(inTexCoord, 2, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(inTexCoord);
  }
  if (inTangent != -1) {
    glGenBuffers(1, &tangentVBO);
    glBindBuffer(GL_ARRAY_BUFFER, tangentVBO);
    glBufferData(GL_ARRAY_BUFFER, cubeNVertex * sizeof(float) * 3,
                 cubeVertexTangent, GL_STATIC_DRAW);
    glVertexAttribPointer(inTangent, 3, GL_FLOAT, GL_FALSE, 0, 0);
    glEnableVertexAttribArray(inTangent);
  }

  glGenBuffers(1, &triangleIndexVBO);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, triangleIndexVBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               cubeNTriangleIndex * sizeof(unsigned int) * 3, cubeTriangleIndex,
               GL_STATIC_DRAW);

  model = glm::mat4(1.0f);

  std::string cPath = std::string(TEXTURES_PATH) + "/color2.png";
  std::string sPath = std::string(TEXTURES_PATH) + "/specMap.png";
  std::string ePath = std::string(TEXTURES_PATH) + "/emissive.png";
  std::string nPath = std::string(TEXTURES_PATH) + "/normal.png";
  colorTexId = loadTex(cPath.c_str());
  specularTexId = loadTex(sPath.c_str());
  emiTexId = loadTex(ePath.c_str());
  normalTexId = loadTex(nPath.c_str());
}

GLuint loadShader(const char *fileName, GLenum type) {
  unsigned int fileLen;
  char *source = loadStringFromFile(fileName, fileLen);
  //////////////////////////////////////////////
  // Creación y compilación del Shader
  GLuint shader;
  shader = glCreateShader(type);
  glShaderSource(shader, 1, (const GLchar **)&source, (const GLint *)&fileLen);
  glCompileShader(shader);
  delete[] source;

  // Comprobamos que se compiló bien
  GLint compiled;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
  if (!compiled) {
    // Calculamos una cadena de error
    GLint logLen;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLen);
    char *logString = new char[logLen];
    glGetShaderInfoLog(shader, logLen, NULL, logString);
    std::cout << "Error: " << logString << std::endl;
    delete[] logString;
    glDeleteShader(shader);
    exit(-1);
  }

  return shader;
}
unsigned int loadTex(const char *fileName) {
  unsigned char *map;
  unsigned int w, h;

  map = loadTexture(fileName, w, h);
  if (!map) {
    std::cout << "Error cargando el fichero: " << fileName << std::endl;
    exit(-1);
  }

  unsigned int texId;
  glGenTextures(1, &texId);
  glBindTexture(GL_TEXTURE_2D, texId);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE,
               (GLvoid *)map);
  delete[] map;

  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                  GL_LINEAR_MIPMAP_LINEAR);
  glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);

  return texId;
}

void renderFunc() {
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glUseProgram(program);

  // Texturas
  if (uColorTex != -1) {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, colorTexId);
    glUniform1i(uColorTex, 0);
  }
  if (uSpecularTex != -1) {
    glActiveTexture(GL_TEXTURE0 + 1);
    glBindTexture(GL_TEXTURE_2D, specularTexId);
    glUniform1i(uSpecularTex, 1);
  }
  if (uEmiTex != -1) {
    glActiveTexture(GL_TEXTURE0 + 2);
    glBindTexture(GL_TEXTURE_2D, emiTexId);
    glUniform1i(uEmiTex, 2);
  }
  if (uNormalTex != -1) {
    glActiveTexture(GL_TEXTURE0 + 3);
    glBindTexture(GL_TEXTURE_2D, normalTexId);
    glUniform1i(uNormalTex, 3);
  }

  glm::mat4 modelView = view * model;
  glm::mat4 modelViewProj = proj * view * model;
  glm::mat4 normal = glm::transpose(glm::inverse(modelView));
  if (uModelViewMat != -1)
    glUniformMatrix4fv(uModelViewMat, 1, GL_FALSE, &(modelView[0][0]));
  if (uModelViewProjMat != -1)
    glUniformMatrix4fv(uModelViewProjMat, 1, GL_FALSE, &(modelViewProj[0][0]));
  if (uNormalMat != -1)
    glUniformMatrix4fv(uNormalMat, 1, GL_FALSE, &(normal[0][0]));
  if (uLightPosition != -1) {
    glm::vec3 light_pos_transformed = view * glm::vec4(light_pos, 1.0);
    glUniform3f(uLightPosition, light_pos_transformed.x,
                light_pos_transformed.y, light_pos_transformed.z);
  }
  if (uLightIntensity != -1)
    glUniform1f(uLightIntensity, light_intensity);

  glBindVertexArray(vao);
  glDrawElements(GL_TRIANGLES, cubeNTriangleIndex * 3, GL_UNSIGNED_INT,
                 (void *)0);
}
void idleFunc() {
  model = glm::mat4(1.0f);
  static float angle = 0.0f;
  angle = (angle > 3.141592f * 2.0f) ? 0 : angle + 0.01f;
  model = glm::rotate(model, angle, glm::vec3(1.0f, 1.0f, 0.0f));
}
void resizeFunc(GLFWwindow *w, int width, int height) {
  glViewport(0, 0, width, height);
  window_width = width;
  window_height = height;
  setProjMat();
}
void keyboardFunc(GLFWwindow *w, unsigned int codepoint) {
  char key = (char)codepoint;
  bool cam_moved = false;
  bool light_moved = false;

  switch (key) {
  case 'w':
    eye += center * speed;
    cam_moved |= true;
    break;
  case 's':
    eye -= center * speed;
    cam_moved |= true;
    break;
  case 'd': {
    glm::vec3 right = glm::cross(center, up);
    eye += right * speed;
    cam_moved |= true;
    break;
  }
  case 'a': {
    glm::vec3 left = glm::cross(up, center);
    eye += left * speed;
    cam_moved |= true;
    break;
  }
  case 'i':
    light_pos += glm::vec3(0, 0, -1) * light_move_delta;
    light_moved |= true;
    break;
  case 'k':
    light_pos -= glm::vec3(0, 0, -1) * light_move_delta;
    light_moved |= true;
    break;
  case 'j':
    light_pos -= glm::vec3(1, 0, 0) * light_move_delta;
    light_moved |= true;
    break;
  case 'l':
    light_pos += glm::vec3(1, 0, 0) * light_move_delta;
    light_moved |= true;
    break;
  case 'o':
    light_intensity += light_intensity_delta;
    light_intensity = glm::max(light_intensity, 0.0f);
    light_moved |= true;
    break;
  case 'u':
    light_intensity -= light_intensity_delta;
    light_intensity = glm::max(light_intensity, 0.0f);
    light_moved |= true;
    break;
  }

  if (cam_moved)
    setViewMat();
  if (light_moved)
    std::cout << "Light: " << light_pos.x << "," << light_pos.y << ","
              << light_pos.z << " Intensity:" << light_intensity << std::endl;
}
void mouseFunc(GLFWwindow *w, int button, int action, int mods) {
  mousePressed = action;
}
void mouseMoveFunc(GLFWwindow *window, double xpos, double ypos) {
  glm::vec2 mouseDelta(xpos - lastMousePos.x, lastMousePos.y - ypos);
  lastMousePos.x = xpos;
  lastMousePos.y = ypos;

  if (!mousePressed)
    return;

  xpos -= window_width / 2.0;
  ypos -= window_height / 2.0;

  glm::vec3 right = glm::cross(center, up);
  glm::vec3 localUp = glm::cross(right, center);
  glm::mat4 m(1.0f);
  m = glm::rotate(m, -mouseDelta.x * sensitivity, localUp);
  m = glm::rotate(m, mouseDelta.y * sensitivity, right);
  center = m * glm::vec4(center, 1);

  setViewMat();
}
