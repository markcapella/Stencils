
#include "Global.h"

/**
 * SettingsHelper provides a permanant keyed values
 * store for user preferences in a file tied to appName.
 */
SettingsHelper::SettingsHelper() {
}

SettingsHelper::~SettingsHelper() {
    delete mQSettings;
}

/**
 * Getters for window minimum Width & Height.
 */
double
SettingsHelper::getWindowMinimumWidth() {
    return getQSettings()->value("minimumWindowWidth",
        Button::BUTTON_WIDTH * 5).toDouble();
}
double
SettingsHelper::getWindowMinimumHeight() {
    return getQSettings()->value("minimumWindowHeight",
        Button::BUTTON_HEIGHT * 5).toDouble();
}

/**
 * Setters for window minimum Width & Height.
 */
void
SettingsHelper::setWindowMinimumWidth(const double width) {
    const int WINDOW_MINIMUM_WIDTH = Button::BUTTON_WIDTH * 3;
    const int WIDTH = width < WINDOW_MINIMUM_WIDTH ?
        WINDOW_MINIMUM_WIDTH : width;
    return getQSettings()->setValue("minimumWindowWidth", WIDTH);
}
void
SettingsHelper::setWindowMinimumHeight(const double height) {
    const int WINDOW_MINIMUM_HEIGHT = Button::BUTTON_HEIGHT * 3;
    const int HEIGHT = height < WINDOW_MINIMUM_HEIGHT ?
        WINDOW_MINIMUM_HEIGHT : height;
    return getQSettings()->setValue("minimumWindowHeight", HEIGHT);
}

/**
 * Getters for window x / y, width / height.
 */
double
SettingsHelper::getWindowXPos() {
    return getQSettings()->value("windowXPos", -1).toDouble();
}
double
SettingsHelper::getWindowYPos() {
    return getQSettings()->value("windowYPos", -1).toDouble();
}
double
SettingsHelper::getWindowWidth() {
    return getQSettings()->value("windowWidth", -1).toDouble();
}
double
SettingsHelper::getWindowHeight() {
    return getQSettings()->value("windowHeight", -1).toDouble();
}

/**
 * Setters for window x / y, width / height.
 */
void
SettingsHelper::setWindowXPos(const double xPos) {
    if (xPos != getWindowXPos()) {
        getQSettings()->setValue("windowXPos", xPos);
    }
}
void
SettingsHelper::setWindowYPos(const double yPos) {
    if (yPos != getWindowYPos()) {
        getQSettings()->setValue("windowYPos", yPos);
    }
}
void
SettingsHelper::setWindowWidth(const double width) {
    if (width != getWindowWidth()) {
        getQSettings()->setValue("windowWidth", width);
    }
}
void
SettingsHelper::setWindowHeight(const double height) {
    if (height != getWindowHeight()) {
        getQSettings()->setValue("windowHeight", height);
    }
}

/**
 * Getters for canvas x & y, w & h.
 */
double
SettingsHelper::getCanvasXPos() {
    return getQSettings()->value("canvasXPos", -1).toDouble();
}
double
SettingsHelper::getCanvasYPos() {
    return getQSettings()->value("canvasYPos", -1).toDouble();
}
double
SettingsHelper::getCanvasWidth() {
    return getQSettings()->value("canvasWidth", 1000).toDouble();
}
double
SettingsHelper::getCanvasHeight() {
    return getQSettings()->value("canvasHeight", 600).toDouble();
}

/**
 * Setters for canvas x & y, w & h.
 */
void
SettingsHelper::setCanvasXPos(const double xPos) {
    if (xPos != getCanvasXPos()) {
        getQSettings()->setValue("canvasXPos", xPos);
    }
}
void
SettingsHelper::setCanvasYPos(const double yPos) {
    if (yPos != getCanvasYPos()) {
        getQSettings()->setValue("canvasYPos", yPos);
    }
}
void
SettingsHelper::setCanvasWidth(const double width) {
    if (width != getCanvasWidth()) {
        getQSettings()->setValue("canvasWidth", width);
    }
}
void
SettingsHelper::setCanvasHeight(const double height) {
    if (height != getCanvasHeight()) {
        getQSettings()->setValue("canvasHeight", height);
    }
}

/**
 * Getters & Setters for Config Dialog w & h.
 */
double
SettingsHelper::getConfigDialogWidth() {
    return getQSettings()->value("configDialogWidth", 575).toDouble();
}

void
SettingsHelper::setConfigDialogWidth(const double width) {
    getQSettings()->setValue("configDialogWidth", width);
}

double
SettingsHelper::getConfigDialogHeight() {
    return getQSettings()->value("configDialogHeight", 525).toDouble();
}
void
SettingsHelper::setConfigDialogHeight(const double height) {
    getQSettings()->setValue("configDialogHeight", height);
}

/**
 * Getters & setters of window config mode.
 */
bool
SettingsHelper::getConfigMode() {
    return getQSettings()->value("inConfigMode", true).toBool();
}
void
SettingsHelper::setConfigMode(const bool state) {
    getQSettings()->setValue("inConfigMode", state);

    getQSettings()->sync();
}

/**
 * Getters & setters for user configurable bool settings.
 */
bool
SettingsHelper::getBoolSetting(const QString setting) {
    const bool RESULT = getQSettings()->value(setting,
        getSettingsDefaultValue(setting)).toBool();
    return RESULT;
}

void
SettingsHelper::setBoolSetting(const QString setting,
    const bool value) {
    getQSettings()->setValue(setting, value);
}

/**
 * Getters & setters for user configurable int settings.
 */
int
SettingsHelper::getIntSetting(const QString setting) {
    const int RESULT = getQSettings()->value(setting,
        getSettingsDefaultValue(setting)).toInt();
    return RESULT;
}

void
SettingsHelper::setIntSetting(const QString setting,
    const int value) {
    getQSettings()->setValue(setting, value);
}

/**
 * Getter for user configurable XRenderColor settings.
 */
XRenderColor
SettingsHelper::getColorSetting(const QString setting) {
    const QColor COLOR = QColor(getQSettings()->value(
        setting, getSettingsDefaultValue(setting)).toString());

    XRenderColor xColor;
    xColor.red   = (COLOR.red() << 8) | 0xff;
    xColor.green = (COLOR.green() << 8) | 0xff;
    xColor.blue  = (COLOR.blue() << 8) | 0xff;
    xColor.alpha = (COLOR.alpha() << 8) | 0xff;
    return xColor;
}

/**
 * Getters & setters for user configurable string settings.
 */
QString
SettingsHelper::getStringSetting(const QString setting) {
    const QString RESULT = getQSettings()->value(setting,
        getSettingsDefaultValue(setting)).toString();
    return RESULT;
}

void
SettingsHelper::setStringSetting(const QString setting,
    const QString value) {
    getQSettings()->setValue(setting, value);
}

/**
 * Each runtime start we ensure Settings keys & default values
 * are flushed to .ini file for ConfigDialog to load & modify.
 */
void
SettingsHelper::ensureSettingsAreConfigurable() {
    const int INITIAL_SETTINGS_SIZE = PROPERTIES.size();

    for (int i = 0; i < INITIAL_SETTINGS_SIZE; i++) {
        const SettingsProperty property = PROPERTIES[i];
        const QVariant SETTING_VARIANT =
            getQSettings()->value(property.name);
        if (!SETTING_VARIANT.isValid()) {
            getQSettings()->setValue(property.name, property.initialValue);
        }
    }

    mSettingsHelper->getQSettings()->sync();
}

/**
 * Return the value type of a Setting by key.
 */
SettingsHelper::SettingsPropertyType
SettingsHelper::getSettingsValueType(const QString key) {
    const int SETTINGS_SIZE = PROPERTIES.size();

    for (int i = 0; i < SETTINGS_SIZE; i++) {
        const SettingsProperty THIS_SETTING = PROPERTIES[i];
        if (key == THIS_SETTING.name) {
            return THIS_SETTING.valueType;
        }
    }
    return NONE_VALUETYPE;
}

/**
 * Return the default value of a Setting by key.
 */
QString
SettingsHelper::getSettingsDefaultValue(const QString key) {
    QString resultValue = "";
    const int SETTINGS_SIZE = PROPERTIES.size();

    for (int i = 0; i < SETTINGS_SIZE; i++) {
        const SettingsProperty THIS_SETTING = PROPERTIES[i];
        if (key == THIS_SETTING.name) {
            resultValue = THIS_SETTING.initialValue;
            break;
        }
    }
    return resultValue;
}

/**
 * Get a Minimum int value to load a UI widget.
 */
int
SettingsHelper::getSettingsIntRangeMinimum(const QString key) {
    if (key == PREFERRED_DESKTOP) {
       return -1;
    }

    int resultValue = numeric_limits<int>::min();
    const int SETTINGS_SIZE = PROPERTIES.size();

    for (int i = 0; i < SETTINGS_SIZE; i++) {
        const SettingsProperty THIS_SETTING = PROPERTIES[i];
        if (key == THIS_SETTING.name) {
            resultValue = THIS_SETTING.rangeMinimum;
            break;
        }
    }
    return resultValue;
}

/**
 * Get a Maximum int value to load a UI widget.
 */
int
SettingsHelper::getSettingsIntRangeMaximum(const QString key) {
    if (key == PREFERRED_DESKTOP) {
        return mXHelper->getMaximumDesktops() - 1;
    }

    int resultValue = numeric_limits<int>::max();
    const int SETTINGS_SIZE = PROPERTIES.size();

    for (int i = 0; i < SETTINGS_SIZE; i++) {
        const SettingsProperty THIS_SETTING = PROPERTIES[i];
        if (key == THIS_SETTING.name) {
            resultValue = THIS_SETTING.rangeMaximum;
            break;
        }
    }
    return resultValue;
}

/**
 * Helper to return a new QSettings object for pref
 * access based on our appName.
 */
QSettings*
SettingsHelper::getQSettings() {
    if (!mQSettings) {
        mQSettings = new QSettings(getQSettingsFile(),
            QSettings::IniFormat);
    }
    return mQSettings;
}

/**
 * Helper to return a QSettings filename from appName.
 */
QString
SettingsHelper::getQSettingsFile() {
    return getenv("HOME") + QStringLiteral("/.config/") +
        QString(APP_NAME) + "/" + mRecentsHelper->
            getAppRecentsName() + QStringLiteral(".ini");
}
