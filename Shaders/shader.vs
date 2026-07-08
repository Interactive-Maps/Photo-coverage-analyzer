#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in uint aColor;
uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
out vec3 ourColor;
void main() {
	gl_Position = projection * view * model * vec4(aPos, 1.0);
	vec3 rgb = vec3(
		float((aColor >> 16) & 255u),
		float((aColor >> 8) & 255u),
		float(aColor & 255u)
	) / 255.0;

	ourColor = rgb;
}