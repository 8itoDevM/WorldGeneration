#version 330

in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;

uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matView;


out vec4 viewPosition;
out vec2 fragTexCoord;
out vec3 fragVertexNormal;

void main(){
    fragTexCoord = vertexTexCoord;

    vec3 worldNormal = mat3(matModel) * vertexNormal;
    worldNormal = normalize(worldNormal);

    fragVertexNormal = worldNormal;

    vec4 worldPosition = matModel * vec4(vertexPosition, 1.0);
    viewPosition = matView * worldPosition;

    gl_Position = mvp * vec4(vertexPosition, 1.0);
}