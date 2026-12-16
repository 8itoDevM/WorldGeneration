#version 330

out vec4 finalColor;

in vec2 fragTexCoord;
in vec4 viewPosition;
in vec3 fragVertexNormal;

uniform float maxFog;
uniform float density;
uniform sampler2D texture0;
uniform float ambientStrength;
uniform vec3 lightDirection;

void main(){
    // Diffuse lighting
    vec3 normalizedLightDirection = normalize(lightDirection);
    vec3 normal = normalize(fragVertexNormal);
    float lightIntensity = max(dot(normal, normalizedLightDirection), 0.0f);

    // Ambient lighting
    float indirect = min(ambientStrength + lightIntensity, 1.0f);

    // Fog
    float distance = length(viewPosition.xyz);

    float fogFactor = 1.0 - exp(-pow(distance * density, 2.0));

    vec3 terrainColor = texture(texture0, fragTexCoord).rgb * indirect;
    vec3 fogColor = vec3(0.7, 0.8, 1.0);

    vec3 finalColorRGB = mix(terrainColor, fogColor, fogFactor);

    finalColor = vec4(finalColorRGB, 1.0);
}