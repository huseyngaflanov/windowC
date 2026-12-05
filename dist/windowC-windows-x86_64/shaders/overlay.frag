#version 150 core
uniform sampler2D overlay;
in vec2 uv;
out vec4 outputColor;
void main() { outputColor = texture(overlay, uv); }
