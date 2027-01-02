
#version 450

layout(location = 0) in vec2 FRAG_UV;
layout(location = 0) out vec4 OUT_COLOR;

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

const vec4 WHITE = vec4(1.0, 1.0, 1.0, 1.0);
const vec4 BLUE = vec4(0.0, 0.0, 1.0, 1.0);
const vec4 GRAY = vec4(0.84375, 0.83203125, 0.8203125, 1.0);

const uint GEAR_PATTERN[16] = uint[16] (
    0x0000u, 0x0E70u, 0x0FF0u, 0x0FF0u,
    0x7C3Eu, 0x781Eu, 0x700Eu, 0x300Cu,
    0x300Cu, 0x700Eu, 0x781Eu, 0x7C3Eu,
    0x0FF0u, 0x0FF0u, 0x0E70u, 0x0000u
);

bool isGearPixel(const int x, const int y) {
    const int GX = x - 4;
    const int GY = y - 4;

    if (GX < 0 || GX >= 16 || GY < 0 || GY >= 16) {
        return false;
    }

    return (GEAR_PATTERN[GY] & (1u << uint(15 - GX))) != 0u;
}

bool isQuitPixel(const int x, const int y) {
    for (int i = 6; i <= 16; i++) {
        const bool DOWN_DIAGONAL = x >= i && x < i + 2 &&
            y >= i && y < i + 2;

        const bool UP_DIAGONAL = x >= i && x < i + 2 &&
            y >= 22 - i && y < 24 - i;

        if (DOWN_DIAGONAL || UP_DIAGONAL) {
            return true;
        }
    }

    return false;
}

bool isSizePixel(const int x, const int y) {
    // Down-right shaft.
    const bool SHAFT = x >= 5 && x <= 18 &&
        abs(y - x) <= 1;

    // Arrowhead at the lower-right end.
    const bool ARROW_HEAD =
        (x >= 12 && x <= 18 && y >= 17 && y <= 19) ||
        (x >= 17 && x <= 19 && y >= 12 && y <= 18);

    return SHAFT || ARROW_HEAD;
}

bool isPinPixel(const int x, const int y) {
    const vec2 PIXEL = vec2(float(x) + 0.5, float(y) + 0.5);
    const float HEAD_DISTANCE = distance(PIXEL, vec2(12.0, 7.0));

    // Filled when pinned; outlined when unpinned.
    const bool HEAD = HEAD_DISTANCE <= 3.5 &&
        (PUSH.configMode == 0 || HEAD_DISTANCE >= 2.0);

    const bool SHAFT = x >= 11 && x <= 12 &&
        y >= 10 && y <= 15;

    const float TIP_WIDTH = max(0.0, (20.0 - float(y)) * 0.65);
    const bool TIP = y >= 15 && y <= 20 &&
        abs(float(x) - 12.0) <= TIP_WIDTH;

    return HEAD || SHAFT || TIP;
}

void main() {
    const int X = int(floor(FRAG_UV.x * PUSH.buttonWidth));
    const int Y = int(floor(FRAG_UV.y * PUSH.buttonHeight));

    // Rubberband resize overlay.
    if (PUSH.buttonType == 5) {
        const bool BORDER = X == 0 || Y == 0 || X == int(
            PUSH.buttonWidth) - 1 || Y == int(PUSH.buttonHeight) - 1;
        const vec4 BLACK = vec4(0.0, 0.0, 0.0, 1.0);
        const vec4 RUBBERBAND = vec4(0.8203125, 0.84375, 0.859375, 0.5);
        OUT_COLOR = BORDER ? BLACK : RUBBERBAND;
        return;
    }

    // Pin has its own artwork and no surrounding blue frame.
    if (PUSH.buttonType == 0) {
        const vec2 PIXEL = FRAG_UV * vec2(PUSH.buttonWidth,
            PUSH.buttonHeight);
        const vec2 CENTER = vec2(PUSH.buttonWidth, PUSH.buttonHeight) *
            0.5;
        const float RADIUS = min(PUSH.buttonWidth, PUSH.buttonHeight) *
            0.5 - 1.0;
        const float DISTANCE = distance(PIXEL, CENTER);
        const float ALPHA = 1.0 - smoothstep(RADIUS - 0.5, RADIUS + 0.5,
            DISTANCE);
        OUT_COLOR = vec4(isPinPixel(X, Y) ? BLUE.rgb : WHITE.rgb, ALPHA);
        return;
    }

    // Original white background and blue inset border.
    vec4 COLOR = WHITE;
    if (X >= 1 && X < 23 && Y >= 1 && Y < 23) {
        COLOR = BLUE;
    }
    if (X >= 3 && X < 21 && Y >= 3 && Y < 21) {
        COLOR = PUSH.buttonPressed != 0 ? GRAY : WHITE;
    }

    bool GLYPH_PIXEL = false;
    if (PUSH.buttonType == 1) {
        GLYPH_PIXEL = isQuitPixel(X, Y);
    }
    else if (PUSH.buttonType == 2) {
        GLYPH_PIXEL = isGearPixel(X, Y);
    }
    else if (PUSH.buttonType == 3) {
        GLYPH_PIXEL =
            (X >= 5 && X < 19 && Y >= 9 && Y < 11) ||
            (X >= 5 && X < 19 && Y >= 13 && Y < 15);
    }
    else if (PUSH.buttonType == 4) {
        GLYPH_PIXEL = isSizePixel(X, Y);
    }

    OUT_COLOR = GLYPH_PIXEL ? BLUE : COLOR;
}
