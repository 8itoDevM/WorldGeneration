#version 330

out vec4 finalColor;

in vec2 fragTexCoord;
in vec4 viewPosition;

uniform float maxFog;
uniform float density;
uniform sampler2D texture0;

void main(){
    float distance = length(viewPosition.xyz);

    float fogFactor = 1.0 - exp(-pow(distance * density, 2.0));

    vec3 terrainColor = texture(texture0, fragTexCoord).rgb;
    vec3 fogColor = vec3(0.7, 0.8, 1.0);

    vec3 finalColorRGB = mix(terrainColor, fogColor, fogFactor);

    finalColor = vec4(finalColorRGB, 1.0);
}