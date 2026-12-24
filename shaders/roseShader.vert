
#version 450

layout(location = 0) in vec2 dotPosition;
layout(location = 1) in vec3 dotColor;

layout(location = 0) out vec3 vertexColor;
layout(location = 1) out vec2 dotCoord;

layout(push_constant) uniform PushConstants {
    float canvasWidth;
    float canvasHeight;
    float time;
    float dotSize;
    float trailLength;
} pushConstants;

const vec2 CORNERS[6] = vec2[](
    vec2(-1.0, -1.0),
    vec2( 1.0, -1.0),
    vec2( 1.0,  1.0),
    vec2(-1.0, -1.0),
    vec2( 1.0,  1.0),
    vec2(-1.0,  1.0)
);

void main() {
    vec2 position = vec2(
        2.0 * (dotPosition.x + 0.5) /
            pushConstants.canvasWidth - 1.0,
        1.0 - 2.0 * (dotPosition.y + 0.5) /
            pushConstants.canvasHeight
    );

    vec2 SIZE = vec2(
        pushConstants.dotSize / pushConstants.canvasWidth,
        pushConstants.dotSize / pushConstants.canvasHeight
    );

    dotCoord = CORNERS[gl_VertexIndex] * 0.5 + 0.5;

    position += CORNERS[gl_VertexIndex] * SIZE;

    gl_Position = vec4(position, 0.0, 1.0);
    vertexColor = dotColor;
}
