#version 150 core
flat in vec4 faceColor;
out vec4 outputColor;
void main() {
    // Add custom lighting or color calculations here.
    outputColor = faceColor;
}
