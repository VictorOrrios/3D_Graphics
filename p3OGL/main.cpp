#include "glm/ext/matrix_transform.hpp"
#include <IGL/BOX.h>
#include <IGL/auxiliar.h>

#include <cmath>
#include <glad/gl.h>
#include <string>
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
const uint MSAA_SAMPLES = 0;
GLFWwindow *window = NULL;
int window_width = 500;
int window_height = 500;

// Matrices
glm::mat4 proj = glm::mat4(1.0f);
glm::mat4 view = glm::mat4(1.0f);

// Objects
struct MeshObject;
struct Object {
  glm::mat4 model = glm::mat4(1.0f);
  MeshObject *mesh;
};
Object cube1;
Object cube2;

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

// Tex filtering params
bool minLinear = true;
bool maxLinear = true;
bool mipLinear = true;

//////////////////////////////////////////////////////////////
// Variables to access OpenGL Objects
//////////////////////////////////////////////////////////////
struct ProgramPack {
  // Shader and program
  unsigned int vshader;
  unsigned int fshader;
  unsigned int program;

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

  void destroy() {
    glDetachShader(program, vshader);
    glDetachShader(program, fshader);
    glDeleteShader(vshader);
    glDeleteShader(fshader);
    glDeleteProgram(program);
  }
};
ProgramPack disney;
ProgramPack blinnPhong;

struct MeshObject {
  int N_VERTEX;
  int N_FACES;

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

  // Atributos
  int inPos;
  int inColor;
  int inNormal;
  int inTexCoord;
  int inTangent;

  void destroy() {
    glDeleteBuffers(1, &posVBO);
    glDeleteBuffers(1, &colorVBO);
    glDeleteBuffers(1, &normalVBO);
    glDeleteBuffers(1, &texCoordVBO);
    glDeleteBuffers(1, &tangentVBO);
    glDeleteBuffers(1, &triangleIndexVBO);
    glDeleteVertexArrays(1, &vao);
    glDeleteTextures(1, &colorTexId);
    glDeleteTextures(1, &specularTexId);
    glDeleteTextures(1, &emiTexId);
    glDeleteTextures(1, &normalTexId);
  };
};
MeshObject meshCube;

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
void initProgramPack(ProgramPack &pack, const char *vname, const char *fname);
void initMesh(MeshObject &mesh, const int N_VERTEX, const int N_FACES,
              const float vPos[], const float vColor[], const float vNormal[],
              const float vTexCoor[], const float vTang[],
              const unsigned int faces[], std::string color, std::string spec,
              std::string emissive, std::string normal);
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
  initProgramPack(disney, vertexShader.c_str(), fragmentShader.c_str());
  vertexShader = std::string(SHADERS_PATH) + "/blinn-phong.vert";
  fragmentShader = std::string(SHADERS_PATH) + "/blinn-phong.frag";
  initProgramPack(blinnPhong, vertexShader.c_str(), fragmentShader.c_str());

  initMesh(meshCube, cubeNVertex, cubeNTriangleIndex, cubeVertexPos,
           cubeVertexColor, cubeVertexNormal, cubeVertexTexCoord,
           cubeVertexTangent, cubeTriangleIndex, "color2.png", "specMap.png",
           "emissive.png", "normal.png");

  cube1.mesh = &meshCube;
  cube2.mesh = &meshCube;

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
    glfwWindowHint(GLFW_SAMPLES, MSAA_SAMPLES);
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

  glEnable(GL_MULTISAMPLE);

  setProjMat();
  setViewMat();
}
void destroy() {
  meshCube.destroy();

  disney.destroy();
  blinnPhong.destroy();

  glfwDestroyWindow(window);
  glfwTerminate();
}
void initProgramPack(ProgramPack &pack, const char *vname, const char *fname) {
  pack.vshader = loadShader(vname, GL_VERTEX_SHADER);
  pack.fshader = loadShader(fname, GL_FRAGMENT_SHADER);

  pack.program = glCreateProgram();

  glAttachShader(pack.program, pack.vshader);
  glAttachShader(pack.program, pack.fshader);
  glLinkProgram(pack.program);

  int linked;
  glGetProgramiv(pack.program, GL_LINK_STATUS, &linked);
  if (!linked) {
    // Calculamos una cadena de error
    GLint logLen;
    glGetProgramiv(pack.program, GL_INFO_LOG_LENGTH, &logLen);
    char *logString = new char[logLen];
    glGetProgramInfoLog(pack.program, logLen, NULL, logString);
    std::cout << "Error: " << logString << std::endl;
    delete[] logString;
    glDeleteProgram(pack.program);
    pack.program = 0;
    exit(-1);
  }

  // Uniforms
  pack.uNormalMat = glGetUniformLocation(pack.program, "normal");
  pack.uModelViewMat = glGetUniformLocation(pack.program, "modelView");
  pack.uModelViewProjMat = glGetUniformLocation(pack.program, "modelViewProj");
  pack.uLightPosition = glGetUniformLocation(pack.program, "lightPosition");
  pack.uLightIntensity = glGetUniformLocation(pack.program, "lightIntensity");

  pack.uColorTex = glGetUniformLocation(pack.program, "colorTex");
  pack.uSpecularTex = glGetUniformLocation(pack.program, "specularTex");
  pack.uEmiTex = glGetUniformLocation(pack.program, "emiTex");
  pack.uNormalTex = glGetUniformLocation(pack.program, "normalTex");
}
void initMesh(MeshObject &mesh, const int N_VERTEX, const int N_FACES,
              const float vPos[], const float vColor[], const float vNormal[],
              const float vTexCoor[], const float vTang[],
              const unsigned int faces[], std::string color, std::string spec,
              std::string emissive, std::string normal) {
  mesh.N_VERTEX = N_VERTEX;
  mesh.N_FACES = N_FACES;

  glGenVertexArrays(1, &mesh.vao);
  glBindVertexArray(mesh.vao);

  auto createVertexBuffer = [&](unsigned int &buffer, int size, int attrIndex,
                                const float data[]) {
    glGenBuffers(1, &buffer);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);
    glBufferData(GL_ARRAY_BUFFER, N_VERTEX * sizeof(float) * size, data,
                 GL_STATIC_DRAW);
    glVertexAttribPointer(attrIndex, size, GL_FLOAT, GL_FALSE, 0, (void *)0);
    glEnableVertexAttribArray(attrIndex);
  };

  createVertexBuffer(mesh.posVBO, 3, 0, vPos);
  createVertexBuffer(mesh.colorVBO, 3, 1, vColor);
  createVertexBuffer(mesh.normalVBO, 3, 2, vNormal);
  createVertexBuffer(mesh.texCoordVBO, 2, 3, vTexCoor);
  createVertexBuffer(mesh.tangentVBO, 3, 4, vTang);

  glGenBuffers(1, &mesh.triangleIndexVBO);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, mesh.triangleIndexVBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, N_FACES * sizeof(unsigned int) * 3,
               faces, GL_STATIC_DRAW);

  std::string cPath = std::string(TEXTURES_PATH) + "/" + color;
  std::string sPath = std::string(TEXTURES_PATH) + "/" + spec;
  std::string ePath = std::string(TEXTURES_PATH) + "/" + emissive;
  std::string nPath = std::string(TEXTURES_PATH) + "/" + normal;
  mesh.colorTexId = loadTex(cPath.c_str());
  mesh.specularTexId = loadTex(sPath.c_str());
  mesh.emiTexId = loadTex(ePath.c_str());
  mesh.normalTexId = loadTex(nPath.c_str());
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

void changeTexFiltering(unsigned int tex, bool minLinear, bool maxLinear,
                        bool mipLinear) {
  glBindTexture(GL_TEXTURE_2D, tex);
  int min;
  if (minLinear && mipLinear) {
    min = GL_LINEAR_MIPMAP_LINEAR;
  } else if (minLinear & !minLinear) {
    min = GL_LINEAR_MIPMAP_NEAREST;
  } else if (!minLinear && minLinear) {
    min = GL_NEAREST_MIPMAP_LINEAR;
  } else {
    min = GL_NEAREST_MIPMAP_NEAREST;
  }
  glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, min);
  glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER,
                  maxLinear ? GL_LINEAR : GL_NEAREST);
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

  // Activate anisotropy
  float aniso = 0.0f;
  glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY, &aniso);
  glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY, aniso);

  return texId;
}

void drawObj(Object &obj, ProgramPack &pack) {
  glUseProgram(pack.program);

  // Texturas
  if (pack.uColorTex != -1) {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, obj.mesh->colorTexId);
    glUniform1i(pack.uColorTex, 0);
  }
  if (pack.uSpecularTex != -1) {
    glActiveTexture(GL_TEXTURE0 + 1);
    glBindTexture(GL_TEXTURE_2D, obj.mesh->specularTexId);
    glUniform1i(pack.uSpecularTex, 1);
  }
  if (pack.uEmiTex != -1) {
    glActiveTexture(GL_TEXTURE0 + 2);
    glBindTexture(GL_TEXTURE_2D, obj.mesh->emiTexId);
    glUniform1i(pack.uEmiTex, 2);
  }
  if (pack.uNormalTex != -1) {
    glActiveTexture(GL_TEXTURE0 + 3);
    glBindTexture(GL_TEXTURE_2D, obj.mesh->normalTexId);
    glUniform1i(pack.uNormalTex, 3);
  }

  glm::mat4 modelView = view * obj.model;
  glm::mat4 modelViewProj = proj * view * obj.model;
  glm::mat4 normal = glm::transpose(glm::inverse(modelView));
  if (pack.uModelViewMat != -1)
    glUniformMatrix4fv(pack.uModelViewMat, 1, GL_FALSE, &(modelView[0][0]));
  if (pack.uModelViewProjMat != -1)
    glUniformMatrix4fv(pack.uModelViewProjMat, 1, GL_FALSE,
                       &(modelViewProj[0][0]));
  if (pack.uNormalMat != -1)
    glUniformMatrix4fv(pack.uNormalMat, 1, GL_FALSE, &(normal[0][0]));
  if (pack.uLightPosition != -1) {
    glm::vec3 light_pos_transformed = view * glm::vec4(light_pos, 1.0);
    glUniform3f(pack.uLightPosition, light_pos_transformed.x,
                light_pos_transformed.y, light_pos_transformed.z);
  }
  if (pack.uLightIntensity != -1)
    glUniform1f(pack.uLightIntensity, light_intensity);

  glBindVertexArray(obj.mesh->vao);
  glDrawElements(GL_TRIANGLES, obj.mesh->N_FACES * 3, GL_UNSIGNED_INT,
                 (void *)0);
}

void renderFunc() {
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  drawObj(cube1, disney);
  drawObj(cube2, blinnPhong);
}
void idleFunc() {
  cube1.model = glm::mat4(1.0f);
  static float angle = 0.0f;
  angle = (angle > 3.141592f * 2.0f) ? 0 : angle + 0.01f;
  cube1.model = glm::rotate(cube1.model, angle, glm::vec3(1.0f, 1.0f, 0.0f));
  //cube1.model = glm::scale(cube1.model, glm::vec3(50.0f));
  //cube1.model = glm::translate(cube1.model, glm::vec3(0.0f, -1.03, 0.2f));

  cube2.model = glm::mat4(1.0f);
  cube2.model = glm::rotate(cube2.model, angle, glm::vec3(0.0f, 1.0f, 0.0f));
  cube2.model = glm::translate(cube2.model, glm::vec3(5, 0, 0));
  cube2.model = glm::rotate(cube2.model, 2.0f * angle, glm::vec3(0, 1, 0));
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
  bool text_filter_changed = false;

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
  case 'b':
    minLinear = !minLinear;
    text_filter_changed |= true;
    break;
  case 'n':
    maxLinear = !minLinear;
    text_filter_changed |= true;
    break;
  case 'm':
    mipLinear = !minLinear;
    text_filter_changed |= true;
    break;
  }

  if (cam_moved)
    setViewMat();
  if (light_moved)
    std::cout << "Light: " << light_pos.x << "," << light_pos.y << ","
              << light_pos.z << " Intensity:" << light_intensity << std::endl;
  if(text_filter_changed){
      changeTexFiltering(meshCube.colorTexId, minLinear, maxLinear, mipLinear);
      changeTexFiltering(meshCube.specularTexId, minLinear, maxLinear, mipLinear);
      changeTexFiltering(meshCube.emiTexId, minLinear, maxLinear, mipLinear);
      changeTexFiltering(meshCube.normalTexId, minLinear, maxLinear, mipLinear);
  }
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
