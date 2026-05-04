#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;
in vec4 FragPosLightSpace;

out vec4 FragColor;

uniform sampler2D tex;
uniform sampler2D shadowMap;
uniform vec3 camPos;
uniform float texScale;

uniform vec3 dirLightDir;
uniform vec3 dirLightColor;
uniform vec3 pointLightPos;
uniform vec3 pointLightColor;

float ShadowCalculation(vec4 fragPosLightSpace)
{
    // Perspective divide
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;

    // Transform to [0,1] range
    projCoords = projCoords * 0.5 + 0.5;

    // Outside light frustum make no shadow
    if (projCoords.z > 1.0) return 0.0;
    if (projCoords.x < 0.0 || projCoords.x > 1.0) return 0.0;
    if (projCoords.y < 0.0 || projCoords.y > 1.0) return 0.0;

    float closestDepth = texture(shadowMap, projCoords.xy).r;
    float currentDepth = projCoords.z;
    float bias = 0.005;

    // texels for soft shadows
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    for (int x = -1; x <= 1; x++)
    {
        for (int y = -1; y <= 1; y++)
        {
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r;
            shadow += (currentDepth - bias > pcfDepth) ? 1.0 : 0.0;
        }
    }
    shadow /= 9.0;
    return shadow;
}

void main()
{
    vec3 norm    = normalize(Normal);
    vec3 viewDir = normalize(camPos - FragPos);

    // Directional light
    vec3 ld    = normalize(-dirLightDir);
    float diff = max(dot(norm, ld), 0.0);
    vec3 dirLight = (0.05 + 0.8 * diff) * dirLightColor;

    // Point light
    vec3  pd    = normalize(pointLightPos - FragPos);
    float pdiff = max(dot(norm, pd), 0.0);
    float dist  = length(pointLightPos - FragPos);
    float atten = 1.0 / (1.0 + 0.07 * dist + 0.017 * dist * dist);
    float shadow = ShadowCalculation(FragPosLightSpace);
    vec3 pointLight = (0.05 + 0.95 * pdiff * (1.0 - shadow * 0.85)) * pointLightColor * atten;

    vec4 texColor = texture(tex, TexCoord * texScale);
    FragColor = vec4(dirLight + pointLight, 1.0) * texColor;
}
