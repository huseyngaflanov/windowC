#version 150 core
out vec2 uv;
void main() {
    vec2 corners[3] = vec2[3](vec2(-1,-1), vec2(3,-1), vec2(-1,3));
    vec2 p = corners[gl_VertexID];
    gl_Position = vec4(p, 0, 1);
    // CPU row 0 is the top of the window.
    uv = vec2((p.x + 1.0) * 0.5, (1.0 - p.y) * 0.5);
}
