#version 330 core

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inColor;
layout(location = 2) in vec3 inNormal;
layout(location = 3) in vec2 inTexCoord;
layout(location = 4) in vec3 inTangent;

uniform mat4 modelViewProj;
uniform mat4 modelView;
uniform mat4 normal;

out vec3 vPos;
out vec3 vNormal;
out vec2 vTexCoord;
out vec3 vTangent;

void main() {
	vPos = (modelView * vec4(inPos, 1.0)).xyz;
	vNormal = normalize((normal * vec4(inNormal, 0.0)).xyz);
	vTexCoord = inTexCoord;
	vTangent = normalize((normal * vec4(inTangent, 0.0)).xyz);

	gl_Position = modelViewProj * vec4(inPos, 1.0);
}
