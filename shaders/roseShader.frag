
#version 450

layout(location = 0) in vec3 vertexColor;
layout(location = 1) in vec2 dotCoord;
layout(location = 2) in float vertexOpacity;

layout(location = 0) out vec4 outColor;

layout(push_constant) uniform PushConstants {
    float canvasWidth;
    float canvasHeight;
    float time;
    float dotSize;
    float trailLength;
    float animationOpacity;
} pc;

const float DOT_CENTER = 0.5;
const float DOT_RADIUS = 0.5;
const float EDGE_SOFTNESS = 0.04;

void main() {
    float distance = length(
        dotCoord - vec2(DOT_CENTER)
    );

    float alpha = 1.0 - smoothstep(
        DOT_RADIUS - EDGE_SOFTNESS,
        DOT_RADIUS,
        distance
    );

    alpha *= vertexOpacity;

    outColor = vec4(vertexColor, alpha);
}
