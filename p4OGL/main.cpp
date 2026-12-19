#include <IGL/BOX.h>
#include <IGL/PLANE.h>
#include <IGL/auxiliar.h>

#include <glad/gl.h>
#include <map>
#include <string>
#include <vector>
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
int window_width = 500;
int window_height = 500;

// Matrices
glm::mat4 proj = glm::mat4(1.0f);
glm::mat4 view = glm::mat4(1.0f);
glm::mat4 model = glm::mat4(1.0f);

//////////////////////////////////////////////////////////////
// Variables to access OpenGL Objects
//////////////////////////////////////////////////////////////
enum PPEffect {
  NONE = 0,
  CONVOLUTION,
  TONEMAPING,
  DOF,
  SEPARABLE_GAUSS,
  BLOOM,
  _SIZE_PPE
};
const std::string PPEfectName[] = {
    "None",           "Convolution",          "Tone mapping",
    "Depth of field", "Separable gauss blur", "Bloom"};

const std::vector<std::string> ToneMappingNames = {
    "None",        "Reinhard",         "ACES film", "Exposure Mapping",
    "Uncharted 2", "Gamma Correction", "Grayscale", "Filmic",
    "Negative"};

struct PPRasterProgram {
  unsigned int vshader;
  unsigned int fshader;
  unsigned int program;
  unsigned int inPosPP;
  unsigned int uColorTexPP;
  unsigned int uDepthTexPP;
  void destroy() {
    glDetachShader(program, vshader);
    glDetachShader(program, fshader);
    glDeleteShader(vshader);
    glDeleteShader(fshader);
    glDeleteProgram(program);
  }
};

struct RenderFBO {
  unsigned int renderFBO;
  unsigned int colorBuffTexId;
  unsigned int depthBuffTexId;
  void destroy() {
    glDeleteFramebuffers(1, &renderFBO);
    glDeleteTextures(1, &colorBuffTexId);
    glDeleteTextures(1, &depthBuffTexId);
  }
};
struct FBO {
  unsigned int fbo;
  unsigned int colorBuffTexId;
  void destroy() {
    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &colorBuffTexId);
  }
};
struct ConvMask {
  std::string name;
  int size;
  std::vector<float> mask;
  std::vector<glm::vec2> texId;
};

const int MSAA_SAMPLES = 8;
const int MAX_MASK_SIZE = 121;
float angle = 0.0f;

// Postprocessing
PPRasterProgram tonemapping;
PPRasterProgram convolution;
PPRasterProgram bloom;

unsigned int uToneMappingMode;
unsigned int uToneMappingFloat;
unsigned int uFocalDistance;
unsigned int uMaskSize;
unsigned int uTexIdx;
unsigned int uMask;
unsigned int uLuminanceThreshold;
std::vector<ConvMask> convMask;
std::vector<ConvMask> separableConvMask;
int verticalMaskOffset = 5;

RenderFBO renderTargetMSAA, renderTargetNormal;
std::vector<FBO> ppFBOs(3);
std::vector<PPEffect> ppPipeline(9, PPEffect::NONE);
std::vector<int> ppPipelinParam1(9, 0);
std::vector<float> ppPipelinParam2(9, 0.0);
int currentFBO = 0;

float motionBlurParam = 1.0;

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

// Uniform matrix ID variables
int uModelViewMat;
int uModelViewProjMat;
int uNormalMat;

// Uniform texture ID variables
int uColorTex;
int uSpecularTex;
int uEmiTex;

// Attributes
int inPos;
int inColor;
int inNormal;
int inTexCoord;

//////////////////////////////////////////////////////////////
// Auxiliar functions
//////////////////////////////////////////////////////////////

// CB declaration
// renderFunc and idleFunc are called from the render loop; the rest are
// registered in GLFW, hence their signatures
void renderFunc();
void idleFunc();
void resizeFunc(GLFWwindow *w, int width, int height);
void resizeRenderFBOs(unsigned int w, unsigned int h);
void resizePPFBOs(unsigned int w, unsigned int h);
void blitFBO(const int source, const int destination);
void keyboardFunc(GLFWwindow *w, unsigned int codepoint);
void mouseFunc(GLFWwindow *w, int button, int action, int mods);

void renderCube();

// Initialization and destruction functions
void initContext(int argc, char **argv);
void initOGL();
void initShaderFw(const char *vname, const char *fname);
void initShaderPostprocessing(PPRasterProgram &ppp, const char *vname,
                              const char *fname);
void initObj();
void initPlane();
void initRenderFBO(RenderFBO &fbo);
void initFBO(FBO &fbo);
void initConvolutionMasks();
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

  initConvolutionMasks();
  initContext(argc, argv);
  initOGL();
  std::string vertexShader = std::string(SHADERS_PATH) + "/fwRendering.v2.vert";
  std::string fragmentShader =
      std::string(SHADERS_PATH) + "/fwRendering.v2.frag";
  initShaderFw(vertexShader.c_str(), fragmentShader.c_str());

  std::string vertexShaderPP =
      std::string(SHADERS_PATH) + "/postProcessing.v2.vert";

  std::string fragmentShaderPP =
      std::string(SHADERS_PATH) + "/convolution.frag";
  initShaderPostprocessing(convolution, vertexShaderPP.c_str(),
                           fragmentShaderPP.c_str());

  fragmentShaderPP = std::string(SHADERS_PATH) + "/tonemapping.frag";
  initShaderPostprocessing(tonemapping, vertexShaderPP.c_str(),
                           fragmentShaderPP.c_str());

  fragmentShaderPP = std::string(SHADERS_PATH) + "/bloom.frag";
  initShaderPostprocessing(bloom, vertexShaderPP.c_str(),
                           fragmentShaderPP.c_str());

  initObj();

  // Init PostProcessing
  initPlane();
  initRenderFBO(renderTargetMSAA);
  initRenderFBO(renderTargetNormal);
  for (auto &fbo : ppFBOs)
    initFBO(fbo);

  resizeRenderFBOs(SCREEN_SIZE);
  resizePPFBOs(SCREEN_SIZE);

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
  glDeleteShader(vshader);
  glDeleteShader(fshader);
  glDeleteProgram(program);

  tonemapping.destroy();
  convolution.destroy();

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

  renderTargetMSAA.destroy();
  renderTargetNormal.destroy();
  for (auto &fbo : ppFBOs)
    fbo.destroy();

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

void initShaderPostprocessing(PPRasterProgram &ppp, const char *vname,
                              const char *fname) {

  ppp.vshader = loadShader(vname, GL_VERTEX_SHADER);
  ppp.fshader = loadShader(fname, GL_FRAGMENT_SHADER);
  ppp.program = glCreateProgram();

  glAttachShader(ppp.program, ppp.vshader);
  glAttachShader(ppp.program, ppp.fshader);

  glBindAttribLocation(ppp.program, 0, "inPos");

  glLinkProgram(ppp.program);
  int linked;
  glGetProgramiv(ppp.program, GL_LINK_STATUS, &linked);
  if (!linked) {
    // Calculamos una cadena de error
    GLint logLen;
    glGetProgramiv(ppp.program, GL_INFO_LOG_LENGTH, &logLen);

    char *logString = new char[logLen];
    glGetProgramInfoLog(ppp.program, logLen, NULL, logString);
    std::cout << "Error: " << logString << std::endl;
    delete[] logString;

    glDeleteProgram(ppp.program);
    ppp.program = 0;
    exit(-1);
  }

  ppp.inPosPP = glGetAttribLocation(ppp.program, "inPos");
  ppp.uColorTexPP = glGetUniformLocation(ppp.program, "colorTex");
  ppp.uDepthTexPP = glGetUniformLocation(ppp.program, "depthTex");

  auto uLoc = glGetUniformLocation(ppp.program, "focalDistance");
  if (uLoc != -1)
    uFocalDistance = uLoc;
  uLoc = glGetUniformLocation(ppp.program, "toneMappingMode");
  if (uLoc != -1)
    uToneMappingMode = uLoc;
  uLoc = glGetUniformLocation(ppp.program, "toneMappingFloat");
  if (uLoc != -1)
    uToneMappingFloat = uLoc;
  uLoc = glGetUniformLocation(ppp.program, "maskSize");
  if (uLoc != -1)
    uMaskSize = uLoc;
  uLoc = glGetUniformLocation(ppp.program, "texIdx");
  if (uLoc != -1)
    uTexIdx = uLoc;
  uLoc = glGetUniformLocation(ppp.program, "mask");
  if (uLoc != -1)
    uMask = uLoc;
  uLoc = glGetUniformLocation(ppp.program, "luminanceThreshold");
  if (uLoc != -1)
    uLuminanceThreshold = uLoc;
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

  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, 0);
  glEnableVertexAttribArray(0);
}

void initRenderFBO(RenderFBO &fbo) {
  glGenFramebuffers(1, &fbo.renderFBO);
  glGenTextures(1, &fbo.colorBuffTexId);
  glGenTextures(1, &fbo.depthBuffTexId);
}
void initFBO(FBO &fbo) {
  glGenFramebuffers(1, &fbo.fbo);
  glGenTextures(1, &fbo.colorBuffTexId);
}

void initConvolutionMasks() {
  auto createMask =
      [&](const std::string &name, int width, int height,
          const std::function<float(glm::vec2, int, int, int)> &weightFunction,
          bool normalize = true, std::vector<ConvMask> &vector = convMask) {
        ConvMask m;
        m.name = name;
        m.size = width * height;

        m.mask.resize(m.size);
        m.texId.resize(m.size);

        const int rx = width / 2;
        const int ry = height / 2;

        float sum = 0.0f;
        int index = 0;

        for (int y = 0; y < height; ++y) {
          for (int x = 0; x < width; ++x) {
            glm::vec2 offset(static_cast<float>(x - rx),
                             static_cast<float>(y - ry));

            float weight = weightFunction(offset, x, y, index);

            m.mask[index] = weight;
            m.texId[index] = offset;

            sum += weight;
            ++index;
          }
        }

        if (normalize && std::abs(sum) > 0.000001f) {
          for (int i = 0; i < m.size; ++i)
            m.mask[i] /= sum;
        }

        vector.push_back(std::move(m));
      };

  // Identity
  createMask("Identity", 1, 1,
             [](glm::vec2 p, int x, int y, int index) { return 1.0f; });

  // =====================================================
  // BLUR FILTERS
  // =====================================================

  auto gaussLamda = [](glm::vec2 p, int x, int y, int index) {
    float sigma = 1.0f;
    float d2 = p.x * p.x + p.y * p.y;
    return std::exp(-d2 / (2.0f * sigma * sigma));
  };

  auto gaussLamdaHard = [](glm::vec2 p, int x, int y, int index) {
    float sigma = 3.0f;
    float d2 = p.x * p.x + p.y * p.y;
    return std::exp(-d2 / (2.0f * sigma * sigma));
  };

  auto boxLambda = [](glm::vec2 p, int x, int y, int index) { return 1.0; };

  // =====================================================
  // BLURS
  // =====================================================

  for (int i = 3; i < 12; i += 2)
    createMask("Gaussian Blur " + std::to_string(i) + "x" + std::to_string(i),
               i, i, gaussLamda);

  for (int i = 3; i < 12; i += 2)
    createMask("Box Blur " + std::to_string(i) + "x" + std::to_string(i), i, i,
               boxLambda);

  createMask("Horizontal 11x1", 11, 1,
             [](glm::vec2 p, int x, int y, int index) {
               return p.y == 0.0f ? 1.0f : 0.0f;
             });

  createMask("Vertical 1x11", 1, 11, [](glm::vec2 p, int x, int y, int index) {
    return p.x == 0.0f ? 1.0f : 0.0f;
  });

  createMask("Diagonal 11x11", 11, 11,
             [](glm::vec2 p, int x, int y, int index) {
               return std::abs(p.x - p.y) < 0.5f ? 1.0f : 0.0f;
             });

  // =====================================================
  // Sharpen
  // =====================================================

  createMask(
      "Sharpen", 3, 3,
      [](glm::vec2 p, int x, int y, int index) {
        if (p.x == 0.0f && p.y == 0.0f)
          return 5.0f;

        if (std::abs(p.x) + std::abs(p.y) == 1.0f)
          return -1.0f;

        return 0.0f;
      },
      false);

  createMask(
      "Strong Sharpen", 3, 3,
      [](glm::vec2 p, int x, int y, int index) {
        if (p.x == 0.0f && p.y == 0.0f)
          return 9.0f;

        return -1.0f;
      },
      false);

  createMask(
      "High Pass", 3, 3,
      [](glm::vec2 p, int x, int y, int index) {
        if (p.x == 0.0f && p.y == 0.0f)
          return 8.0f;
        return -1.0f;
      },
      false);

  // =====================================================
  // EDGE DETECTION
  // =====================================================

  createMask(
      "Sobel X", 3, 3,
      [](glm::vec2 p, int x, int y, int index) {
        const float kernel[3][3] = {{-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1}};
        return kernel[y][x];
      },
      false);

  createMask(
      "Sobel Y", 3, 3,
      [](glm::vec2 p, int x, int y, int index) {
        const float kernel[3][3] = {{-1, -2, -1}, {0, 0, 0}, {1, 2, 1}};
        return kernel[y][x];
      },
      false);

  createMask(
      "Laplacian 8", 3, 3,
      [](glm::vec2 p, int x, int y, int index) {
        if (p.x == 0.0f && p.y == 0.0f)
          return 8.0f;
        return -1.0f;
      },
      false);

  // =====================================================
  // STYLE
  // =====================================================

  createMask(
      "Emboss", 3, 3,
      [](glm::vec2 p, int x, int y, int index) {
        const float kernel[3][3] = {{-2, -1, 0}, {-1, 1, 1}, {0, 1, 2}};
        return kernel[y][x];
      },
      false);

  createMask(
      "Outline", 3, 3,
      [](glm::vec2 p, int x, int y, int index) {
        if (p.x == 0.0f && p.y == 0.0f)
          return -8.0f;
        return 1.0f;
      },
      false);

  // =====================================================
  // Separable gauss blur
  // =====================================================

  for (int i = 3; i < 18; i += 2)
    createMask("Horizontal gaussian Blur " + std::to_string(i) + "x1", i, 1,
               gaussLamdaHard, true, separableConvMask);

  // Save offset
  verticalMaskOffset = separableConvMask.size();

  for (int i = 3; i < 18; i += 2)
    createMask("Vertical gaussian Blur 1x" + std::to_string(i), 1, i,
               gaussLamdaHard, true, separableConvMask);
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

void usePPEfect(const PPEffect effect, const int ppIndex, int outFBO,
                int colorTex, bool alternative = false) {

  PPRasterProgram ppp;
  switch (effect) {
  case _SIZE_PPE:
  case NONE:
    return;
    break;
  case TONEMAPING:
    ppp = tonemapping;
    break;
  case CONVOLUTION:
  case SEPARABLE_GAUSS:
  case DOF:
    ppp = convolution;
    break;
  case BLOOM:
    ppp = bloom;
    break;
  }

  glBindFramebuffer(GL_FRAMEBUFFER, outFBO);
  glUseProgram(ppp.program);

  glDisable(GL_CULL_FACE);
  glDisable(GL_DEPTH_TEST);

  if (ppp.uColorTexPP != -1) {
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, colorTex);
    glUniform1i(ppp.uColorTexPP, 0);
  }

  if (ppp.uDepthTexPP != -1) {
    glActiveTexture(GL_TEXTURE0 + 1);
    glBindTexture(GL_TEXTURE_2D, renderTargetNormal.depthBuffTexId);
    glUniform1i(ppp.uDepthTexPP, 1);
  }

  if (effect == PPEffect::TONEMAPING && uToneMappingMode != -1) {
    glUniform1i(uToneMappingMode, ppPipelinParam1[ppIndex]);
    glUniform1f(uToneMappingFloat, ppPipelinParam2[ppIndex]);
  }

  if (effect == PPEffect::DOF && uFocalDistance != -1)
    glUniform1f(uFocalDistance, ppPipelinParam2[ppIndex]);

  if (effect == PPEffect::DOF || effect == PPEffect::CONVOLUTION ||
      effect == PPEffect::SEPARABLE_GAUSS) {
    int idx = ppPipelinParam1[ppIndex];
    if (alternative)
      idx += verticalMaskOffset;
    ConvMask mask = convMask[idx];
    if (effect == PPEffect::SEPARABLE_GAUSS) {
      mask = separableConvMask[idx];
    }
    if (uMaskSize != -1)
      glUniform1i(uMaskSize, mask.size);
    if (uMask != -1)
      glUniform1fv(uMask, mask.size, mask.mask.data());
    if (uTexIdx != -1)
      glUniform2fv(uTexIdx, mask.size, &mask.texId[0].x);

    if (uFocalDistance != -1)
      glUniform1f(uFocalDistance,
                  effect == PPEffect::DOF ? ppPipelinParam2[ppIndex] : 1.0);
  }

  if (effect == PPEffect::BLOOM)
    glUniform1f(uLuminanceThreshold, ppPipelinParam2[ppIndex]);

  glBindVertexArray(planeVAO);
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void renderFunc() {
  glBindFramebuffer(GL_FRAMEBUFFER, renderTargetMSAA.renderFBO);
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

  glEnable(GL_BLEND);
  glEnable(GL_BLEND);
  glBlendEquation(GL_FUNC_ADD);
  glBlendFunc(GL_CONSTANT_ALPHA, GL_ONE_MINUS_CONSTANT_ALPHA);
  glBlendColor(0.0f, 0.0f, 0.0f, motionBlurParam);

  blitFBO(renderTargetMSAA.renderFBO, renderTargetNormal.renderFBO);

  blitFBO(renderTargetNormal.renderFBO, ppFBOs[currentFBO].fbo);

  const int numFBO = ppFBOs.size();

  for (int i = 0; i < ppPipeline.size(); i++) {
    auto &effect = ppPipeline[i];
    if (effect == PPEffect::NONE)
      continue;

    int current = currentFBO;
    int next = (currentFBO + 1) % numFBO;
    int prev = (currentFBO + 2) % numFBO;

    if (effect == PPEffect::SEPARABLE_GAUSS) {
      usePPEfect(PPEffect::SEPARABLE_GAUSS, i, ppFBOs[next].fbo,
                 ppFBOs[current].colorBuffTexId, false);
      usePPEfect(PPEffect::SEPARABLE_GAUSS, i, ppFBOs[current].fbo,
                 ppFBOs[next].colorBuffTexId, true);
    } else if (effect == PPEffect::BLOOM) {
      usePPEfect(PPEffect::BLOOM, i, ppFBOs[next].fbo,
                 ppFBOs[current].colorBuffTexId, false);
      usePPEfect(PPEffect::SEPARABLE_GAUSS, i, ppFBOs[prev].fbo,
                 ppFBOs[next].colorBuffTexId, false);
      glEnable(GL_BLEND);
      glBlendEquation(GL_FUNC_ADD);
      glBlendFunc(GL_ONE, GL_ONE);
      usePPEfect(PPEffect::SEPARABLE_GAUSS, i, ppFBOs[current].fbo,
                 ppFBOs[prev].colorBuffTexId, true);
      glDisable(GL_BLEND);
    } else {
      usePPEfect(ppPipeline[i], i, ppFBOs[next].fbo,
                 ppFBOs[current].colorBuffTexId);
    }

    if (effect != PPEffect::SEPARABLE_GAUSS && effect != PPEffect::BLOOM) {
      currentFBO = next;
    }
  }

  blitFBO(ppFBOs[currentFBO].fbo, 0);

  glEnable(GL_CULL_FACE);
  glEnable(GL_DEPTH_TEST);
  glDisable(GL_BLEND);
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
  window_width = width;
  window_height = height;
  glViewport(0, 0, width, height);
  resizeRenderFBOs(width, height);
  resizePPFBOs(width, height);
}

void resizeRenderFBOs(unsigned int w, unsigned int h) {
  glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, renderTargetMSAA.colorBuffTexId);
  glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, MSAA_SAMPLES, GL_RGBA8, w,
                          h, GL_TRUE);

  glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, renderTargetMSAA.depthBuffTexId);
  glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, MSAA_SAMPLES,
                          GL_DEPTH_COMPONENT24, w, h, GL_TRUE);

  glBindFramebuffer(GL_FRAMEBUFFER, renderTargetMSAA.renderFBO);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                         GL_TEXTURE_2D_MULTISAMPLE,
                         renderTargetMSAA.colorBuffTexId, 0);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                         GL_TEXTURE_2D_MULTISAMPLE,
                         renderTargetMSAA.depthBuffTexId, 0);

  const GLenum buffs[] = {GL_COLOR_ATTACHMENT0};
  glDrawBuffers(1, buffs);

  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    std::cerr << "Error configurando el render FBO msaa" << std::endl;
    exit(-1);
  }

  glBindTexture(GL_TEXTURE_2D, renderTargetNormal.colorBuffTexId);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_FLOAT, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);

  glBindTexture(GL_TEXTURE_2D, renderTargetNormal.depthBuffTexId);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, w, h, 0,
               GL_DEPTH_COMPONENT, GL_UNSIGNED_BYTE, NULL);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

  glBindFramebuffer(GL_FRAMEBUFFER, renderTargetNormal.renderFBO);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                         renderTargetNormal.colorBuffTexId, 0);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
                         renderTargetNormal.depthBuffTexId, 0);

  glDrawBuffers(1, buffs);
  if (GL_FRAMEBUFFER_COMPLETE != glCheckFramebufferStatus(GL_FRAMEBUFFER)) {
    std::cerr << "Error configurando el render FBO normal" << std::endl;
    exit(-1);
  }

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, 0);
}

void resizePPFBOs(unsigned int w, unsigned int h) {
  for (auto &fbo : ppFBOs) {
    glBindTexture(GL_TEXTURE_2D, fbo.colorBuffTexId);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);

    glBindFramebuffer(GL_FRAMEBUFFER, fbo.fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                           fbo.colorBuffTexId, 0);

    const GLenum buffs[1] = {GL_COLOR_ATTACHMENT0};
    glDrawBuffers(1, buffs);
    if (GL_FRAMEBUFFER_COMPLETE != glCheckFramebufferStatus(GL_FRAMEBUFFER)) {
      std::cerr << "Error configurando el postprocesing FBO normal"
                << std::endl;
      exit(-1);
    }
  }
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, 0);
}

void blitFBO(const int source, const int destination) {
  glBindFramebuffer(GL_READ_FRAMEBUFFER, source);
  glBindFramebuffer(GL_DRAW_FRAMEBUFFER, destination);

  glBlitFramebuffer(0, 0, window_width, window_height, 0, 0, window_width,
                    window_height, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT,
                    GL_NEAREST);
}

void idleFunc() { angle = (angle > PI * 2.0f) ? 0 : angle + 0.002f; }

void keyboardFunc(GLFWwindow *w, unsigned int codepoint) {
  // Is this func ugly? Yes
  // Does it work? Also yes
  // Should I clean it up? Noooop

  const std::map<char, int> topRowDic = {
      {'q', 0}, {'w', 1}, {'e', 2}, {'r', 3}, {'t', 4},
      {'y', 5}, {'u', 6}, {'i', 7}, {'o', 8},
  };
  const std::map<char, int> bottomRowDic = {
      {'a', 0}, {'s', 1}, {'d', 2}, {'f', 3}, {'g', 4},
      {'h', 5}, {'j', 6}, {'k', 7}, {'l', 8},
  };

  char key = (char)codepoint;
  int numTouched = -1;
  int topRowTouched = -1;
  int bottomRowTouched = -1;

  if (key == 'm') {
    motionBlurParam = motionBlurParam + 0.05f;
    if (motionBlurParam > 1.0)
      motionBlurParam = 0.0f;
    std::cout << "Motion blur alpha set to " << motionBlurParam << std::endl;
  }

  if (key >= '1' && key <= '9') {
    numTouched = key - '1';
  }

  if (topRowDic.count(key)) {
    topRowTouched = topRowDic.at(key);
  }
  if (bottomRowDic.count(key)) {
    bottomRowTouched = bottomRowDic.at(key);
  }

  if (numTouched != -1) {
    ppPipeline[numTouched] =
        PPEffect((int(ppPipeline[numTouched]) + 1) % int(PPEffect::_SIZE_PPE));

    ppPipelinParam1[numTouched] = 0;

    if (ppPipeline[topRowTouched] == PPEffect::DOF) {
      ppPipelinParam2[numTouched] = -25.0f;
    } else {
      ppPipelinParam2[numTouched] = 0.0f;
    }

    std::cout << "Post processing efect number " << numTouched << " set to "
              << PPEfectName[ppPipeline[numTouched]] << std::endl;
  }

  if (topRowTouched != -1) {
    int &p1 = ppPipelinParam1[topRowTouched];
    if (ppPipeline[topRowTouched] == PPEffect::CONVOLUTION ||
        ppPipeline[topRowTouched] == PPEffect::DOF) {
      p1 = (p1 + 1) % convMask.size();
      std::cout << "Convolution mask of effect " << topRowTouched << " set to "
                << convMask[p1].name << std::endl;
    } else if (ppPipeline[topRowTouched] == PPEffect::SEPARABLE_GAUSS ||
               ppPipeline[topRowTouched] == PPEffect::BLOOM) {
      p1 = (p1 + 1) % verticalMaskOffset;
      std::cout << "Separable convolution mask of effect " << topRowTouched
                << " set to " << separableConvMask[p1].name << " and "
                << separableConvMask[p1 + verticalMaskOffset].name << std::endl;
    } else if (ppPipeline[topRowTouched] == PPEffect::TONEMAPING) {
      p1 = (p1 + 1) % ToneMappingNames.size();
      std::cout << "Tone mapping mode of effect " << topRowTouched << " set to "
                << ToneMappingNames[p1] << std::endl;
    }
  }

  if (bottomRowTouched != -1) {
    float &p2 = ppPipelinParam2[bottomRowTouched];
    if (ppPipeline[bottomRowTouched] == PPEffect::DOF) {
      p2 = glm::mod(p2 - 0.2f, -40.0f);
      std::cout << "Focal distance of effect " << bottomRowTouched << " set to "
                << p2 << std::endl;
    } else if (ppPipeline[bottomRowTouched] == PPEffect::TONEMAPING) {
      p2 = glm::mod(p2 + 0.1f, 4.0f);
      std::cout << "Tone mapping float " << bottomRowTouched << " set to " << p2
                << std::endl;
    } else if (ppPipeline[bottomRowTouched] == PPEffect::BLOOM) {
      p2 = glm::mod(p2 + 0.05f, 1.0f);
      std::cout << "Luminance threshold " << bottomRowTouched << " set to "
                << p2 << std::endl;
    }
  }

  if (numTouched != -1 || topRowTouched != -1 || bottomRowTouched != -1) {

    std::cout << "Effect|Param1|Param2" << std::endl;
    std::cout << "============================" << std::endl;

    for (int idx = 0; idx < ppPipeline.size(); idx++) {

      std::string p1Name, p2Name;

      if (ppPipeline[idx] == PPEffect::CONVOLUTION ||
          ppPipeline[idx] == PPEffect::DOF) {

        p1Name = convMask[ppPipelinParam1[idx]].name;

      } else if (ppPipeline[idx] == PPEffect::SEPARABLE_GAUSS || ppPipeline[idx] == PPEffect::BLOOM) {

        p1Name =
            separableConvMask[ppPipelinParam1[idx]].name + "," +
            separableConvMask[ppPipelinParam1[idx] + verticalMaskOffset].name;

      } else if (ppPipeline[idx] == PPEffect::TONEMAPING) {

        p1Name = ToneMappingNames[ppPipelinParam1[idx]];
      }

      if (ppPipeline[idx] == PPEffect::DOF ||
          ppPipeline[idx] == PPEffect::TONEMAPING ||
          ppPipeline[idx] == PPEffect::BLOOM) {
        p2Name = std::to_string(ppPipelinParam2[idx]);
      }

      std::cout << PPEfectName[ppPipeline[idx]] << "|" << p1Name << "|"
                << p2Name << std::endl;
    }
  }
}
void mouseFunc(GLFWwindow *w, int button, int action, int mods) {}
