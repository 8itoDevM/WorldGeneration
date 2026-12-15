#version 330

in vec3 vertexPosition;
in vec2 vertexTexCoord;

uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matView;


out vec4 viewPosition;
out vec2 fragTexCoord;

void main(){
    fragTexCoord = vertexTexCoord;

    vec4 worldPosition = matModel * vec4(vertexPosition, 1.0);
    viewPosition = matView * worldPosition;

    gl_Position = mvp * vec4(vertexPosition, 1.0);
}