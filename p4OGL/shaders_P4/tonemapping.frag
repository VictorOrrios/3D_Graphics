#version 330 core

#define MAX_MASK_SIZE 121u

const float nearPlane = 1.0;
const float farPlane = 50.0;
const float maxDistanceFactor = 1.0 / 5.0;

//Color de salida
out vec4 outColor;
//Variables Variantes
in vec2 texCoord;
//Texturas
uniform sampler2D colorTex;
uniform sampler2D depthTex;
// Params
uniform int toneMappingMode;


void main() {

    outColor = texture(colorTex, texCoord)+vec4(vec3(float(toneMappingMode)/4.0),1.0);

}
