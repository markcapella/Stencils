
#pragma once

/**
 * SettingsHelper provides a permanant keyed values
 * store for user preferences in a file tied to appName.
 */

class SettingsHelper {

    public:
        /**
         * Basic App default settings.
         */
        static inline const int MINIMUM_WINDOW_WIDTH  = Button::BUTTON_WIDTH * 3; // 48
        static inline const int MINIMUM_WINDOW_HEIGHT = Button::BUTTON_WIDTH * 3; // 48

        static inline const int DEFAULT_CANVAS_WIDTH  = 480;
        static inline const int DEFAULT_CANVAS_HEIGHT = 480;

        static inline const int DEFAULT_CONFIG_DIALOG_WIDTH  = 575;
        static inline const int DEFAULT_CONFIG_DIALOG_HEIGHT = 525;

        // Tab groups.
        static inline const QString GENERAL_TABNAME              = "General";
        static inline const QString BACKGROUND_TABNAME           = "Background";
        static inline const QString ADVANCED_TABNAME             = "Advanced";

        /**
         * Configurable Settings strings.
         */
        static inline const QString ANIMATION_FLAVOR             = "Animation Flavor";
        static inline const QString ANIMATION_SPEED              = "Animation Speed";
        static inline const QString ANIMATION_OPACITY            = "Animation Opacity";

        static inline const QString DOT_SIZE                     = "Dot Size";
        static inline const QString TRAIL_LENGTH                 = "Trail Length";

        static inline const QString ENABLE_TRAIL_COLOR           = "Enable Trail Color";
        static inline const QString TRAIL_COLOR                  = "Trail Color";

        static inline const QString ENABLE_BACKGROUND            = "Enable Background";
        static inline const QString BACKGROUND_SIZE              = "Background Size";
        static inline const QString BACKGROUND_COLOR             = "Background Color";
        static inline const QString BACKGROUND_OPACITY           = "Background Opacity";

        static inline const QString APP_LANGUAGE                 = "Language";

        static inline const QString ON_TOP_INSTEAD               = "Stick to Top";
        static inline const QString ALLOW_DESKTOP_DRAG           = "Allow Desktop Drag";
        static inline const QString PREFERRED_DESKTOP            = "Preferred Desktop";
        static inline const QString DESKTOP_OVERHANG             = "Allow Desktop Overhang";

        static inline const QString AUTOHIDE_CONTROLS            = "Auto hide Controls";
        static inline const QString AUTOHIDE_DELAY               = "Auto hide Delay";

        static inline const QString SHOW_SETTINGS_HINTS          = "Show Settings Hints";
        static inline const QString SHOW_ICONS_ON_BUTTONS        = "Show Icons on Buttons";

        /**
         * Configurable Settings hint strings.
         */
        static inline const QString ANIMATION_FLAVOR_HINT        = "Select the animation flavor, from lethargic to quick.";
        static inline const QString ANIMATION_SPEED_HINT         = "Select the animation speed, from slowest to fastest.";
        static inline const QString ANIMATION_OPACITY_HINT       = "Select the Animation Opacity, from low to full color.";

        static inline const QString DOT_SIZE_HINT                = "Select the animation dot size, from smaller to larger.";
        static inline const QString TRAIL_LENGTH_HINT            = "Select the animation trail length, from shortest to longest.";

        static inline const QString ENABLE_TRAIL_COLOR_HINT      = "Enable Trail Color selection, other than the default random.";
        static inline const QString TRAIL_COLOR_HINT             = "Select a Trail Color, other that the default random.";

        static inline const QString ENABLE_BACKGROUND_HINT       = "Select whether or not to display a background.";
        static inline const QString BACKGROUND_SIZE_HINT         = "Select the background size.";
        static inline const QString BACKGROUND_COLOR_HINT        = "Select the background color.";
        static inline const QString BACKGROUND_OPACITY_HINT      = "Select the background color opacity.";

        static inline const QString APP_LANGUAGE_HINT            = "Select the language used in these dialogs.";

        static inline const QString ON_TOP_INSTEAD_HINT          = "Enable the widget to stay above other windows, instead of below all others.";
        static inline const QString ALLOW_DESKTOP_DRAG_HINT      = "Enable or disable the ability to drag the widget to a different desktop.";
        static inline const QString PREFERRED_DESKTOP_HINT       = "Enable the widget on all desktops, or on one preferred desktop.";
        static inline const QString DESKTOP_OVERHANG_HINT        = "Enable the widget to extend beyond the right or bottom edges of the desktop.";

        static inline const QString AUTOHIDE_CONTROLS_HINT       = "Enable or disable automatic hide of the control buttons.";
        static inline const QString AUTOHIDE_DELAY_HINT          = "Select the delay for automatic hide of the control buttons.";

        static inline const QString SHOW_SETTINGS_HINTS_HINT     = "Enable or disable display of these settings descriptions on mouse hover.";
        static inline const QString SHOW_ICONS_ON_BUTTONS_HINT   = "Enable or disable icon display in Dialog buttons.";

        // Settings property type.
        enum SettingsPropertyType {
            NONE_VALUETYPE, DIVIDER_VALUETYPE,
            BOOL_VALUETYPE, COLOR_VALUETYPE, SLIDER_VALUETYPE,
            COMBOBOX_VALUETYPE
        };

        // Settings property struct.
        struct SettingsProperty {
            QString tabname = "";
            QString name = "";
            QString hint = "";
            SettingsPropertyType valueType = NONE_VALUETYPE;
            QString initialValue = "";
            int rangeMinimum = numeric_limits<int>::min();
            int rangeMaximum = numeric_limits<int>::max();
        };

        // App settings property configurables. Entries determine
        // order of appearance in Dialog.
        static inline const vector<SettingsProperty> PROPERTIES = {

            // Widget Tab.

            { .tabname = GENERAL_TABNAME, .name = ANIMATION_FLAVOR,
              .hint = ANIMATION_FLAVOR_HINT,
              .valueType = SLIDER_VALUETYPE, .initialValue = "5",
              .rangeMinimum = 0, .rangeMaximum = 5
            },
            { .tabname = GENERAL_TABNAME, .name = ANIMATION_SPEED,
              .hint = ANIMATION_SPEED_HINT,
              .valueType = SLIDER_VALUETYPE, .initialValue = "100",
              .rangeMinimum = 25, .rangeMaximum = 500
            },
            { .tabname = GENERAL_TABNAME, .name = ANIMATION_OPACITY,
              .hint = ANIMATION_OPACITY_HINT,
              .valueType = SLIDER_VALUETYPE, .initialValue = "255",
              .rangeMinimum = 5, .rangeMaximum = 255
            },

            { .tabname = GENERAL_TABNAME, .name = "divider0", .hint = "",
              .valueType = DIVIDER_VALUETYPE, .initialValue = "5",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            { .tabname = GENERAL_TABNAME, .name = DOT_SIZE,
              .hint = DOT_SIZE_HINT,
              .valueType = SLIDER_VALUETYPE, .initialValue = "3",
              .rangeMinimum = 2, .rangeMaximum = 15
            },
            { .tabname = GENERAL_TABNAME, .name = TRAIL_LENGTH,
              .hint = TRAIL_LENGTH_HINT,
              .valueType = SLIDER_VALUETYPE, .initialValue = "2",
              .rangeMinimum = 0, .rangeMaximum = 4
            },

            { .tabname = GENERAL_TABNAME, .name = "divider1", .hint = "",
              .valueType = DIVIDER_VALUETYPE, .initialValue = "5",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            { .tabname = GENERAL_TABNAME, .name = ENABLE_TRAIL_COLOR,
              .hint = ENABLE_TRAIL_COLOR_HINT,
              .valueType = BOOL_VALUETYPE, .initialValue = "false",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .tabname = GENERAL_TABNAME, .name = TRAIL_COLOR,
              .hint = TRAIL_COLOR_HINT,
              .valueType = COLOR_VALUETYPE, .initialValue = "#ff00ff",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            // Background Tab.

            { .tabname = BACKGROUND_TABNAME, .name = ENABLE_BACKGROUND,
              .hint = ENABLE_BACKGROUND_HINT,
              .valueType = BOOL_VALUETYPE, .initialValue = "true",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            { .tabname = BACKGROUND_TABNAME, .name = "divider2", .hint = "",
              .valueType = DIVIDER_VALUETYPE, .initialValue = "5",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            { .tabname = BACKGROUND_TABNAME, .name = BACKGROUND_SIZE,
              .hint = BACKGROUND_SIZE_HINT,
              .valueType = SLIDER_VALUETYPE, .initialValue = "100",
              .rangeMinimum = 10, .rangeMaximum = 150
            },
            { .tabname = BACKGROUND_TABNAME, .name = BACKGROUND_COLOR,
              .hint = BACKGROUND_COLOR_HINT,
              .valueType = COLOR_VALUETYPE, .initialValue = "#ff00ff",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .tabname = BACKGROUND_TABNAME, .name = BACKGROUND_OPACITY,
              .hint = BACKGROUND_OPACITY_HINT,
              .valueType = SLIDER_VALUETYPE, .initialValue = "192",
              .rangeMinimum = 5, .rangeMaximum = 255
            },

            // Advanced Widget Tab.

            { .tabname = ADVANCED_TABNAME, .name = APP_LANGUAGE,
              .hint = APP_LANGUAGE_HINT,
              .valueType = COMBOBOX_VALUETYPE, .initialValue = "en",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            { .tabname = ADVANCED_TABNAME, .name = "divider3", .hint = "",
              .valueType = DIVIDER_VALUETYPE, .initialValue = "5",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            { .tabname = ADVANCED_TABNAME, .name = ON_TOP_INSTEAD,
              .hint = ON_TOP_INSTEAD_HINT,
              .valueType = BOOL_VALUETYPE, .initialValue = "true",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .tabname = ADVANCED_TABNAME, .name = ALLOW_DESKTOP_DRAG,
              .hint = ALLOW_DESKTOP_DRAG_HINT,
              .valueType = BOOL_VALUETYPE, .initialValue = "true",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .tabname = ADVANCED_TABNAME, .name = PREFERRED_DESKTOP,
              .hint = PREFERRED_DESKTOP_HINT,
              .valueType = SLIDER_VALUETYPE, .initialValue = "-1",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .tabname = ADVANCED_TABNAME, .name = DESKTOP_OVERHANG,
              .hint = DESKTOP_OVERHANG_HINT,
              .valueType = BOOL_VALUETYPE, .initialValue = "false",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            { .tabname = ADVANCED_TABNAME, .name = "divider4", .hint = "",
              .valueType = DIVIDER_VALUETYPE, .initialValue = "5",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            { .tabname = ADVANCED_TABNAME, .name = AUTOHIDE_CONTROLS,
              .hint = AUTOHIDE_CONTROLS_HINT,
              .valueType = BOOL_VALUETYPE, .initialValue = "false",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },
            { .tabname = ADVANCED_TABNAME, .name = AUTOHIDE_DELAY,
              .hint = AUTOHIDE_DELAY_HINT,
              .valueType = SLIDER_VALUETYPE, .initialValue = "4",
              .rangeMinimum = 1, .rangeMaximum = 9
            },

            { .tabname = ADVANCED_TABNAME, .name = "divider5", .hint = "",
              .valueType = DIVIDER_VALUETYPE, .initialValue = "5",
              .rangeMinimum = numeric_limits<int>::min(),
              .rangeMaximum = numeric_limits<int>::max()
            },

            { .tabname = ADVANCED_TABNAME, .name = SHOW_SETTINGS_HINTS,
              .hint = SHOW_SETTINGS_HINTS_HINT,
              .valueType = BOOL_VALUETYPE, .initialValue = "true",
              .rangeMinimum = std::numeric_limits<int>::min(),
              .rangeMaximum = std::numeric_limits<int>::max()
            },
            { .tabname = ADVANCED_TABNAME, .name = SHOW_ICONS_ON_BUTTONS,
              .hint = SHOW_ICONS_ON_BUTTONS_HINT,
              .valueType = BOOL_VALUETYPE, .initialValue = "true",
              .rangeMinimum = std::numeric_limits<int>::min(),
              .rangeMaximum = std::numeric_limits<int>::max()
            }
        };

        SettingsHelper();
        ~SettingsHelper();

        /**
         * Getters for window minimum Width & Height.
         */
        double getWindowMinimumWidth();
        double getWindowMinimumHeight();

        /**
         * Setters for window minimum Width & Height.
         */
        void setWindowMinimumWidth(const double width);
        void setWindowMinimumHeight(const double height);

        /**
         * Getters for window x & y, w & h.
         */
        double getWindowXPos();
        double getWindowYPos();
        double getWindowWidth();
        double getWindowHeight();

        /**
         * Setters for window x & y, w & h.
         */
        void setWindowXPos(const double xPos);
        void setWindowYPos(const double yPos);
        void setWindowWidth(const double width);
        void setWindowHeight(const double height);

        /**
         * Getters for canvas x & y, w & h.
         */
        double getCanvasXPos();
        double getCanvasYPos();
        double getCanvasWidth();
        double getCanvasHeight();

        /**
         * Setters for canvas x & y, w & h.
         */
        void setCanvasXPos(const double xPos);
        void setCanvasYPos(const double yPos);
        void setCanvasWidth(const double width);
        void setCanvasHeight(const double height);

        /**
         * Getters & Setters for Config Dialog w & h.
         */
        double getConfigDialogWidth();
        void setConfigDialogWidth(const double width);

        double getConfigDialogHeight();
        void setConfigDialogHeight(const double height);

        /**
         * Getters & setters of window config mode.
         */
        bool getConfigMode();
        void setConfigMode(const bool state);

        /**
         * Getters & setters for user configurable bool settings.
         */
        bool getBoolSetting(const QString setting);
        void setBoolSetting(const QString setting, const bool value);

        /**
         * Getters & setters for user configurable int settings.
         */
        int getIntSetting(const QString setting);
        void setIntSetting(const QString setting, const int value);

        /**
         * Getter for user configurable XRenderColor settings.
         */
        XRenderColor getColorSetting(const QString setting);

        /**
         * Getters & setters for user configurable string settings.
         */
        QString getStringSetting(const QString setting);
        void setStringSetting(const QString setting,
            const QString value);


        /**
         * Return the value type of a Setting by key.
         */
        SettingsPropertyType getSettingsValueType(const QString key);

        /**
         * Return the default value of a Setting by key.
         */
        QString getSettingsDefaultValue(const QString key);

        /**
         * Get a Minimum int value to load a UI widget.
         */
        int getSettingsIntRangeMinimum(const QString key);

        /**
         * Get a Maximum int value to load a UI widget.
         */
        int getSettingsIntRangeMaximum(const QString key);

        /**
         * Helper to return a new QSettings object for pref
         * access based on our appName.
         */
        QSettings* getQSettings();

        /**
         * Each runtime start we ensure Settings keys & default values
         * are flushed to .ini file for ConfigDialog to load & modify.
         */
        void ensureSettingsAreConfigurable();

    private:
        /**
         * Helper to return a QSettings filename from appName.
         */
        QString getQSettingsFile();

        /**
         * Members.
         */
        QString mSettingsApp = "";

        QSettings* mQSettings = nullptr;

};
