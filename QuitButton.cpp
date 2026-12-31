
#include "Global.h"

/**
 * Simple class to represent a QuitButton.
 *
 */

/**
 * Clicks the QuitButton.
 */
void
QuitButton::click(const Window window) {

    XEvent event{};
    event.xclient.type = ClientMessage;
    event.xclient.message_type = XInternAtom(mDisplay,
        "WM_PROTOCOLS", False);

    event.xclient.window = window;
    event.xclient.format = 32;

    event.xclient.data.l[0] = static_cast<long>(mCloseAppMessage);
    event.xclient.data.l[1] = CurrentTime;

    XSendEvent(mDisplay, window, False, NoEventMask, &event);
    XFlush(mDisplay);
}

/**
 * Updates any Button Dialog.
 */
void
QuitButton::updateDialog() {
    // Nothing.
}
