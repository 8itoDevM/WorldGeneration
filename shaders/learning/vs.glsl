#version 330

in vec3 vertexPosition;

uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matView;
uniform mat4 matProjection;

out float height;

void main(){   
    vec4 worldPosition = matModel * vec4(vertexPosition, 1.0);
    height = vertexPosition.y/6.0f; // minimum is 0 so it's useless to include 

    vec4 viewPosition = matView * worldPosition;
    vec4 clipPosition = matProjection * viewPosition;

    gl_Position = mvp * vec4(vertexPosition, 1.0);
}