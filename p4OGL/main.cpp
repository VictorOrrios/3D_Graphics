#include <IGL/BOX.h>
#include <IGL/PLANE.h>
#include <IGL/auxiliar.h>

#include <glad/gl.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cstdlib>
#include <iostream>

#define PI 3.141592f
#define RAND_SEED 31415926
#define SCREEN_SIZE 500, 500

//////////////////////////////////////////////////////////////
// Data stored in CPU memory
//////////////////////////////////////////////////////////////

// Window
GLFWwindow *window = NULL;

// Matrices
glm::mat4 proj = glm::mat4(1.0f);
glm::mat4 view = glm::mat4(1.0f);
glm::mat4 model = glm::mat4(1.0f);

//////////////////////////////////////////////////////////////
// Variables to access OpenGL Objects
//////////////////////////////////////////////////////////////
float angle = 0.0f;

// VAO
unsigned int vao;
unsigned int planeVAO;

// VBOs that are part of the object
unsigned int posVBO;
unsigned int colorVBO;
unsigned int normalVBO;
unsigned int texCoordVBO;
unsigned int triangleIndexVBO;
unsigned int planeVertexVBO;

unsigned int colorTexId;
unsigned int specularTexId;
unsigned int emiTexId;

// TO BE DEFINED
unsigned int vshader;
unsigned int fshader;
unsigned int program;

unsigned int postProcessVShader;
unsigned int postProcessFShader;
unsigned int postProcessProgram;

// Uniform matrix ID variables
int uModelViewMat;
int uModelViewProjMat;
int uNormalMat;

// Uniform texture ID variables
int uColorTex;
int uSpecularTex;
int uEmiTex;
unsigned int uColorTexPP;
unsigned int uVertexTexPP;

// FBO
unsigned int fbo;
unsigned int colorBuffTexId;
unsigned int depthBuffTexId;
unsigned int vertexBuffTexId;

// Attributes
int inPos;
int inColor;
int inNormal;
int inTexCoord;
int inPosPP;

//////////////////////////////////////////////////////////////
// Auxiliar functions
//////////////////////////////////////////////////////////////

// CB declaration
// renderFunc and idleFunc are called from the render loop; the rest are
// registered in GLFW, hence their signatures
void renderFunc();
void idleFunc();
void resizeFunc(GLFWwindow *w, int width, int height);
void resizeFBO(unsigned int w, unsigned int h);
void keyboardFunc(GLFWwindow *w, unsigned int codepoint);
void mouseFunc(GLFWwindow *w, int button, int action, int mods);

void renderCube();

// Initialization and destruction functions
void initContext(int argc, char **argv);
void initOGL();
void initShaderFw(const char *vname, const char *fname);
void initShaderPostprocessing(const char *vname, const char *fname);
void initObj();
void initPlane();
void initFBO();
void destroy();

// Load the specified shader & return shader ID
// TO BE IMPLEMENTED
GLuint loadShader(const char *fileName, GLenum type);

// Texture creation, configuration and upload to OpenGL
// Return texture ID
// TO BE IMPLEMENTED
unsigned int loadTex(const char *fileName);

//////////////////////////////////////////////////////////////
// New auxiliar variables
//////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////
// New auxiliar functions
//////////////////////////////////////////////////////////////
// TO BE IMPLEMENTED

int main(int argc, char **argv) {
#ifdef _WIN32
  std::locale::global(std::locale("spanish")); // Spanish accents
#endif

  initContext(argc, argv);
  initOGL();
  std::string vertexShader = std::string(SHADERS_PATH) + "/fwRendering.v1.vert";
  std::string fragmentShader =
      std::string(SHADERS_PATH) + "/fwRendering.v1.frag";
  initShaderFw(vertexShader.c_str(), fragmentShader.c_str());

  std::string vertexShaderPP =
      std::string(SHADERS_PATH) + "/postProcessing.v1.vert";
  std::string fragmentShaderPP =
      std::string(SHADERS_PATH) + "/postProcessing.v1.frag";
  initShaderPostprocessing(vertexShaderPP.c_str(), fragmentShaderPP.c_str());

  initObj();

  // Init PostProcessing
  initPlane();
  initFBO();
  resizeFBO(SCREEN_SIZE);

  // GLFW has no glutMainLoop: the render loop is explicit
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

  // We ask for 4.6 and fall back to older versions, so that the exercises
  // also run on machines whose driver does not reach the latest one.
  // 4.3 is the last version with debug output, 3.3 is the minimum required.
  const int requestedVersions[][2] = {{4, 6}, {4, 3}, {3, 3}};
  const int nRequestedVersions = 3;

  for (int i = 0; i < nRequestedVersions && window == NULL; i++) {
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, requestedVersions[i][0]);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, requestedVersions[i][1]);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

    glfwWindowHint(GLFW_DOUBLEBUFFER, GLFW_TRUE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);

    window = glfwCreateWindow(SCREEN_SIZE, "G3D Exercises", NULL, NULL);
  }

  if (!window) {
    std::cout << "Error: could not create the window. "
              << "This system does not seem to support OpenGL 3.3 core."
              << std::endl;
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
}

void initOGL() {
  glEnable(GL_DEPTH_TEST);
  glClearColor(0.2f, 0.2f, 0.2f, 0.0f);

  glFrontFace(GL_CCW);
  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
  glEnable(GL_CULL_FACE);

  proj = glm::perspective(glm::radians(60.0f), 1.0f, 1.0f, 50.0f);
  view = glm::mat4(1.0f);
  view[3].z = -25.0f;
}

void destroy() {
  glDetachShader(program, vshader);
  glDetachShader(program, fshader);
  glDetachShader(postProcessProgram, postProcessVShader);
  glDetachShader(postProcessProgram, postProcessFShader);

  glDeleteShader(vshader);
  glDeleteShader(fshader);
  glDeleteShader(postProcessVShader);
  glDeleteShader(postProcessFShader);

  glDeleteProgram(program);
  glDeleteProgram(postProcessProgram);

  if (inPos != -1)
    glDeleteBuffers(1, &posVBO);
  if (inColor != -1)
    glDeleteBuffers(1, &colorVBO);
  if (inNormal != -1)
    glDeleteBuffers(1, &normalVBO);
  if (inTexCoord != -1)
    glDeleteBuffers(1, &texCoordVBO);
  glDeleteBuffers(1, &triangleIndexVBO);
  glDeleteBuffers(1, &planeVertexVBO);

  glDeleteVertexArrays(1, &vao);
  glDeleteVertexArrays(1, &planeVAO);

  glDeleteTextures(1, &colorTexId);
  glDeleteTextures(1, &specularTexId);
  glDeleteTextures(1, &emiTexId);

  glDeleteFramebuffers(1, &fbo);
  glDeleteTextures(1, &colorBuffTexId);
  glDeleteTextures(1, &depthBuffTexId);
  glDeleteTextures(1, &vertexBuffTexId);

  glfwDestroyWindow(window);
  glfwTerminate();
}

void initShaderFw(const char *vname, const char *fname) {
  vshader = loadShader(vname, GL_VERTEX_SHADER);
  fshader = loadShader(fname, GL_FRAGMENT_SHADER);

  program = glCreateProgram();
  glAttachShader(program, vshader);
  glAttachShader(program, fshader);

  glBindAttribLocation(program, 0, "inPos");
  glBindAttribLocation(program, 1, "inColor");
  glBindAttribLocation(program, 2, "inNormal");
  glBindAttribLocation(program, 3, "inTexCoord");

  glLinkProgram(program);

  int linked;
  glGetProgramiv(program, GL_LINK_STATUS, &linked);
  if (!linked) {
    // Compute error string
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

  uNormalMat = glGetUniformLocation(program, "normal");
  uModelViewMat = glGetUniformLocation(program, "modelView");
  uModelViewProjMat = glGetUniformLocation(program, "modelViewProj");

  uColorTex = glGetUniformLocation(program, "colorTex");
  uSpecularTex = glGetUniformLocation(program, "specularTex");
  uEmiTex = glGetUniformLocation(program, "emiTex");

  inPos = glGetAttribLocation(program, "inPos");
  inColor = glGetAttribLocation(program, "inColor");
  inNormal = glGetAttribLocation(program, "inNormal");
  inTexCoord = glGetAttribLocation(program, "inTexCoord");
}

void initShaderPostprocessing(const char *vname, const char *fname) {

  postProcessVShader = loadShader(vname, GL_VERTEX_SHADER);
  postProcessFShader = loadShader(fname, GL_FRAGMENT_SHADER);
  postProcessProgram = glCreateProgram();

  glAttachShader(postProcessProgram, postProcessVShader);
  glAttachShader(postProcessProgram, postProcessFShader);

  glBindAttribLocation(postProcessProgram, 0, "inPos");

  glLinkProgram(postProcessProgram);
  int linked;
  glGetProgramiv(postProcessProgram, GL_LINK_STATUS, &linked);
  if (!linked) {
    // Calculamos una cadena de error
    GLint logLen;
    glGetProgramiv(postProcessProgram, GL_INFO_LOG_LENGTH, &logLen);

    char *logString = new char[logLen];
    glGetProgramInfoLog(postProcessProgram, logLen, NULL, logString);
    std::cout << "Error: " << logString << std::endl;
    delete[] logString;

    glDeleteProgram(postProcessProgram);
    postProcessProgram = 0;
    exit(-1);
  }

  uColorTexPP = glGetUniformLocation(postProcessProgram, "colorTex");
  inPosPP = glGetAttribLocation(postProcessProgram, "inPos");
  uVertexTexPP = glGetUniformLocation(postProcessProgram, "vertexTex");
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

  glGenBuffers(1, &triangleIndexVBO);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, triangleIndexVBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER,
               cubeNTriangleIndex * sizeof(unsigned int) * 3, cubeTriangleIndex,
               GL_STATIC_DRAW);

  model = glm::mat4(1.0f);

  std::string albedoTexPath = std::string(TEXTURES_PATH) + "/color2.png";
  std::string specularTexPath = std::string(TEXTURES_PATH) + "/specMap.png";
  std::string emissiveTexPath = std::string(TEXTURES_PATH) + "/emissive.png";
  colorTexId = loadTex(albedoTexPath.c_str());
  specularTexId = loadTex(specularTexPath.c_str());
  emiTexId = loadTex(emissiveTexPath.c_str());
}

void initPlane() {
  glGenVertexArrays(1, &planeVAO);
  glBindVertexArray(planeVAO);

  glGenBuffers(1, &planeVertexVBO);
  glBindBuffer(GL_ARRAY_BUFFER, planeVertexVBO);
  glBufferData(GL_ARRAY_BUFFER, planeNVertex * sizeof(float) * 3,
               planeVertexPos, GL_STATIC_DRAW);

  glVertexAttribPointer(inPosPP, 3, GL_FLOAT, GL_FALSE, 0, 0);
  glEnableVertexAttribArray(inPosPP);
}

void initFBO() {
  glGenFramebuffers(1, &fbo);
  glGenTextures(1, &colorBuffTexId);
  glGenTextures(1, &depthBuffTexId);
  glGenTextures(1, &vertexBuffTexId);
}

GLuint loadShader(const char *fileName, GLenum type) {
  unsigned int fileLen;
  char *source = loadStringFromFile(fileName, fileLen);

  //////////////////////////////////////////////
  // Shader creation & compilation
  GLuint shader;
  shader = glCreateShader(type);
  glShaderSource(shader, 1, (const GLchar **)&source, (const GLint *)&fileLen);
  glCompileShader(shader);
  delete[] source;

  // Check compilation status
  GLint compiled;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
  if (!compiled) {
    // Compute error string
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
    std::cout << "Error loading file: " << fileName << std::endl;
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
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  glUseProgram(program);

  // Textures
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

  model = glm::mat4(2.0f);
  model[3].w = 1.0f;
  model = glm::rotate(model, angle, glm::vec3(1.0f, 1.0f, 0.0f));
  renderCube();

  std::srand(RAND_SEED);
  for (unsigned int i = 0; i < 10; i++) {
    float size = float(std::rand() % 3 + 1);

    glm::vec3 axis(glm::vec3(float(std::rand() % 2), float(std::rand() % 2),
                             float(std::rand() % 2)));
    if (glm::all(glm::equal(axis, glm::vec3(0.0f))))
      axis = glm::vec3(1.0f);

    float trans = float(std::rand() % 7 + 3) * 1.00f + 0.5f;
    glm::vec3 transVec = axis * trans;
    transVec.x *= (std::rand() % 2) ? 1.0f : -1.0f;
    transVec.y *= (std::rand() % 2) ? 1.0f : -1.0f;
    transVec.z *= (std::rand() % 2) ? 1.0f : -1.0f;

    model = glm::rotate(glm::mat4(1.0f), angle * 2.0f * size, axis);
    model = glm::translate(model, transVec);
    model = glm::rotate(model, angle * 2.0f * size, axis);
    model = glm::scale(model, glm::vec3(1.0f / (size * 0.7f)));
    renderCube();
  }

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glUseProgram(postProcessProgram);

  glDisable(GL_CULL_FACE);
  glDisable(GL_DEPTH_TEST);

  if (uColorTexPP != -1) {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, colorBuffTexId);
    glUniform1i(uColorTexPP, 0);
  }

  if (uVertexTexPP != -1) {
    glActiveTexture(GL_TEXTURE0 + 1);
    glBindTexture(GL_TEXTURE_2D, vertexBuffTexId);
    glUniform1i(uVertexTexPP, 1);
  }

  glBindVertexArray(planeVAO);
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

  glEnable(GL_CULL_FACE);
  glEnable(GL_DEPTH_TEST);
}

void renderCube() {
  glm::mat4 modelView = view * model;
  glm::mat4 modelViewProj = proj * view * model;
  glm::mat4 normal = glm::transpose(glm::inverse(modelView));

  if (uModelViewMat != -1)
    glUniformMatrix4fv(uModelViewMat, 1, GL_FALSE, &(modelView[0][0]));
  if (uModelViewProjMat != -1)
    glUniformMatrix4fv(uModelViewProjMat, 1, GL_FALSE, &(modelViewProj[0][0]));
  if (uNormalMat != -1)
    glUniformMatrix4fv(uNormalMat, 1, GL_FALSE, &(normal[0][0]));

  glBindVertexArray(vao);
  glDrawElements(GL_TRIANGLES, cubeNTriangleIndex * 3, GL_UNSIGNED_INT,
                 (void *)0);
}

void resizeFunc(GLFWwindow *w, int width, int height) {
  glViewport(0, 0, width, height);
  resizeFBO(width, height);
}

void resizeFBO(unsigned int w, unsigned int h) {
  glBindTexture(GL_TEXTURE_2D, colorBuffTexId);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_FLOAT, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);

  glBindTexture(GL_TEXTURE_2D, depthBuffTexId);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, w, h, 0,
               GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

  glBindTexture(GL_TEXTURE_2D, vertexBuffTexId);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB32F, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE,
               0);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                         colorBuffTexId, 0);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
                         depthBuffTexId, 0);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D,
                         vertexBuffTexId, 0);

  const GLenum buffs[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
  glDrawBuffers(2, buffs);
  if (GL_FRAMEBUFFER_COMPLETE != glCheckFramebufferStatus(GL_FRAMEBUFFER)) {
    std::cerr << "Error configurando el FBO" << std::endl;
    exit(-1);
  }

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void idleFunc() { angle = (angle > PI * 2.0f) ? 0 : angle + 0.02f; }

void keyboardFunc(GLFWwindow *w, unsigned int codepoint) {}
void mouseFunc(GLFWwindow *w, int button, int action, int mods) {}
