#version 330 core
layout (location = 0) in vec2 aPos;

out float t;

uniform float yMin;
uniform float yMax;
uniform mat4 projection;

void main() {
    gl_Position = projection * vec4(aPos, 0.0, 1.0);
    // t: 0 at bottom, 1 at top
    t = (aPos.y - yMin) / (yMax - yMin);
}
