#version 330 core

//Color de salida
out vec4 outColor;
//Variables Variantes
in vec2 texCoord;
//Texturas
uniform sampler2D colorTex;
uniform sampler2D depthTex;

const float focalDistance = -25.0;
const float maxDistanceFactor = 1.0 / 5.0;

void main() {
    //Sería más rápido utilizar una variable uniform
    //el tamaño de la textura.
    /*
    vec2 ts = vec2(1.0) / vec2(textureSize(colorTex, 0));
    float dof = abs(texture(vertexTex, texCoord).z - focalDistance)
            * maxDistanceFactor;
    dof = clamp(dof, 0.0, 1.0);
    dof *= dof;
    vec4 color = vec4(0.0);
    for (uint i = 0u; i < MASK_SIZE; i++) {
        vec2 iidx = texCoord + ts * texIdx[i] * dof;
        color += texture(colorTex, iidx, 0.0) * mask[i];
    }
    outColor = color;
    */
    outColor = texture(colorTex, texCoord, 0.0)+vec4(0.2,0.2,0.2,0.0);
}
