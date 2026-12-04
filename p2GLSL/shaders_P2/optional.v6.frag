// Disney 2012 PBR shader with only diffuse and specular terms
// No sheen, no clearcoat and no subsurface scattering (blend)
// SKELETON: complete the sections marked as TO DO

#version 330 core

const float PI = 3.141592653589793;
const float EPSILON = 1e-5;
const int MATERIAL_COUNT = 2;

in vec3 vPos;
in vec3 vNormal;
in vec2 vTexCoord;
in vec3 vTangent;

uniform sampler2D colorTex;
uniform sampler2D emiTex;
uniform sampler2D normalTex;
uniform sampler2D specularTex;

// Per object properties (Material BRDF definition)
struct DisneyMaterial {
    vec3 baseColor; // Albedo
    float subsurface; // Subsurface scattering blend
    float metallic; // 0 = Dielectric, 1 = Metal
    float specular; // Specular amount (dielectric specular scale)
    float specularTint; // Tint specular towards base color
    float roughness; // Surface roughness
    float sheen; // Velvet-like sheen
    float sheenTint; // Tint for sheen
    float clearcoat; // Clearcoat layer
    float clearcoatGloss; // Clearcoat glossiness
};

const int POINT_LIGHT = 0;
const int DIRECTIONAL_LIGHT = 1;
const int SPOT_LIGHT = 2;

struct Light {
    vec3 pos;
    vec3 color;
    float intensity;
    int type;
    vec3 direction;
    float light_max_brightnes;
    float light_cutoff;
};

// Per light definition
const int LIGHT_COUNT = 3;
const Light lights[LIGHT_COUNT] = Light[](
        Light(vec3(0.0, 0.0, 0.0), vec3(1.0), 8.0, 0, vec3(0.0), 6.0, 7.5),
        Light(vec3(-3.0, 0.0, -3.0), vec3(0.0, 0.0, 1.0), 1.0, 1, normalize(vec3(1, 0, 1)), 0.0, 0.0),
        Light(vec3(0.0, 5.0, -6.0), vec3(1.0, 0.0, 0.0), 5.0, 2, vec3(0, -1, 0), 0.99, 0.97)
    );
vec3 Ia = vec3(0.1);

// Fog params
const float FogDensity = 0.0;
//const vec3 FogColor = vec3(0.101, 0.074, 0.384);
const vec3 FogColor = vec3(1.0);

out vec4 outColor;

// D: GTR2 (GGX / Trowbridge-Reitz) normal distribution function
float D_GGX(float NdotH, float alpha) {
    float a2 = alpha * alpha;
    float denom = (NdotH * NdotH) * (a2 - 1.0) + 1.0;
    denom = PI * denom * denom;
    return a2 / max(denom, EPSILON);
}

// F: Schlick Fresnel approximation
vec3 F_Schlick(vec3 F0, float cosTheta) {
    // Schlick: F = F0 + (1 - F0) * (1 - cosTheta)^5
    float pow5 = pow(1.0 - cosTheta, 5.0);
    return F0 + (1.0 - F0) * pow5;
}

// Schlick-GGX geometry helper for one direction
float G_Schlick_GGX(float NdotV, float k) {
    return NdotV / (NdotV * (1.0 - k) + k);
}

// G: Smith geometry term using Schlick-GGX
float G_Smith(float NdotV, float NdotL, float k) {
    return G_Schlick_GGX(NdotV, k) * G_Schlick_GGX(NdotL, k);
}

// Schlick scalar for sheen
float F_SchlickScalar(float F0, float cosTheta) {
    float pow5 = pow(1.0 - cosTheta, 5.0);
    return F0 + (1.0 - F0) * pow5;
}

// GTR1 used by Disney for clearcoat (normalized)
float D_GTR1(float NdotH, float alpha) {
    float alpha2 = alpha * alpha;
    float cos2 = NdotH * NdotH;
    return (alpha2 - 1.0) / (PI * log(alpha2) * (1.0 + (alpha2 - 1.0) * cos2));
}

// Main Disney BRDF evaluation
vec3 disneyBRDF(DisneyMaterial m, vec3 N, vec3 V, vec3 L) {
    vec3 brdfColor = vec3(0.0);

    float NdotL = dot(N, L);
    float NdotV = dot(N, V);

    if (NdotL <= 0.0 || NdotV <= 0.0) {
        return vec3(0.0);
    }

    vec3 baseColor = texture(colorTex, vTexCoord).rgb;
	float specular_value = texture(specularTex, vTexCoord).r;

    vec3 H = normalize(L + V);
    NdotL = clamp(NdotL, 0.0, 1.0);
    NdotV = clamp(NdotV, 0.0, 1.0);
    float NdotH = clamp(dot(N, H), 0.0, 1.0);
    float VdotH = clamp(dot(V, H), 0.0, 1.0);
    float LdotH = clamp(dot(L, H), 0.0, 1.0);

    float alpha = max(m.roughness * m.roughness, EPSILON);
    vec3 tint = normalize(baseColor);

    // Specular term
    float D = D_GGX(NdotH, alpha);

    vec3 specularColor = mix(vec3(1.0), tint, m.specularTint);
    vec3 dielectric_F0 = vec3(0.04) * specular_value * specularColor;

    vec3 F0 = mix(dielectric_F0, baseColor, m.metallic);
    vec3 F = F_Schlick(F0, VdotH);

    float k = m.roughness + 1.0;
    k = (k * k) / 8.0;
    float G = G_Smith(NdotV, NdotL, k);

    vec3 specular = D * F * G / max(4 * NdotL * NdotV, EPSILON);
    brdfColor += specular;

    // Diffuse term
    float FD_90 = 0.5 + 2.0 * m.roughness * pow(VdotH, 2.0);
    float FV = pow(1.0 - NdotV, 5.0);
    float FL = pow(1.0 - NdotL, 5.0);
    float fdV = 1.0 + (FD_90 - 1.0) * FV;
    float fdL = 1.0 + (FD_90 - 1.0) * FL;
    float FD = fdV * fdL;
    float diffuseTerm = FD;

    // Subsurface term (modifies diffuse term)
    if (m.subsurface > 0.0) {
        float Fss90 = m.roughness * LdotH * LdotH;
        float Fss = mix(1.0, Fss90, FL) * mix(1.0, Fss90, FV);
        float denominator = max(NdotL + NdotV, EPSILON);
        float ss = 1.25 * (Fss * (1.0 / denominator - 0.5) + 0.5);

        diffuseTerm = mix(FD, ss, m.subsurface);
    }

    vec3 diffuse = baseColor * diffuseTerm / PI;
    brdfColor += diffuse * (1.0 - m.metallic);

    // Sheen term
    float FH = pow(1.0 - VdotH, 5.0);
    vec3 sheenColor = mix(vec3(1.0), tint, m.sheenTint);
    vec3 sheen = m.sheen * FH * sheenColor;
    brdfColor += sheen;

    // Clearcoat term
    if (m.clearcoat > 0.0) {
        float clearcoatAlpha = mix(0.1, 0.001, m.clearcoatGloss);

        float Dr = D_GTR1(NdotH, clearcoatAlpha);
        float Fr = F_SchlickScalar(0.04, VdotH);
        float Gr = G_Smith(NdotV, NdotL, 0.25);

        float clearcoatBRDF = m.clearcoat * (Dr * Fr * Gr / 4.0);

        brdfColor += vec3(clearcoatBRDF);
    }

    return brdfColor * NdotL;
}

// PBR Disney 2012 shading
vec3 shade(DisneyMaterial m);

void main() {
    // Hard-coded palette: Array of DisneyMaterial
    int selectedMaterial = 0;
    const DisneyMaterial materials[MATERIAL_COUNT] = DisneyMaterial[](
            // 0: Brushed Gold (metallic)
            DisneyMaterial(vec3(1.00, 0.84, 0.40), 0.0, 1.0, 0.0, 0.5, 0.24, 0.0, 0.0, 0.0, 0.0),
            // 1: Soft Plastic Toy (dielectric)
            DisneyMaterial(vec3(0.95, 0.3, 0.05), 0.0, 0.0, 0.64, 0.75, 0.15, 0.0, 0.0, 0.0, 0.0)
    );

    outColor = vec4(shade(materials[selectedMaterial]), 1.0);
}

vec3 bumpMapping(){
    vec3 N = normalize(vNormal);
    vec3 T = vTangent;
    vec3 B = normalize(cross(N,T));
    vec3 bump = normalize(texture(normalTex, vTexCoord).rgb * 2.0 - 1.0);
    mat3 TBN = mat3(T, B, N);
    return mix(normalize(TBN * bump), N, 0.1);
}

vec3 shade(DisneyMaterial m) {
    vec3 shading = vec3(0.0);

    vec3 N = bumpMapping();
    vec3 V = normalize(-vPos);

    // Ambient term. TO DO
    // Ambient uses material base color instead of texture
    vec3 ambient = Ia * m.baseColor * (1.0 - m.metallic);
    shading += ambient;

    // Specular term + Diffuse term. TO DO
    // Evaluate BRDF (per-light). For multiple lights sum each light contribution
    // The BRDF is already multiplied inside by NdotL (cosine factor)
    for (int i = 0; i < LIGHT_COUNT; i++) {
        vec3 PtoL = lights[i].pos - vPos;
        float L_distance = length(PtoL);
        vec3 L;
        float intensity;
        switch (lights[i].type) {
            case POINT_LIGHT:
            if(L_distance>lights[i].light_cutoff) continue;
            L = normalize(PtoL);
            float d_normalized =
                (L_distance-lights[i].light_max_brightnes)/
                (lights[i].light_cutoff-lights[i].light_max_brightnes);
            d_normalized = clamp(1.0-d_normalized,0.0,1.0);
            float attenuation = d_normalized*d_normalized*d_normalized;
            intensity = attenuation * lights[i].intensity / (L_distance * L_distance);
            break;

            case DIRECTIONAL_LIGHT:
            L = -lights[i].direction;
            intensity = lights[i].intensity;
            break;

            case SPOT_LIGHT:
            L = normalize(PtoL);
            float cos = dot(L, -lights[i].direction);
            if (cos < lights[i].light_cutoff) continue;
            attenuation = smoothstep(lights[i].light_cutoff,lights[i].light_max_brightnes,cos);
            intensity = lights[i].intensity*attenuation;
            break;
        }
        vec3 brdfCos = disneyBRDF(m, N, V, L);
        shading += intensity * lights[i].color * brdfCos;
    }

    // Emissive term
    shading += texture(emiTex, vTexCoord).rgb;

    // Exponential fog
    float distanceToCamera = abs(vPos.z);
    float fogTerm = FogDensity * distanceToCamera;
    float fogFactor = clamp(1.0 - exp(-fogTerm),0.0,1.0);
    shading = mix(shading, FogColor, fogFactor);

    // Gamma-correct to sRGB. TO DO
    shading = pow(clamp(shading, 0.0, 1.0), vec3(1.0 / 2.2));

    return shading;
}
