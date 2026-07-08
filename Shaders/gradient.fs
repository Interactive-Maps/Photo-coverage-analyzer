#version 330 core
in float t;
out vec4 FragColor;
vec4 gradient(float t) {
    if (t < 0.25) {
        float k = t / 0.25;
        return vec4(0.0, 0.0, k, 1.0);
    } else if (t < 0.50) {
        float k = (t - 0.25) / 0.25;
        return vec4(0.0, k, 1.0 - k, 1.0);
    } else if (t < 0.75) {
        float k = (t - 0.50) / 0.25;
        return vec4(k, 1.0, 0.0, 1.0);
    } else {
        float k = (t - 0.75) / 0.25;
        return vec4(1.0, 1.0 - k, 0.0, 1.0);
    }
}
void main() {
    FragColor = gradient(t);
}
