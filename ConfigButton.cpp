
#include "Global.h"

/**
 * Simple class to represent a ConfigButton.
 *
 */

/**
 * Draws the ConfigButton.
 */
void
ConfigButton::draw(const Window window) {
    XRenderPictureAttributes polyEdgeSmooth{};
    polyEdgeSmooth.poly_edge = PolyEdgeSmooth;
    Picture canvasPic = XRenderCreatePicture(mDisplay,
        window, XRenderFindStandardFormat(mDisplay,
        PictStandardARGB32), CPPolyEdge, &polyEdgeSmooth);

    // Draw a white background, with a blue margin indented.
    XRenderFillRectangle(mDisplay, PictOpOver, canvasPic,
        &WHITE_RCOLOR, getX(), getY(), getWidth(), getWidth());
    XRenderFillRectangle(mDisplay, PictOpOver, canvasPic,
        &BLUE_RCOLOR, getX() + 1, getY() + 1,
        getWidth() - 2, getHeight() - 2);

    // White or grayed button center as pressed.
    const XRenderColor BUTTON_COLOR = isPressed() ?
        GRAY_RCOLOR : WHITE_RCOLOR;
    XRenderFillRectangle(mDisplay, PictOpOver, canvasPic, &BUTTON_COLOR,
        getX() + 3, getY() + 3, getWidth() - 6, getHeight() - 6);

    // Draw a rotated 16x16 gear glyph over center.
    static const uint16_t GEAR_PATTERN[16] = {
        0b0000000000000000, 0b0000111001110000, 0b0000111111110000,
        0b0000111111110000, 0b0111110000111110, 0b0111100000011110,
        0b0111000000001110, 0b0011000000001100, 0b0011000000001100,
        0b0111000000001110, 0b0111100000011110, 0b0111110000111110,
        0b0000111111110000, 0b0000111111110000, 0b0000111001110000,
        0b0000000000000000 };
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            if (GEAR_PATTERN[y] & (1 << (15 - x))) {
                XRenderFillRectangle(mDisplay, PictOpOver,
                    canvasPic, &BLUE_RCOLOR,
                    getX() + 4 + x, getY() + 4 + y,
                    1, 1);
            }
        }
    }

    XRenderFreePicture(mDisplay, canvasPic);
}

/**
 * Erase the Button.
 */
void
ConfigButton::erase(const Window window) {
    XRenderPictureAttributes polyEdgeSmooth{};
    polyEdgeSmooth.poly_edge = PolyEdgeSmooth;
    Picture canvasPic = XRenderCreatePicture(mDisplay, window,
        XRenderFindStandardFormat(mDisplay, PictStandardARGB32),
        CPPolyEdge, &polyEdgeSmooth);

    XRenderFillRectangle(mDisplay, PictOpSrc, canvasPic,
        &TRANSPARENT_RCOLOR, getX(), getY(), getWidth(), getHeight());

    XRenderFreePicture(mDisplay, canvasPic);
}

/**
 * Clicks the ConfigButton.
 */
// Suppress warnings based on Clang or GCC.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"

void
ConfigButton::click(const Window window) {
    // Create Dialog jit.
    if (!mConfigDialog) {
        mConfigDialog = new ConfigDialog(NULL);
    }

    // Maybe close the dialog.
    if (mConfigDialog->isVisible()) {
        mConfigDialog->close();
        return;
    }

    // Build the UI form layout & open it.
    mConfigDialog->setWindow(window);
    mConfigDialog->translateConfigDialog();
    mConfigDialog->loadConfigDialog();

    mConfigDialog->show();
    mConfigDialog->raise();
    mConfigDialog->activateWindow();
}

#pragma GCC diagnostic pop

/**
 * Updates any Button Dialog.
 */
void
ConfigButton::updateDialog() {
    // Create Dialog jit.
    if (!mConfigDialog || !mConfigDialog->isVisible()) {
        return;
    }

    mConfigDialog->updateConfigDialog();
}
