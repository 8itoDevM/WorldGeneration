#version 330

in vec3 vertexPosition;

uniform mat4 mvp;

out float height;

void main(){   
    height = vertexPosition.y/6.0f; // minimum is 0 so it's useless to include 

    gl_Position = mvp * vec4(vertexPosition, 1.0);
}