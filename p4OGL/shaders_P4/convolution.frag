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
uniform float focalDistance;
uniform int maskSize;
uniform vec2 texIdx[MAX_MASK_SIZE];
uniform float mask[MAX_MASK_SIZE];

float LinearizeDepth(float depth) {
    float z = depth * 2.0 - 1.0;

    return -(2.0 * nearPlane * farPlane) /
        (farPlane + nearPlane - z * (farPlane - nearPlane));
}

void main() {
    if (focalDistance > 0.0) {
        vec2 ts = vec2(1.0) / vec2(textureSize(colorTex, 0));
        vec4 color = vec4(0.0);
        for (int i = 0; i < maskSize; i++)
        {
            vec2 iidx = texCoord + ts * texIdx[i];
            color += texture(colorTex, iidx, 0.0) * mask[i];
        }
        outColor = color;
        outColor = vec4(vec3(float(maskSize)/11),1.0);
    } else {
        float depth = texture(depthTex, texCoord).r;
        depth = LinearizeDepth(depth);

        vec2 ts = vec2(1.0) / vec2(textureSize(colorTex, 0));
        float dof = abs(depth - focalDistance)
                * maxDistanceFactor;
        dof = clamp(dof, 0.0, 1.0);
        dof *= dof;
        vec4 color = vec4(0.0);
        for (int i = 0; i < maskSize; i++) {
            vec2 iidx = texCoord + ts * texIdx[i] * dof;
            color += texture(colorTex, iidx, 0.0) * mask[i];
        }
        outColor = color;
    }
}
