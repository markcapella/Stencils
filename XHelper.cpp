
#include "Global.h"

/**
 * XHelper provides common X related methods.
 */
XHelper::XHelper() {
    if (!mDisplay) {
        return;
    }

    mAtomDMSupportsWMCheck = XInternAtom(mDisplay,
        "_NET_SUPPORTING_WM_CHECK", False);
    mAtomGetWMName = XInternAtom(mDisplay,
        "_NET_WM_NAME", False);
    mAtomGetUTF8String = XInternAtom(mDisplay,
        "UTF8_STRING", False);
}

/**
 * This method traps and handles X11 errors.
 */
int
XHelper::handleX11ErrorEvent(Display* display,
    XErrorEvent* event) {
    if (event->error_code == BadWindow ||
        event->error_code == BadAccess ||
        event->error_code == BadMatch) {
        return 0;
    }

    // Print the error message of the event.
    const int MAX_MESSAGE_BUFFER_LENGTH = 4096;
    char msg[MAX_MESSAGE_BUFFER_LENGTH];
    XGetErrorText(display, event->error_code, msg,
        sizeof(msg));

    printf("%sHandleX11ErrorEvent() %s.%s\n",
        XCOLOR_RED, msg, XCOLOR_NORMAL);
    return 1;
}

/**
 * This method returns the Window Managers name.
 */
string
XHelper::getWindowManagerName() {
    if (!canDisplayReportWMName()) {
        return "";
    }

    const Window ROOT_WINDOW = getRootWindowFromDisplay();
    if (!ROOT_WINDOW) {
        return "";
    }

    const string WM_NAME = getWMNameFromRootWindow(
        ROOT_WINDOW);
    return WM_NAME == "GNOME Shell" ?
        "Gnome Shell (Mutter)" : WM_NAME;
}

/**
 * Helper method to check if the DM can report
 * information about the WM.
 */
bool
XHelper::canDisplayReportWMName() {
    return mAtomDMSupportsWMCheck && mAtomGetWMName &&
        mAtomGetUTF8String;
}

/**
 * Helper method to get the Root Window of the DM.
 */
Window
XHelper::getRootWindowFromDisplay() {
    Atom resultType;
    int resultFormat;
    unsigned long resultCount;
    unsigned long unused;

    unsigned char* resultWindowPtr = nullptr;
    if (XGetWindowProperty(mDisplay, DefaultRootWindow(mDisplay),
        mAtomDMSupportsWMCheck, 0, 1, False, XA_WINDOW,
        &resultType, &resultFormat, &resultCount,
        &unused, &resultWindowPtr) == X11_SUCCESS) {

        if (resultWindowPtr != nullptr) {
            if (resultType == XA_WINDOW &&
                resultFormat == 32 && resultCount == 1) {
                const Window ROOT_WINDOW = *reinterpret_cast
                    <Window*> (resultWindowPtr);
                XFree(resultWindowPtr);
                resultWindowPtr = nullptr;
                return ROOT_WINDOW;
            }
            XFree(resultWindowPtr);
            resultWindowPtr = nullptr;
        }
    }

    return X11_NONE;
}

/**
 * Helper method to get the WM Name from the
 * DM's Root Window.
 */
string
XHelper::getWMNameFromRootWindow(const Window rootWindow) {
    if (rootWindow == X11_NONE) {
        return "";
    }

    Atom resultType = 0;
    int resultFormat = 0;
    unsigned long resultCount = 0, unused = 0;
    unsigned char* resultWindowPtr = nullptr;

    if (XGetWindowProperty(mDisplay, rootWindow, mAtomGetWMName,
        0, 1024, False, AnyPropertyType, &resultType, &resultFormat,
        &resultCount, &unused, &resultWindowPtr) == X11_SUCCESS &&
        resultWindowPtr != nullptr && resultFormat == 8 && unused == 0 &&
        (resultType == mAtomGetUTF8String || resultType == XA_STRING)) {
        const string WM_NAME(reinterpret_cast<char*>(resultWindowPtr),
            resultCount);
        XFree(resultWindowPtr);
        return WM_NAME;
    }

    XFree(resultWindowPtr);
    return "";
}

/**
 * This method determines if a compositor is running.
 */
bool
XHelper::isACompositorRunning() {
    // Check for the Composite Extension.
    int dummy1, dummy2;
    if (!XCompositeQueryExtension(mDisplay, &dummy1, &dummy2)) {
        return false;
    }

    // Check for a compositor owning the screen selection.
    char selectionName[32];
    snprintf(selectionName, sizeof(selectionName),
        "_NET_WM_CM_S%d", DefaultScreen(mDisplay));

    return XGetSelectionOwner(mDisplay, XInternAtom(mDisplay,
        selectionName, False)) != X11_NONE;
}

/**
 * This method determines the Compositors name.
 */
QString
XHelper::getCompositorName() {
    const string ATOM_NAME = "_NET_WM_CM_S" + to_string(DefaultScreen(
        mDisplay));
    const Atom CM_SELECTION = XInternAtom(mDisplay, ATOM_NAME.c_str(),
        False);

    // Find the window that owns this selection.
    const Window WINDOW_OWNER = XGetSelectionOwner(mDisplay, CM_SELECTION);
    if (WINDOW_OWNER == X11_NONE) {
        return QString("");
    }

    Atom type = 0; int format = 0;
    unsigned long nItems = 0, unusedBytes = 0;
    unsigned char* properties = nullptr;

    const Atom UTF8_STRING = XInternAtom(mDisplay, "UTF8_STRING", False);

    if (XGetWindowProperty(mDisplay, WINDOW_OWNER, mAtomGetWMName, 0,
        1024, False, AnyPropertyType, &type, &format, &nItems,
        &unusedBytes, &properties) == X11_SUCCESS && format == 8 &&
        nItems > 0 && properties != nullptr && unusedBytes == 0 &&
        (type == UTF8_STRING || type == XA_STRING)) {
        const QString NAME = type == UTF8_STRING ?
            QString::fromUtf8(reinterpret_cast<char*>(properties),
                static_cast<qsizetype>(nItems)) :
            QString::fromLatin1(reinterpret_cast<char*>(properties),
                static_cast<qsizetype>(nItems));
        XFree(properties);
        return NAME;
    }
    XFree(properties);

    // Fallback to standard WM_NAME if _NET_WM_NAME isn't set.
    char* classic_name = nullptr;
    if (XFetchName(mDisplay, WINDOW_OWNER, &classic_name) &&
        classic_name) {
        const QString NAME = QString::fromLocal8Bit(classic_name);
        XFree(classic_name);
        return NAME;
    }

    return QString("");
}

/**
 * Check if display supports TrueColor32 visual transparency.
 */
bool
XHelper::isTransparentVisually() {
    // Ensure we have a compositor running.
    if (!isACompositorRunning()) {
        return false;
    }

    XVisualInfo visualInfo{};
    if (!XMatchVisualInfo(mDisplay, DefaultScreen(mDisplay),
        32, TrueColor, &visualInfo)) {
        return false;
    }

    const XRenderPictFormat* PICTURE_FORMAT = XRenderFindVisualFormat(
        mDisplay, visualInfo.visual);

    return PICTURE_FORMAT != nullptr &&
        PICTURE_FORMAT->type == PictTypeDirect &&
        PICTURE_FORMAT->direct.alphaMask != 0;
}

/**
 * Check if the display supports transparent pointer events.
 */
bool
XHelper::isTransparentToPointer() {
    // Check for the Shape Extension.
    int dummy1, dummy2;
    if (!XShapeQueryExtension(mDisplay, &dummy1, &dummy2)) {
        return false;
    }

    // Check for version >= 1.1 (required for ShapeInput).
    int major, minor;
    if (XShapeQueryVersion(mDisplay, &major, &minor)) {
        return (major > 1 || (major == 1 && minor >= 1));
    }

    return false;
}

/**
 * This method checks if the desktop is currently
 * being shown, (which hides all windows).
 */
bool
XHelper::isDesktopShowing() {
    Atom type = 0; int format = 0;
    unsigned long nItems = 0, unusedBytes = 0;
    unsigned char* properties = nullptr;

    if (XGetWindowProperty(mDisplay, DefaultRootWindow(mDisplay),
        XInternAtom(mDisplay, "_NET_SHOWING_DESKTOP", False), 0, 1,
        False, XA_CARDINAL, &type, &format, &nItems, &unusedBytes,
        &properties) == X11_SUCCESS && type == XA_CARDINAL &&
        format == 32 && nItems >= 1 && properties != nullptr &&
        *(unsigned long*) (void*) properties == 1) {
        XFree(properties);
        return true;
    }

    XFree(properties);
    return false;
}

/**
 * This method returns the number of the current workspace,
 * Where the OS allows multiple / virtual workspaces.
 *
 * Result == -1 is one big workspace is visible (Viewport).
 */
long
XHelper::getVisibleDesktop() {
    Atom type = 0; int format = 0;
    unsigned long nItems = 0, unusedBytes = 0;
    unsigned char* properties = nullptr;

    XFlush(mDisplay);

    if (XGetWindowProperty(mDisplay, DefaultRootWindow(
        mDisplay), XInternAtom(mDisplay, "_NET_CURRENT_DESKTOP",
        False), 0, 1, False, XA_CARDINAL, &type, &format,
        &nItems, &unusedBytes, &properties) == X11_SUCCESS &&
        type == XA_CARDINAL && format == 32 && nItems >= 1 &&
        properties != nullptr) {
        const unsigned long RESULT = *(unsigned long*)
            (void*) properties;
        XFree(properties);
        return RESULT;
    }

    XFree(properties);
    return -1;
}

/**
 * This method changes the users visible desktop.
 */
void
XHelper::setVisibleDesktop(const long desktop) {
    const Atom MESSAGE = XInternAtom(mDisplay,
        "_NET_CURRENT_DESKTOP", False);

    XEvent event{};
    event.type = ClientMessage;
    event.xclient.window = DefaultRootWindow(mDisplay);
    event.xclient.message_type = MESSAGE;

    event.xclient.format = 32;
    event.xclient.data.l[0] = desktop;
    event.xclient.data.l[1] = CurrentTime;
    event.xclient.data.l[2] = 0;
    event.xclient.data.l[3] = 0;
    event.xclient.data.l[4] = 0;

    XSendEvent(mDisplay, DefaultRootWindow(mDisplay), False,
        SubstructureNotifyMask | SubstructureRedirectMask, &event);
    XFlush(mDisplay);
}

/**
 * This method returns the maximum number of allowable
 * workspaces, where the OS allows multiple / virtual workspaces.
 *
 * Result == 1 means one big workspace is visible (Viewport).
 */
long
XHelper::getMaximumDesktops() {
    Atom type = 0; int format = 0;
    unsigned long nItems = 0, unusedBytes = 0;
    unsigned char* properties = nullptr;

    long result = 1;

    const int RESULT = XGetWindowProperty(mDisplay, DefaultRootWindow(
        mDisplay), XInternAtom(mDisplay, "_NET_NUMBER_OF_DESKTOPS",
        False), 0L, 1L, False, XA_CARDINAL, &type, &format, &nItems,
        &unusedBytes, &properties);
    if (RESULT == X11_SUCCESS && type == XA_CARDINAL &&
        format == 32 && nItems >= 1 && properties != nullptr) {
        result = static_cast<long>(*(unsigned long*) (void*) properties);
    }

    XFree(properties);
    return result;
}

/**
 * Method returns a a list of active X11 windows
 * in stacking order.
 */
vector<Window>
XHelper::getWindowsStackedList() {
    Atom type = 0; int format = 0;
    unsigned long nItems = 0, unusedBytes = 0;
    unsigned char* properties = nullptr;

    vector<Window> result;
    if (XGetWindowProperty(mDisplay, DefaultRootWindow(mDisplay),
        XInternAtom(mDisplay, "_NET_CLIENT_LIST_STACKING", False),
        0L, 1024, False, XA_WINDOW, &type, &format, &nItems, &unusedBytes,
        &properties) == X11_SUCCESS && type == XA_WINDOW &&
        format == 32 && properties != nullptr) {
        Window* windows = (Window*) properties;
        // 0 is desktop, add up.
        for (unsigned long i = 0; i < nItems; i++) {
            result.push_back(windows[i]);
        }
    }

    XFree(properties);
    return result;
}

/**
 * Method returns if a window is in the list
 * of active X11 windows.
 */
bool
XHelper::isWindowInStackedList(const Window window) {
    const vector<Window> windows = getWindowsStackedList();
    const int WINDOWS_SIZE = windows.size();

    // 0 is desktop, search order unimportant.
    for (int i = 0; i < WINDOWS_SIZE; i++) {
        if (windows[i] == window) {
            return true;
        }
    }
    return false;
}

/**
 * This method waits until a window is in the list
 * of active X11 windows.
 */
bool
XHelper::waitForWindowInStackedList(const Window window,
    const int maxWaitTimeMS) {
    if (isWindowInStackedList(window)) {
        return true;
    }

    const chrono::milliseconds MAX_WAIT_TIME(maxWaitTimeMS);
    const chrono::milliseconds DELAY_TIME(10);
    chrono::milliseconds timeWaited(0);

    while (timeWaited < MAX_WAIT_TIME) {
        if (isWindowInStackedList(window)) {
            return true;
        }
        this_thread::sleep_for(DELAY_TIME);
        timeWaited += DELAY_TIME;
    }
    return false;
}

/**
 * This method waits until a window is in the list of
 * active X11 windows and mapped or unmapped as requested.
 */
bool
XHelper::waitForWindowMapState(const Window window,
    const MapState mapState, const int maxWaitTimeMS) {

    WinInfo* winInfo = getWinInfoForWindow(window);
    if (winInfo && winInfo->mapState == mapState) {
        delete winInfo;
        return true;
    }
    delete winInfo;

    const chrono::milliseconds MAX_WAIT_TIME(maxWaitTimeMS);
    const chrono::milliseconds DELAY_TIME(10);
    chrono::milliseconds timeWaited(0);

    while (timeWaited < MAX_WAIT_TIME) {
        winInfo = getWinInfoForWindow(window);
        if (winInfo && winInfo->mapState == mapState) {
            delete winInfo;
            return true;
        }
        delete winInfo;

        this_thread::sleep_for(DELAY_TIME);
        timeWaited += DELAY_TIME;
    }

    return false;
}

/**
 * This method waits until a window is in the list of
 * active X11 windows and @ requested position.
 */
bool
XHelper::waitForWindowMove(const Window window,
    const QPoint position, const int maxWaitTimeMS) {
    const chrono::milliseconds MAX_WAIT_TIME(maxWaitTimeMS);
    const chrono::milliseconds DELAY_TIME(10);
    chrono::milliseconds timeWaited(0);

    // Wait allows move to same position.
    this_thread::sleep_for(DELAY_TIME);

    while (timeWaited < MAX_WAIT_TIME) {
        WinInfo* winInfo = getWinInfoForWindow(window);
        if (winInfo &&
            winInfo->windowRect.x() == position.x() &&
            winInfo->windowRect.y() == position.y()) {
            delete winInfo;
            return true;
        }
        delete winInfo;
        this_thread::sleep_for(DELAY_TIME);
        timeWaited += DELAY_TIME;
    }
    return false;
}

/**
 * Getter to return WinInfo* for a Window.
 */
int
XHelper::getWindowStackNumber(const Window window) {
    vector<WinInfo*> winInfos = getWinInfoList();
    const int WININFO_SIZE = winInfos.size();

    // 0 is desktop, search order unimportant.
    int result = -1;
    for (int i = 0; i < WININFO_SIZE; i++) {
        WinInfo* winInfo = winInfos[i];
        if (winInfo->window == window) {
            result = i;
        }
        delete winInfos[i];
    }

    return result;
}

/**
 * Getter for Window Position.
 */
QPoint
XHelper::getWindowPosition(const Window window) {
    int xCoord = 0;
    int yCoord = 0;
    Window unused;

    if (XTranslateCoordinates(mDisplay, window, DefaultRootWindow(
        mDisplay), 0, 0, &xCoord, &yCoord, &unused)) {
        return QPoint(xCoord, yCoord);
    }

    return QPoint(0, 0);
}

/**
 * Getter for Window Size.
 */
QSize
XHelper::getWindowSize(const Window window) {
    XWindowAttributes wAttrs {};

    return XGetWindowAttributes(mDisplay, window, &wAttrs) ?
        QSize(wAttrs.width, wAttrs.height) : QSize(0, 0);
}

/**
 * Getter for Decorated Window Offset.
 */
XHelper::FrameExtents
XHelper::getWindowFrameExtents(const Window window) {
    Atom type = 0; int format = 0;
    unsigned long nItems = 0, unusedBytes = 0;
    unsigned char* properties = nullptr;

    const int CALL_RESULT = XGetWindowProperty(mDisplay, window,
        XInternAtom(mDisplay, "_NET_FRAME_EXTENTS", False),
        0, 4, False, XA_CARDINAL, &type, &format, &nItems,
        &unusedBytes, &properties);

    if (CALL_RESULT == X11_SUCCESS && type == XA_CARDINAL &&
        format == 32 && nItems == 4 && unusedBytes == 0 &&
        properties != nullptr) {
        const unsigned long* DATA = reinterpret_cast<unsigned long*>
            (properties);
        const FrameExtents RESULT {DATA[0], DATA[1], DATA[2], DATA[3]};
        XFree(properties);
        return RESULT;
    }

    XFree(properties);
    return FrameExtents {};
}

/**
 * Getter for Window Mapstate.
 */
int
XHelper::getWindowMapstate(const Window window) {
    XWindowAttributes wAttrs {};

    return XGetWindowAttributes(mDisplay, window, &wAttrs) ?
        wAttrs.map_state : IsUnmapped;
}

/**
 * Gets window PID.
 */
pid_t
XHelper::getWindowPID(const Window window) {
    Atom type = 0; int format = 0;
    unsigned long nItems = 0, unusedBytes = 0;
    unsigned char* properties = nullptr;

    const int RESULT = XGetWindowProperty(mDisplay, window,
        XInternAtom(mDisplay, "_NET_WM_PID", False), 0, 1, False,
        XA_CARDINAL, &type, &format, &nItems, &unusedBytes, &properties);

    unsigned long pid = 0;
    if (RESULT == X11_SUCCESS && type == XA_CARDINAL && format == 32 &&
        nItems >= 1 && properties != nullptr) {
        pid = *(unsigned long*) (void*) properties;
    }

    XFree(properties);
    return static_cast<pid_t>(pid);
}

/**
 * Sets window PID.
 */
void
XHelper::setWindowPID(const Window window) {
    const unsigned long PID = static_cast<unsigned long>
        (getpid());

    XChangeProperty(mDisplay, window, XInternAtom(mDisplay,
        "_NET_WM_PID", False), XA_CARDINAL, 32, PropModeReplace,
        reinterpret_cast<const unsigned char*>(&PID), 1);
    XFlush(mDisplay);
}

/**
 * Sets window titlebar, border to desired visibility.
 */
void
XHelper::setWindowType(const Window window,
    const Atom windowType) {
    const Atom WINDOW_TYPE = XInternAtom(mDisplay,
        "_NET_WM_WINDOW_TYPE", false);

    XChangeProperty(mDisplay, window, WINDOW_TYPE, XA_ATOM, 32,
        PropModeReplace, (unsigned char*) &windowType, 1);
    XFlush(mDisplay);
}

/**
 * This method returns a 40-char window title string.
 *    Replace unprintables with SPACE.
 */
string
XHelper::getWindowTitle(const Window window) {
    const int TITLE_LENGTH = 40;
    char mTitleOfWindow[TITLE_LENGTH + 1] = "";

    XTextProperty titleBarName {};
    int outP = 0;

    if (XGetWMName(mDisplay, window, &titleBarName) &&
        titleBarName.value != nullptr && titleBarName.format == 8) {
        const char* NAME_PTR = (char*) titleBarName.value;
        const unsigned long NAME_LEN = titleBarName.nitems;
        for (; outP < NAME_LEN && outP < TITLE_LENGTH; outP++) {
            const unsigned char CHAR = NAME_PTR[outP];
            mTitleOfWindow[outP] = isprint(CHAR) ? CHAR : ' ';
        }
    }
    XFree(titleBarName.value);

    for (; outP < TITLE_LENGTH; outP++) {
        mTitleOfWindow[outP] = ' ';
    }
    mTitleOfWindow[outP] = '\0';

    return string(mTitleOfWindow);
}

/**
 * This method returns a 40-char window title string.
 */
string
XHelper::getWindowTitleFromPID(const pid_t pid) {
    const vector<Window> windows = getWindowsStackedList();
    const int WINDOWS_SIZE = windows.size();

    for (int i = 0; i < WINDOWS_SIZE; i++) {
        const pid_t PID = getWindowPID(windows[i]);
        if (PID == pid) {
            return getWindowTitle(windows[i]);
        }
    }

    return "";
}

/**
 * This method determines which workspace a
 * window is visible on. RESULT == -1 means all.
 */
long
XHelper::getWindowDesktop(const Window window) {
    Atom type = 0; int format = 0;
    unsigned long nItems = 0, unusedBytes = 0;
    unsigned char* properties = nullptr;

    if (XGetWindowProperty(mDisplay, window, XInternAtom(mDisplay,
        "_NET_WM_DESKTOP", False), 0, 1, False, AnyPropertyType, &type,
        &format, &nItems, &unusedBytes, &properties) == X11_SUCCESS) {
        if (type == XA_CARDINAL && format == 32 &&
            nItems == 1 && properties) {
            const unsigned long DESKTOP = *reinterpret_cast
                <unsigned long*>(properties);
            const long RESULT = DESKTOP == 0xFFFFFFFFUL ?
                -1 : static_cast<long>(DESKTOP);
            XFree(properties);
            return RESULT;
        }
    }

    XFree(properties);
    return -1;
}

/**
 * This method sets the workspace value for a window.
 */
void
XHelper::setWindowDesktop(const Window window,
    const long workspace) {

    XEvent event {};

    event.xclient.type = ClientMessage;
    event.xclient.display = mDisplay;
    event.xclient.window = window;
    event.xclient.message_type = XInternAtom(mDisplay,
        "_NET_WM_DESKTOP", False);
    event.xclient.format = 32;
    event.xclient.data.l[0] = (workspace == -1) ?
        0xFFFFFFFFUL : workspace;
    event.xclient.data.l[1] = 1; // Application source.

    XSendEvent(mDisplay, DefaultRootWindow(mDisplay), False,
        SubstructureNotifyMask | SubstructureRedirectMask, &event);

    XFlush(mDisplay);
}

/**
 * This method checks if a window is hidden.
 */
bool
XHelper::isWindowHidden(const Window window) {
    if (isWindowHiddenByNetWMState(window)) {
        return true;
    }
    if (isWindowHiddenByWMState(window)) {
        return true;
    }
    if (isDesktopShowing()) {
        return true;
    }

    return false;
}

/**
 * This method checks "_NET_WM_STATE" for
 * window HIDDEN attribute.
 */
bool
XHelper::isWindowHiddenByNetWMState(const Window window) {
    Atom type = 0; int format = 0;
    unsigned long nItems = 0, unusedBytes = 0;
    unsigned char* properties = nullptr;

    if (XGetWindowProperty(mDisplay, window, XInternAtom(mDisplay,
        "_NET_WM_STATE", False), 0, (~0L), False, XA_ATOM, &type,
        &format, &nItems, &unusedBytes, &properties) == X11_SUCCESS &&
        type == XA_ATOM && format == 32 && properties != nullptr) {
        const Atom* ATOMS = (Atom*) properties;
        const Atom HIDDEN_ATOM = XInternAtom(mDisplay,
            "_NET_WM_STATE_HIDDEN", False);
        for (unsigned long i = 0; i < nItems; i++) {
            if (ATOMS[i] == HIDDEN_ATOM) {
                XFree(properties);
                return true;
            }
        }
    }

    XFree(properties);
    return false;
}

/**
 * This method checks "WM_STATE" for
 * window HIDDEN attribute.
 */
bool
XHelper::isWindowHiddenByWMState(const Window window) {
    Atom type = 0; int format = 0;
    unsigned long nItems = 0, unusedBytes = 0;
    unsigned char* properties = nullptr;

    const Atom WM_STATE_ATOM = XInternAtom(mDisplay,
        "WM_STATE", False);

    if (XGetWindowProperty(mDisplay, window, WM_STATE_ATOM, 0, 2, False,
        WM_STATE_ATOM, &type, &format, &nItems, &unusedBytes,
        &properties) == X11_SUCCESS && type == WM_STATE_ATOM &&
        format == 32 && nItems >= 1 && properties != nullptr) {
        const unsigned long STATE = *(unsigned long*) (void*) properties;
        XFree(properties);
        return STATE != NormalState;
    }

    XFree(properties);
    return false;
}

/**
 * This method checks if a window is sticky.
 */
bool
XHelper::isWindowSticky(const Window window) {
    Atom type = 0; int format = 0;
    unsigned long nItems = 0, unusedBytes = 0;
    unsigned char* properties = nullptr;

    if (XGetWindowProperty(mDisplay, window, XInternAtom(mDisplay,
        "_NET_WM_STATE", False), 0, (~0L), False, XA_ATOM, &type,
        &format, &nItems, &unusedBytes, &properties) == X11_SUCCESS &&
        type == XA_ATOM && format == 32 && properties != nullptr) {
        const Atom* ATOMS = (Atom*) properties;
        const Atom STICKY_ATOM = XInternAtom(mDisplay,
            "_NET_WM_STATE_STICKY", False);

        for (unsigned long i = 0; i < nItems; i++) {
            if (ATOMS[i] == STICKY_ATOM) {
                XFree(properties);
                return true;
            }
        }
    }

    XFree(properties);
    return false;
}

/**
 * This method checks if a window is a dock.
 */
bool
XHelper::isWindowDock(const Window window) {
    Atom type = 0; int format = 0;
    unsigned long nItems = 0, unusedBytes = 0;
    unsigned char* properties = nullptr;

    if (XGetWindowProperty(mDisplay, window, XInternAtom(mDisplay,
        "_NET_WM_WINDOW_TYPE", False), 0, (~0L), False, XA_ATOM, &type,
        &format, &nItems, &unusedBytes, &properties) == X11_SUCCESS &&
        type == XA_ATOM && format == 32 && properties != nullptr) {
        const Atom* ATOMS = (Atom*) properties;
        const Atom DOCK_ATOM = XInternAtom(mDisplay,
            "_NET_WM_WINDOW_TYPE_DOCK", False);

        for (unsigned long i = 0; i < nItems; i++) {
            if (ATOMS[i] == DOCK_ATOM) {
                XFree(properties);
                return true;
            }
        }
    }

    XFree(properties);
    return false;
}

/**
 * Check window _NET_WM_STATE for _NET_WM_STATE_FULLSCREEN.
 */
bool
XHelper::doesWindowStayFullScreen(const Window window) {
    Atom type = 0; int format = 0;
    unsigned long nItems = 0, unusedBytes = 0;
    unsigned char* properties = nullptr;

    const Atom STATE_FULLSCREEN = XInternAtom(mDisplay,
        "_NET_WM_STATE_FULLSCREEN", False);

    if (XGetWindowProperty(mDisplay, window, XInternAtom(mDisplay,
        "_NET_WM_STATE", False), 0, (~0L), False, XA_ATOM, &type,
        &format, &nItems, &unusedBytes, &properties) == X11_SUCCESS &&
        type == XA_ATOM && format == 32 && properties) {
        for (unsigned long i = 0; i < nItems; i++) {
            if (((Atom*) (void*) properties)[i] == STATE_FULLSCREEN) {
                XFree(properties);
                return true;
            }
        }
    }
    XFree(properties);

    return false;
}

bool
XHelper::doesWindowStayOnTop(const Window window) {
    Atom type = 0; int format = 0;
    unsigned long nItems = 0, unusedBytes = 0;
    unsigned char* properties = nullptr;

    const Atom STATE_ABOVE = XInternAtom(mDisplay,
        "_NET_WM_STATE_ABOVE", False);

    if (XGetWindowProperty(mDisplay, window, XInternAtom(mDisplay,
        "_NET_WM_STATE", False), 0, (~0L), False, XA_ATOM, &type,
        &format, &nItems, &unusedBytes, &properties) == X11_SUCCESS &&
        type == XA_ATOM && format == 32 && properties) {
        for (unsigned long i = 0; i < nItems; i++) {
            if (((Atom*) (void*) properties)[i] == STATE_ABOVE) {
                XFree(properties);
                return true;
            }
        }
    }
    XFree(properties);

    return false;
}

/**
 * Check window _NET_WM_STATE for _NET_WM_STATE_BELOW.
 */
bool
XHelper::doesWindowStayOnBottom(const Window window) {
    Atom type = 0; int format = 0;
    unsigned long nItems = 0, unusedBytes = 0;
    unsigned char* properties = nullptr;

    const Atom STATE_BELOW = XInternAtom(mDisplay,
        "_NET_WM_STATE_BELOW", False);

    if (XGetWindowProperty(mDisplay, window, XInternAtom(mDisplay,
        "_NET_WM_STATE", False), 0, (~0L), False, XA_ATOM, &type,
        &format, &nItems, &unusedBytes, &properties) == X11_SUCCESS &&
        type == XA_ATOM && format == 32 && properties) {
        for (unsigned long i = 0; i < nItems; i++) {
            if (((Atom*) (void*) properties)[i] == STATE_BELOW) {
                XFree(properties);
                return true;
            }
        }
    }
    XFree(properties);

    return false;
}

/**
 * Place window in stack order to be on top
 * of all other windows.
 */
void
XHelper::makeWindowStayOnTop(const Window window,
    const bool onOrOff) {
    const Atom MESSAGE = XInternAtom(mDisplay,
        "_NET_WM_STATE", False);

    const Atom NET_WM_STATE_ABOVE = XInternAtom(mDisplay,
        "_NET_WM_STATE_ABOVE", False);

    XEvent event{};
    event.type = ClientMessage;
    event.xclient.window = window;
    event.xclient.message_type = MESSAGE;

    event.xclient.format = 32;
    event.xclient.data.l[0] = onOrOff ? 1 : 0;
    event.xclient.data.l[1] = NET_WM_STATE_ABOVE;

    event.xclient.data.l[2] = 0;
    event.xclient.data.l[3] = 1;
    event.xclient.data.l[4] = 0;

    XSendEvent(mDisplay, DefaultRootWindow(mDisplay), False,
        SubstructureNotifyMask | SubstructureRedirectMask, &event);
    XFlush(mDisplay);
}

/**
 * Place window in stack order to be immediately
 * above desktop, yet below all other windows.
 */
void
XHelper::makeWindowStayOnBottom(const Window window,
    const bool onOrOff) {
    const Atom MESSAGE = XInternAtom(mDisplay,
        "_NET_WM_STATE", False);

    const Atom NET_WM_STATE_BELOW = XInternAtom(mDisplay,
        "_NET_WM_STATE_BELOW", False);

    XEvent event{};
    event.type = ClientMessage;
    event.xclient.window = window;
    event.xclient.message_type = MESSAGE;

    event.xclient.format = 32;
    event.xclient.data.l[0] = onOrOff ? 1 : 0;
    event.xclient.data.l[1] = NET_WM_STATE_BELOW;

    event.xclient.data.l[2] = 0;
    event.xclient.data.l[3] = 1;
    event.xclient.data.l[4] = 0;

    XSendEvent(mDisplay, DefaultRootWindow(mDisplay), False,
        SubstructureNotifyMask | SubstructureRedirectMask, &event);
    XFlush(mDisplay);
}

/**
 * Private initializer to create raw list of
 * currently active x11 windows.
 */
vector<WinInfo*>
XHelper::getWinInfoList() {
    const vector<Window> windows = getWindowsStackedList();
    const int WINDOWS_SIZE = windows.size();

    // 0 is desktop, add up.
    vector<WinInfo*> winInfos;
    for (int i = 0; i < WINDOWS_SIZE; i++) {
        winInfos.push_back(
            getWinInfoForWindow(windows[i])
        );
    }
    return winInfos;
}

/**
 * Getter to return WinInfo* for a Window.
 */
WinInfo*
XHelper::getWinInfoForWindow(const Window window) {
    WinInfo* winInfo = new WinInfo();
    winInfo->window = window;

    // Decorated Position.
    const QPoint WINDOW_POS = getWindowPosition(window);
    const QSize WINDOW_SIZE = getWindowSize(window);

    const FrameExtents FRAME_EXTENTS = getWindowFrameExtents(window);
    winInfo->windowRect = QRect(
        QPoint(WINDOW_POS.x() - FRAME_EXTENTS.left,
            WINDOW_POS.y() - FRAME_EXTENTS.top),
        QSize(WINDOW_SIZE.width() + FRAME_EXTENTS.left +
            FRAME_EXTENTS.right,
            WINDOW_SIZE.height() + FRAME_EXTENTS.top +
            FRAME_EXTENTS.bottom)
    );


    // Set all other WinInfo fields.
    winInfo->onWorkspace = getWindowDesktop(winInfo->window);
    winInfo->mapState = getWindowMapstate(winInfo->window);

    winInfo->isSticky = (winInfo->onWorkspace == -1) ?
        true : isWindowSticky(winInfo->window);
    winInfo->isDock = isWindowDock(winInfo->window);
    winInfo->isHidden = isWindowHidden(winInfo->window);

    return winInfo;
}

/**
 * Helper to return Window as Hex string.
 */
string
XHelper::getWindowString(const Window window) {
    return string(format("0x0{:x}", static_cast<unsigned int>(window)));
}

/**
 * Helper to return PID as Hex string.
 */
string
XHelper::getPIDAsHexString(const pid_t pid) {
    return string(format("0x0{:x}", (int) pid));
}

/**
 * Debug method prints all WinInfo structs.
 */
void
XHelper::logAllWinInfoStructs() {
    XSync(mDisplay, false);

    vector<WinInfo*> winInfos = getWinInfoList();
    const int WININFO_SIZE = winInfos.size();

    // 0 is desktop, print down from top.
    logWinInfoStructColumns();
    for (int i = WININFO_SIZE - 1; i >= 0; i--) {
        logWinInfo(winInfos[i]);
        delete winInfos[i];
    }

    winInfos.clear();
}

/**
 * Debug method prints column headings for
 * WinInfo structs.
 */
void
XHelper::logWinInfoStructColumns() {
    cout << endl << XCOLOR_GREEN <<
        "---window---  Titlebar Name"
        "                             WS  Map "
        "---Position--  ----Size-----  "
        "Attributes" <<
        XCOLOR_NORMAL << endl;
}

/**
 * Debug method prints a requested windows
 * WinInfo struct.
 */
void
XHelper::logWinInfo(const WinInfo* winInfo) {
    printf("[0x%08lx]  %s  %2i  %2i  %5i , %-5i  %5i "
        ", %-5i  %s%s%s\n",
        winInfo->window, getWindowTitle(winInfo->window).c_str(),
        winInfo->onWorkspace, winInfo->mapState,
        (int) winInfo->windowRect.x(),
        (int) winInfo->windowRect.y(),
        (int) winInfo->windowRect.width(),
        (int) winInfo->windowRect.height(),
        winInfo->isDock ? "dock " : "",
        winInfo->isSticky ? "sticky " : "",
        winInfo->isHidden ? "hidden" : "");
}

/**
 * This method drains & debugs pending display events.
 */
void
XHelper::debugX11EventQueue() {
    XEvent event;

    XFlush(mDisplay);
    while (XPending(mDisplay)) {

        XNextEvent(mDisplay, &event);
        const XAnyEvent* EVENT = (XAnyEvent*) &event;
        debugXAnyEvent(EVENT);
    }
}
/**
 * Helper method to debug XAnyEvent.
 */
void
XHelper::debugXAnyEvent(const XAnyEvent* event) {
    const string THIS_SERIAL = string(format("{:09d}",
        event->serial));
    mEventSerialString = THIS_SERIAL == mPrevEventSerialString ?
        "     " : THIS_SERIAL;
    mPrevEventSerialString = THIS_SERIAL;

    // Type = 3; KeyRelease.
    if (event->type == X11_KEY_RELEASE) {
        debugXKeyEvent((const XKeyEvent*) event);
        return;
    }

    // Type = 12; Expose.
    if (event->type == Expose) {
        debugXExposeEvent((const XExposeEvent*) event);
        return;
    }

    // Type = 17; DestroyNotify.
    if (event->type == DestroyNotify) {
        debugXDestroyWindowEvent((const XDestroyWindowEvent*)
            event);
        return;
    }

    // Type = 18; UnmapNotify.
    if (event->type == UnmapNotify) {
        debugXUnmapEvent((const XUnmapEvent*) event);
        return;
    }

    // Type = 19; MapNotify.
    if (event->type == MapNotify) {
        debugXMapEvent((const XMapEvent*) event);
        return;
    }

    // Type = 21; ReparentNotify.
    if (event->type == ReparentNotify) {
        debugXReparentEvent((const XReparentEvent*) event);
        return;
    }

    // Type = 22; ConfigureNotify.
    if (event->type == ConfigureNotify) {
        debugXConfigureEvent((const XConfigureEvent*) event);
        return;
    }

    // Type = 28; PropertyNotify.
    if (event->type == PropertyNotify) {
        debugXPropertyEvent((const XPropertyEvent*) event);
        return;
    }

    // Type = 33; ClientMessage.
    if (event->type == ClientMessage) {
        debugXClientMessageEvent((const XClientMessageEvent*)
            event);
        return;
    }

    // Type = 6; MotionNotify, ignore - too many.
    if (event->type == MotionNotify) {
        return;
    }

    printf("XAnyEvent            W : 0x%08lx"
        " %9s  %05d"
        "  Type: %02d                    "
        "                  ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event, event->type,
        XPending(event->display));
}

/**
 * Helper method to debug XKeyEvent.
 */
void
XHelper::debugXKeyEvent(const XKeyEvent* event) {
    printf("XKeyEvent            W : 0x%08lx"
        " %9s  %05d"
        "  @ %05d x %05d"
        "                               ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        event->x, event->y,
        XPending(event->display));
}

/**
 * Helper method to debug XExposeEvent.
 */
void
XHelper::debugXExposeEvent(const XExposeEvent* event) {
    printf("XExposeEvent         W : 0x%08lx"
        " %9s  %05d"
        "  %05d x %05d - %05d x %05d  count: %03d     ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        event->x, event->y, event->width, event->height,
        event->count, XPending(event->display));
}

/**
 * Helper method to debug XDestroyWindowEvent.
 */
void
XHelper::debugXDestroyWindowEvent(const XDestroyWindowEvent*
    event) {
    printf("XDestroyWindowEvent  W : 0x%08lx"
        " %9s  %05d"
        "                                                ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        XPending(event->display));
}

/**
 * Helper method to debug XUnmapEvent.
 */
void
XHelper::debugXUnmapEvent(const XUnmapEvent* event) {
    printf("XUnmapEvent          W : 0x%08lx"
        " %9s  %05d"
        "                                                ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        XPending(event->display));
}

/**
 * Helper method to debug XMapEvent.
 */
void
XHelper::debugXMapEvent(const XMapEvent* event) {
    printf("XMapEvent            W : 0x%08lx"
        " %9s  %05d"
        "                                                ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        XPending(event->display));
}

/**
 * Helper method to debug XReparentEvent.
 */
void
XHelper::debugXReparentEvent(const XReparentEvent* event) {
    printf("XReparentEvent       W : 0x%08lx"
        " %9s  %05d"
        "  %05d x %05d"
        "                                 ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        event->x, event->y,
        XPending(event->display));
}

/**
 * Helper method to debug XConfigureEvent.
 */
void
XHelper::debugXConfigureEvent(const XConfigureEvent* event) {
    int posX = event->x;
    int posY = event->y;

    Window unused = X11_NONE;
    if (!XTranslateCoordinates(mDisplay, event->window, RootWindow(
        mDisplay, DefaultScreen(mDisplay)), 0, 0, &posX, &posY, &unused)) {
        posX = event->x;
        posY = event->y;
    }

    printf("XConfigureEvent      W : 0x%08lx"
        " %9s  %05d"
        "  %05d x %05d - %05d x %05d"
        "                 ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        posX, posY, event->width, event->height,
        XPending(event->display));
}

/**
 * Helper method to debug XPropertyEvent.
 */
void
XHelper::debugXPropertyEvent(const XPropertyEvent* event) {
    char* atomName = XGetAtomName(event->display, event->atom);

    printf("XPropertyEvent       W : 0x%08lx"
        " %9s  %05d"
        "  [ %-35s ]"
        "       ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        atomName ? atomName : "",
        XPending(event->display));

    XFree(atomName);
}

/**
 * Helper method to debug XClientMessageEvent.
 */
void
XHelper::debugXClientMessageEvent(const XClientMessageEvent*
    event) {
    printf("XClientMessageEvent  W : 0x%08lx"
        " %9s  %05d"
        "                                                ... %d.\n",
        event->window,
        mEventSerialString.c_str(), event->send_event,
        XPending(event->display));
}
