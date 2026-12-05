#version 150 core
in vec3 position;
in vec4 color;
uniform vec3 camera;
uniform vec2 screenSize;
uniform float focalLength;
flat out vec4 faceColor;
void main() {
    vec3 p = position - camera;
    const float nearPlane = 0.01;
    // Same x*f/z, y*f/z perspective as the CPU renderer, with +Z forward.
    // Hardware divides XYZ by W, clips at the near plane, then rasterizes.
    // Infinite far plane: depth = 1 - nearPlane/z. Nearer pixels have smaller depth.
    gl_Position = vec4(2.0 * focalLength * p.x / screenSize.x,
                       2.0 * focalLength * p.y / screenSize.y,
                       p.z - 2.0 * nearPlane, p.z);
    faceColor = color;
}
