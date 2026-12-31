
#include "Global.h"

/**
 * First app in the prototype series, an X-based
 * prototype similar to KDE Plasmoids.
 *
 * Desktop widgets with various views can be stuck in
 * place to the desktop below other windows.
 *
 * Widget remembers position, size, settings etc.
 *
 * Cursor hover reveals PinButton that toggles widget
 * in & out of "Stuck" state.
 *
 * When stuck to the desktop, widget ignores clicks &
 * passes all mouse actions to desktop (input transparency),
 * and has a transparent visual background.
 *
 * While "Stuck" to the desktop, the widgets window
 * button in the panels Task manager is removed.
 *
 */

// App forward decls.
int main(int argc, char** argv);

bool areWeUsingQtPlatformTheming();

void sanitizeGlobals();


// App globals externs.
DisplayHelper* mDisplayHelper = nullptr;
Display* mDisplay = nullptr;
XHelper* mXHelper = nullptr;

RecentsHelper* mRecentsHelper = nullptr;
SettingsHelper* mSettingsHelper = nullptr;
TranslationHelper* mTranslationHelper = nullptr;
OpenboxHelper* mOpenboxHelper = nullptr;
AboutDialog* mAboutDialog = nullptr;
StickyWindow* mStickyWindow = nullptr;

Canvas* mCanvas = nullptr;

// Window Messages.
Atom mCloseAppMessage{};
Atom mConfigUpdated{};


/**
 * Main.
 */
int
main(int argc, char** argv) {
    cout << endl << TIMESTAMP << " : " << APP_NAME <<
        " : Starts." << endl;

    // Init Display global.
    XInitThreads();

    // Seed app randomizer.
    srand48(static_cast<unsigned int>(time(nullptr)));

    mDisplayHelper = new DisplayHelper();
    mDisplay = mDisplayHelper->getDisplay();

    // Define global X11 message Atoms.
    mCloseAppMessage = XInternAtom(mDisplay, WINDOW_CLOSED, False);
    mConfigUpdated = XInternAtom(mDisplay, CONFIG_UPDATED, False);

    // Set X Error handler (quiets non-errors).
    mXHelper = new XHelper();
    XSetErrorHandler(mXHelper->handleX11ErrorEvent);

    // QApplication app(argc, argv) issues warnings in stdout
    // if platform is using qt themeing - wrap before.
    if (areWeUsingQtPlatformTheming()) {
        cout << endl << XCOLOR_YELLOW << "Sees you using Qt Platform "
            "theming ... warnings start." << XCOLOR_NORMAL << endl;
    }

    // Qt6 Application setup.
    QApplication app(argc, argv);
    app.setWindowIcon(QIcon(ICON_PATH +
        QString(APP_NAME) + ".png"));

    // QApplication app(argc, argv) issues warnings in stdout
    // if platform is using qt themeing - wrap after.
    if (areWeUsingQtPlatformTheming()) {
        cout << XCOLOR_YELLOW << "Sees you using Qt Platform theming "
            "... warnings end." << XCOLOR_NORMAL << endl << endl;
    }

    // If no X Display, Qt can still display a gui error.
    if (!mDisplay) {
        QMessageBox::information(NULL, APP_NAME, "X11 Windows are "
            "unavailable with this Desktop, FATAL.");
        cout << endl << XCOLOR_RED << "X11 Windows are unavailable "
            "with this Desktop, FATAL." << XCOLOR_NORMAL << endl;
        cout << XCOLOR_RED << APP_NAME << " Finishes." << XCOLOR_NORMAL << endl;
        return true;
    }

    // Init Recents helper.
    mRecentsHelper = new RecentsHelper();
    if (mRecentsHelper->getAppRecentsName().isEmpty()) {
        sanitizeGlobals();
        cout << TIMESTAMP << " : " << APP_NAME <<
            " : Finishes - fatal." << endl;
        return true;
    }

    // After RecentsHelper, do SettingsHelper, TranslationHelper &
    // Png Helpers.
    mSettingsHelper = new SettingsHelper();
    mSettingsHelper->ensureSettingsAreConfigurable();

    mOpenboxHelper = new OpenboxHelper();

    mTranslationHelper = new TranslationHelper();

    // Run main window.
    mStickyWindow = new StickyWindow();
    if (mStickyWindow->getX11Window()) {
        mStickyWindow->run();
    }

    delete mStickyWindow;
    delete mTranslationHelper;
    delete mOpenboxHelper;
    delete mSettingsHelper;

    cout << TIMESTAMP << " : " << APP_NAME << " : Finishes." << endl;
    sanitizeGlobals();
    return false;
}

/**
 * Check for platforms use of Qt platformTheming.
 */
bool
areWeUsingQtPlatformTheming() {
    const char* PLATFORMTHEME = getenv("QT_QPA_PLATFORMTHEME");
    if (PLATFORMTHEME && (strcmp(PLATFORMTHEME, "qt5ct") == 0 ||
        strcmp(PLATFORMTHEME, "qt6ct") == 0)) {
        return true;
    }

    return false;
}

/**
 * This method sanitizes global members after use.
 */
void sanitizeGlobals() {
    delete mRecentsHelper;
    delete mXHelper;

    XCloseDisplay(mDisplay);
    delete mDisplayHelper;
}
