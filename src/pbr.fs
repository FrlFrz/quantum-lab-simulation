#version 330 core
out vec4 FragColor;

in vec2 TexCoords;
in vec3 WorldPos;
in vec3 Normal;

// Karena model.h LearnOpenGL menggunakan nama ini, kita ikuti
uniform sampler2D texture_diffuse1; 
// --- TAMBAHAN BARU: Sampler untuk PBR Maps ---
uniform sampler2D texture_metallic1;
uniform sampler2D texture_roughness1;

// Parameter Material PBR
uniform float metallic;
uniform float roughness;
uniform float ao;
uniform float emissionStrength;

// --- TAMBAHAN BARU: Saklar PBR ---
uniform bool usePBRMaps;
uniform float uvScale;

// Parameter Cahaya dan Kamera
uniform vec3 lightPositions[4];
uniform vec3 lightColors[4];
uniform vec3 camPos;

const float PI = 3.14159265359;

// --- FUNGSI MATEMATIKA PBR ---
float DistributionGGX(vec3 N, vec3 H, float roughness) {
    float a = roughness*roughness;
    float a2 = a*a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH*NdotH;
    float nom   = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;
    return nom / denom;
}

float GeometrySchlickGGX(float NdotV, float roughness) {
    float r = (roughness + 1.0);
    float k = (r*r) / 8.0;
    float nom   = NdotV;
    float denom = NdotV * (1.0 - k) + k;
    return nom / denom;
}

float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness) {
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2 = GeometrySchlickGGX(NdotV, roughness);
    float ggx1 = GeometrySchlickGGX(NdotL, roughness);
    return ggx1 * ggx2;
}

vec3 fresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

// --- PROGRAM UTAMA ---
void main()
{		
    // Kalikan TexCoords dengan uvScale
    vec2 currentUV = TexCoords * uvScale;
    // Ambil warna dasar dari tekstur Anda
    vec3 albedo = pow(texture(texture_diffuse1, currentUV).rgb, vec3(2.2));
    if(texture(texture_diffuse1, currentUV).a < 0.1) discard;

    float finalMetallic = metallic;
    float finalRoughness = roughness;

    if (usePBRMaps) {
        // Ambil data merah (.r) karena gambar hitam putih bernilai sama di R, G, dan B
        finalMetallic = texture(texture_metallic1, currentUV).r;
        finalRoughness = texture(texture_roughness1, currentUV).r;
    }

    vec3 N = normalize(Normal);
    vec3 V = normalize(camPos - WorldPos);

    // Pantulan dasar (F0). Jika logam, ambil dari warna albedo-nya
    vec3 F0 = vec3(0.04); 
    F0 = mix(F0, albedo, finalMetallic);

    vec3 Lo = vec3(0.0);
    
    // Kalkulasi untuk 4 sumber cahaya
    for(int i = 0; i < 4; ++i) 
    {
        vec3 L = normalize(lightPositions[i] - WorldPos);
        vec3 H = normalize(V + L);
        float distance = length(lightPositions[i] - WorldPos);
        float attenuation = 1.0 / (distance * distance);
        vec3 radiance = lightColors[i] * attenuation;

        // Cook-Torrance BRDF
        float NDF = DistributionGGX(N, H, finalRoughness);   
        float G   = GeometrySmith(N, V, L, finalRoughness);      
        vec3 F    = fresnelSchlick(max(dot(H, V), 0.0), F0);
           
        vec3 numerator    = NDF * G * F; 
        float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001; // Cegah bagi dengan nol
        vec3 specular = numerator / denominator;
        
        vec3 kS = F;
        vec3 kD = vec3(1.0) - kS;
        kD *= 1.0 - finalMetallic;	  

        float NdotL = max(dot(N, L), 0.0);        
        Lo += (kD * albedo / PI + specular) * radiance * NdotL;
    }   
    
    // Ambient dasar
    vec3 ambient = vec3(0.03) * albedo * ao;
    vec3 color = ambient + Lo;
    color += albedo * emissionStrength;

    color = color / (color + vec3(1.0));
    color = pow(color, vec3(1.0/2.2)); 

    FragColor = vec4(color, 1.0);
}