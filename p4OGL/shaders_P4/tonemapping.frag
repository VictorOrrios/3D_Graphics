#version 330 core

//Color de salida
out vec4 outColor;
//Variables Variantes
in vec2 texCoord;
//Texturas
uniform sampler2D colorTex;
uniform sampler2D depthTex;
// Params
uniform int toneMappingMode;
uniform float toneMappingFloat;

vec3 reinhard(vec3 color) {
    return color / (1.0 + color);
}

vec3 ACES(vec3 color) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;

    return clamp(
        (color * (a * color + b)) /
            (color * (c * color + d) + e),
        0.0, 1.0
    );
}

vec3 uncharted2(vec3 color) {
    const float A = 0.15;
    const float B = 0.50;
    const float C = 0.10;
    const float D = 0.20;
    const float E = 0.02;
    const float F = 0.30;

    return ((color * (A * color + C * B) + D * E) /
        (color * (A * color + B) + D * F))
        - E / F;
}

vec3 filmic(vec3 color) {
    color = max(vec3(0.0), color - 0.004);

    return (color * (6.2 * color + 0.5)) /
        (color * (6.2 * color + 1.7) + 0.06);
}

vec3 exposureMapping(vec3 color) {
    return vec3(1.0) - exp(-color * toneMappingFloat);
}

vec3 gammaCorrection(vec3 color) {
    return pow(max(color, vec3(0.0)),
        vec3(1.0 / max(toneMappingFloat, 0.001)));
}

vec3 grayscale(vec3 color) {
    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    return vec3(luminance);
}

vec3 negative(vec3 color) {
    return vec3(1.0) - color;
}

vec3 toneMapping(vec3 color) {
    switch (toneMappingMode) {
        case 0:
        return color;
        case 1:
        return reinhard(color);
        case 2:
        return ACES(color);
        case 3:
        return exposureMapping(color);
        case 4:
        return uncharted2(color);
        case 5:
        return gammaCorrection(color);
        case 6:
        return grayscale(color);
        case 7:
        return filmic(color);
        case 8:
        return negative(color);
        default:
        return color;
    }
}

void main() {
    vec4 color = texture(colorTex, texCoord);

    vec3 mappedColor = toneMapping(color.rgb);

    outColor = vec4(mappedColor, color.a);
}
