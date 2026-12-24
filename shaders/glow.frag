
#version 450

layout(location = 0) in vec2 FRAG_UV;
layout(location = 0) out vec4 OUT_COLOR;

layout(push_constant) uniform PushConstants {
    vec2 CENTER;
    float RADIUS;
    float INTENSITY;
    vec4 COLOR;
} PUSH;

void main() {
    float DISTANCE = distance(FRAG_UV, PUSH.CENTER);
    float FALLOFF = 1.0 - smoothstep(
        0.0, PUSH.RADIUS, DISTANCE);

    float ALPHA = FALLOFF * PUSH.INTENSITY;

    OUT_COLOR = vec4(PUSH.COLOR.rgb, PUSH.COLOR.a * ALPHA);
}
