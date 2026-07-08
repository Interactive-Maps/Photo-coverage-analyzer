#version 330 core
#extension GL_OVR_multiview2 : require
#define NUM_VIEWS 1
layout(num_views = NUM_VIEWS) in;

layout(location = 0) in vec3 aPos;

layout(std430, binding = 1) buffer CameraPV {
    mat4 PV[];
};

uniform mat4 model;
uniform int baseViewIndex;

void main()
{
    uint viewIndex = gl_ViewID_OVR + uint(baseViewIndex);
    mat4 pv = PV[viewIndex];
    gl_Position = pv * model * vec4(aPos, 1.0);
}