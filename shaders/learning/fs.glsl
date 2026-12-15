#version 330

in float height;

out vec4 finalColor;

void main(){
    finalColor = vec4(height, 0.0, 0.0, 1.0);
}