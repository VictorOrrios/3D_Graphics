#version 330 core

//Color de salida
out vec4 outColor;
//Variables Variantes
in vec2 texCoord;
//Texturas
uniform sampler2D colorTex;
uniform sampler2D depthTex;
// Params
uniform float luminanceThreshold;

// From: https://en.wikipedia.org/wiki/Relative_luminance
float luminance(vec3 rgb) {
    return 0.2126 * rgb.r + 0.7152 * rgb.g + 0.0722 * rgb.b;
}

void main() {
    vec3 col = texture(colorTex,texCoord).rgb;
    float lum = luminance(col);
    if(lum>luminanceThreshold){
        outColor = vec4(col,1);
    }else{
        outColor = vec4(0,0,0,1);
    }
}
