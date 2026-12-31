
#include "Global.h"

/**
 * Simple class to represent a ConfigButton.
 *
 */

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
