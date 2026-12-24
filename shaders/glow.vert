
#version 450

layout(location = 0) out vec2 FRAG_UV;

void main() {
    const vec2 POSITIONS[6] = vec2[](
        vec2(-1.0, -1.0),
        vec2( 1.0, -1.0),
        vec2( 1.0,  1.0),
        vec2(-1.0, -1.0),
        vec2( 1.0,  1.0),
        vec2(-1.0,  1.0)
    );

    vec2 POSITION = POSITIONS[gl_VertexIndex];

    FRAG_UV = POSITION * 0.5 + 0.5;
    gl_Position = vec4(POSITION, 0.0, 1.0);
}
