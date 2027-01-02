
#version 450

layout(location = 0) out vec2 FRAG_UV;

layout(push_constant) uniform OverlayPushConstants {
    float canvasWidth;
    float canvasHeight;
    float buttonX;
    float buttonY;
    float buttonWidth;
    float buttonHeight;
    int buttonType;
    int buttonPressed;
    int configMode;
} PUSH;

const vec2 CORNERS[6] = vec2[](
    vec2(0.0, 0.0),
    vec2(1.0, 0.0),
    vec2(1.0, 1.0),
    vec2(0.0, 0.0),
    vec2(1.0, 1.0),
    vec2(0.0, 1.0)
);

void main() {
    const vec2 UV = CORNERS[gl_VertexIndex];

    const vec2 PIXEL_POSITION = vec2(
        PUSH.buttonX + UV.x * PUSH.buttonWidth,
        PUSH.buttonY + UV.y * PUSH.buttonHeight
    );

    const vec2 POSITION = vec2(
        2.0 * PIXEL_POSITION.x / PUSH.canvasWidth - 1.0,
        2.0 * PIXEL_POSITION.y / PUSH.canvasHeight - 1.0
    );

    FRAG_UV = UV;
    gl_Position = vec4(POSITION, 0.0, 1.0);
}
