
// App Headers.
#include "Global.h"

// Qt Headers.
#include <QStyleFactory>

/**
 * Simple class to represent a ConfigDialog.
 */
ConfigDialog::ConfigDialog(QWidget* parent) : QDialog(parent) {
    setWindowFlags(Qt::Dialog | Qt::Tool);
    resize(mSettingsHelper->getConfigDialogWidth(),
        mSettingsHelper->getConfigDialogHeight());

    // Set the window title.
    const QString FIRST_RECENTS_NAME = mRecentsHelper->RECENTS_NAMES[0];
    const QString APP_RECENT_NAME = mRecentsHelper->getAppRecentsName();

    QString TITLE = QString(APP_NAME);
    if (APP_RECENT_NAME != FIRST_RECENTS_NAME) {
        TITLE += " " + I18N(APP_RECENT_NAME);
    }
    TITLE += " " + I18N("Settings");
    setWindowTitle(QString(TITLE));

    // Init tab-row getters/setters.
    initFormRowGetterSetters();

    // Create a form layout for each tab group.
    for (int tab = 0; tab < mSettingsTabs.size(); tab++) {
        mSettingsTabs[tab].form = new QFormLayout();
        mSettingsTabs[tab].form->setContentsMargins(
            0, FORM_TOP_BOTTOM_SPACING,
            0, FORM_TOP_BOTTOM_SPACING);
        mSettingsTabs[tab].form->setVerticalSpacing(
            FORM_LAYOUT_ROW_SPACING);
        mSettingsTabs[tab].form->setLabelAlignment(Qt::AlignRight);
        mSettingsTabs[tab].form->setFormAlignment(Qt::AlignLeft);
    }

    // Create dialog, forms, & controls.
    createConfigDialog();

    // The whole thing wraps up into vbox layout.
    mTabWidget = new QTabWidget(this);
    mMainLayout = new QVBoxLayout(this);
    mMainLayout->addWidget(mTabWidget);

    // Add each formlayout to a formcontainer.
    // Center each form vertically and horizontally.
    for (int tab = 0; tab < mSettingsTabs.size(); tab++) {
        QWidget* formContainer = new QWidget(this);
        QVBoxLayout* containerLayout = new QVBoxLayout(formContainer);
        containerLayout->addStretch();

        QHBoxLayout* formLayout = new QHBoxLayout();
        formLayout->setContentsMargins(0, 0, 0, 0);
        formLayout->addStretch();
        formLayout->addLayout(mSettingsTabs[tab].form);
        formLayout->addStretch();

        containerLayout->addLayout(formLayout);
        containerLayout->addStretch();

        QScrollArea* tabScrollArea = new QScrollArea(mTabWidget);
        tabScrollArea->setWidgetResizable(true);
        tabScrollArea->setWidget(formContainer);
        mTabWidget->addTab(tabScrollArea, I18N(
            mSettingsTabs[tab].tabName));
    }


    // Create all buttons for the layout.
    mResetButton = new QPushButton(I18N("Reset"), this);
    mAboutButton = new QPushButton(I18N("About"), this);
    mOkButton = new QPushButton(I18N("Ok"), this);
    mApplyButton = new QPushButton(I18N("Apply"), this);
    mCancelButton = new QPushButton(I18N("Cancel"), this);

    // Ensure nothing defaults to having focus.
    mResetButton->setAutoDefault(false);
    mAboutButton->setAutoDefault(false);
    mOkButton->setAutoDefault(false);
    mApplyButton->setAutoDefault(false);
    mCancelButton->setAutoDefault(false);

    // Set or clear Tab & Button icons.
    setDialogIcons();

    // Create Buttons Layout, add all buttons.
    mButtonLayout = new QHBoxLayout();
    mButtonLayout->addWidget(mResetButton);
    mButtonLayout->addWidget(mAboutButton);
    mButtonLayout->addStretch();
    mButtonLayout->addWidget(mOkButton);
    mButtonLayout->addWidget(mApplyButton);
    mButtonLayout->addWidget(mCancelButton);

    // Add buttons widget to layout & set as Layout.
    mMainLayout->addLayout(mButtonLayout);
    setLayout(mMainLayout);

    // Connect all button click signals.
    connect(mResetButton, &QPushButton::clicked, this,
        &ConfigDialog::loadConfigDialogWithDefaults);
    connect(mAboutButton, &QPushButton::clicked, this,
        &ConfigDialog::showAboutDialog);

    connect(mOkButton, &QPushButton::clicked, this,
        &ConfigDialog::okConfigDialog);
    connect(mApplyButton, &QPushButton::clicked, this,
        &ConfigDialog::acceptConfigDialog);
    connect(mCancelButton, &QPushButton::clicked, this,
        &ConfigDialog::reject);

    // Init settings change list, size / value.
    mSettingChanges.fill(false, SettingsHelper::PROPERTIES.size());
}

/**
 * Init per-tab Form-Row Helper getters and setters. These
 * get & set Settings by row in each of the Dialog tab-forms.
 */
void
ConfigDialog::initFormRowGetterSetters() {
    mSettingsTabs.clear();

    for (int row = 0; row < SettingsHelper::PROPERTIES.size(); row++) {
        const SettingsHelper::SettingsProperty THIS_SETTING =
            SettingsHelper::PROPERTIES[row];

        // Start a new tab group when the tab name changes.
        if (mSettingsTabs.empty() || mSettingsTabs.back().tabName !=
            THIS_SETTING.tabname) {
            mSettingsTabs.push_back({ THIS_SETTING.tabname, 0, nullptr });
        }

        // Count settings in the current tab group.
        mSettingsTabs.back().settingCount++;
    }
}

/**
 * This helper called from createConfigDialog() adds a setting
 * Edit Widget or a Divider to the form that contains the row #.
 */
void
ConfigDialog::addFormRow(const int row, const QString key,
    QWidget* widget) {

    if (row < 0 || row >= SettingsHelper::PROPERTIES.size()) {
        return;
    }

    const QString TAB_NAME = SettingsHelper::PROPERTIES[row].tabname;

    for (int tab = 0; tab < mSettingsTabs.size(); tab++) {
        if (mSettingsTabs[tab].tabName == TAB_NAME) {
            if (mSettingsTabs[tab].form) {
                mSettingsTabs[tab].form->addRow(key, widget);
            }
            return;
        }
    }
}

/**
 * This helper called from createConfigDialog() is used to
 * retrieve the label widget associated with a setting row,
 * for displaying translated floating hints.
 */
QWidget*
ConfigDialog::getLabelWidgetFromFormRow(QWidget* widget,
    const int row) {

    if (row < 0 || row >= SettingsHelper::PROPERTIES.size()) {
        return nullptr;
    }

    int formRow = row;
    for (int tab = 0; tab < mSettingsTabs.size(); tab++) {
        if (formRow < mSettingsTabs[tab].settingCount) {
            if (mSettingsTabs[tab].form) {
                return mSettingsTabs[tab].form->labelForField(widget);
            }
            return nullptr;
        }
        formRow -= mSettingsTabs[tab].settingCount;
    }

    return nullptr;
}

/**
 * This helper called from loadConfigDialog(),
 * loadConfigDialogWithDefaults() & acceptConfigDialog()
 * retrieves an Edit Widget from the form containing the
 * specified settings row, for inspection and modification.
 */
QWidget*
ConfigDialog::getFieldRoleWidgetFromFormRow(const int row) {

    if (row < 0 || row >= SettingsHelper::PROPERTIES.size()) {
        return nullptr;
    }

    int formRow = row;
    for (int tab = 0; tab < mSettingsTabs.size(); tab++) {
        if (formRow < mSettingsTabs[tab].settingCount) {
            if (mSettingsTabs[tab].form) {
                const QLayoutItem* FIELD_ITEM = mSettingsTabs[tab].
                    form->itemAt(formRow, QFormLayout::FieldRole);
                return FIELD_ITEM ? FIELD_ITEM->widget() : nullptr;
            }
            return nullptr;
        }
        formRow -= mSettingsTabs[tab].settingCount;
    }

    return nullptr;
}

/**
 * This helper called from translateConfigDialog() is used to
 * retrieve the Label Role layout item from the form containing
 * the specified settings row, when user changes preferred app
 * language.
 */
QLayoutItem*
ConfigDialog::getLabelRoleLayoutFromFormRow(const int row) {

    if (row < 0 || row >= SettingsHelper::PROPERTIES.size()) {
        return nullptr;
    }

    int formRow = row;
    for (int tab = 0; tab < mSettingsTabs.size(); tab++) {
        if (formRow < mSettingsTabs[tab].settingCount) {
            if (mSettingsTabs[tab].form) {
                return mSettingsTabs[tab].form->
                    itemAt(formRow, QFormLayout::LabelRole);
            }
            return nullptr;
        }
        formRow -= mSettingsTabs[tab].settingCount;
    }

    return nullptr;
}

/**
 * Translate Settings to desired language for display.
 */
void
ConfigDialog::translateConfigDialog() {
    // Set the window title.
    const QString FIRST_RECENTS_NAME = mRecentsHelper->RECENTS_NAMES[0];
    const QString APP_RECENT_NAME = mRecentsHelper->getAppRecentsName();

    QString TITLE = QString(APP_NAME);
    if (APP_RECENT_NAME != FIRST_RECENTS_NAME) {
        TITLE += " " + I18N(APP_RECENT_NAME);
    }
    TITLE += " " + I18N("Settings");
    setWindowTitle(QString(TITLE));

    for (int row = 0; row < SettingsHelper::PROPERTIES.size(); row++) {
        const SettingsHelper::SettingsProperty THIS_SETTING =
            SettingsHelper::PROPERTIES[row];

        // Ignore Divider lines.
        if (THIS_SETTING.valueType == SettingsHelper::DIVIDER_VALUETYPE) {
            continue;
        }

        // All others get re-translated.
        const QLayoutItem* ROW = getLabelRoleLayoutFromFormRow(row);
        if (ROW) {
            QLabel* label = qobject_cast<QLabel*>(ROW->widget());
            if (label) {
                const QString VALUE = I18N(THIS_SETTING.name);
                label->setText(VALUE);
            }
        }
    }

    // Retranslate tab titles.
    for (int tab = 0; tab < mSettingsTabs.size(); tab++) {
        mTabWidget->setTabText(tab, I18N(mSettingsTabs[tab].tabName));
    }

    // Retranslate & reset controls.
    mResetButton->setText(I18N("Reset"));
    mAboutButton->setText(I18N("About"));
    mOkButton->setText(I18N("Ok"));
    mApplyButton->setText(I18N("Apply"));
    mCancelButton->setText(I18N("Cancel"));

    mResetButton->clearFocus();
    mAboutButton->clearFocus();
    mOkButton->clearFocus();
    mApplyButton->clearFocus();
    mCancelButton->clearFocus();
}

/**
 * Load UI form with values from .Ini.
 */
void
ConfigDialog::loadConfigDialog() {

    for (int row = 0; row < SettingsHelper::PROPERTIES.size(); row++) {
        const SettingsHelper::SettingsProperty THIS_SETTING =
            SettingsHelper::PROPERTIES[row];

        const QString THIS_TABNAME = THIS_SETTING.tabname;
        const QString THIS_KEY = THIS_SETTING.name;
        const SettingsHelper::SettingsPropertyType THIS_VALUETYPE =
            THIS_SETTING.valueType;
        const QString THIS_DEFAULT_VALUE = THIS_SETTING.initialValue;

        // Ignore Divider lines.
        if (THIS_VALUETYPE == SettingsHelper::DIVIDER_VALUETYPE) {
            continue;
        }

        // Get QCheckBox for Booleans.
        if (THIS_VALUETYPE == SettingsHelper::BOOL_VALUETYPE) {
            QCheckBox* checkboxWidget = qobject_cast<QCheckBox*>
                (getFieldRoleWidgetFromFormRow(row));
            if (checkboxWidget) {
                const QString VALUE = mSettingsHelper->getQSettings()->
                    value(THIS_KEY, THIS_DEFAULT_VALUE).toString();
                checkboxWidget->setCheckState(VALUE == "true" ?
                    Qt::Checked : Qt::Unchecked );
            }
            continue;
        }

        // Get QSlider for Sliders.
        if (THIS_VALUETYPE == SettingsHelper::SLIDER_VALUETYPE) {
            QSlider* sliderEditWidget = qobject_cast<QSlider*>
                (getFieldRoleWidgetFromFormRow(row));
            if (sliderEditWidget) {
                sliderEditWidget->setMinimum(mSettingsHelper->
                    getSettingsIntRangeMinimum(THIS_KEY));
                sliderEditWidget->setMaximum(mSettingsHelper->
                    getSettingsIntRangeMaximum(THIS_KEY));
                const int VALUE = mSettingsHelper->getIntSetting(
                        THIS_KEY);
                sliderEditWidget->setSliderPosition(VALUE);
            }
            continue;
        }

        // Get QColorButton for Colors.
        if (THIS_VALUETYPE == SettingsHelper::COLOR_VALUETYPE) {
            ColorButton* colorButtonWidget = qobject_cast<ColorButton*>
                (getFieldRoleWidgetFromFormRow(row));
            if (colorButtonWidget) {
                const QString VALUE = mSettingsHelper->getQSettings()->
                    value(THIS_KEY, THIS_DEFAULT_VALUE).toString();
                colorButtonWidget->setButtonColor(QColor(VALUE));
            }
            continue;
        }

        // Get QComboBox for Language.
        if (THIS_VALUETYPE == SettingsHelper::COMBOBOX_VALUETYPE &&
            THIS_KEY == SettingsHelper::APP_LANGUAGE) {
            QComboBox* langComboWidget = qobject_cast<QComboBox*>
                (getFieldRoleWidgetFromFormRow(row));
            if (langComboWidget) {
                const QString LANG = mSettingsHelper->
                    getStringSetting(SettingsHelper::APP_LANGUAGE);
                const int LANG_INDEX = ALL_LANGUAGES.indexOf(LANG);
                langComboWidget->setCurrentIndex(LANG_INDEX);
            }
            continue;
        }
    }

    // Init Apply button after load.
    mSettingChanges.fill(false);
    mApplyButton->setEnabled(false);
}

/**
 * Load dialog with DEFAULT settings values.
 */
void
ConfigDialog::loadConfigDialogWithDefaults() {

    for (int row = 0; row < SettingsHelper::PROPERTIES.size(); row++) {
        const SettingsHelper::SettingsProperty THIS_SETTING =
            SettingsHelper::PROPERTIES[row];

        const QString THIS_KEY = THIS_SETTING.name;
        const SettingsHelper::SettingsPropertyType THIS_VALUETYPE =
            THIS_SETTING.valueType;
        const QString THIS_DEFAULT_VALUE = THIS_SETTING.initialValue;

        // Ignore Divider lines.
        if (THIS_VALUETYPE == SettingsHelper::DIVIDER_VALUETYPE) {
            continue;
        }

        // Get QCheckBox for Booleans.
        if (THIS_VALUETYPE == SettingsHelper::BOOL_VALUETYPE) {
            QCheckBox* checkboxWidget = qobject_cast<QCheckBox*>
                (getFieldRoleWidgetFromFormRow(row));
            if (checkboxWidget) {
                checkboxWidget->setCheckState(
                    THIS_DEFAULT_VALUE == "true" ?
                        Qt::Checked : Qt::Unchecked);
            }
            continue;
        }

        // Get QSliders.
        if (THIS_VALUETYPE == SettingsHelper::SLIDER_VALUETYPE) {
            QSlider* sliderEditWidget = qobject_cast<QSlider*>
                (getFieldRoleWidgetFromFormRow(row));
            if (sliderEditWidget) {
                sliderEditWidget->setSliderPosition(
                    THIS_DEFAULT_VALUE.toInt());
            }
            continue;
        }

        // Get QColorButton for Colors.
        if (THIS_VALUETYPE == SettingsHelper::COLOR_VALUETYPE) {
            ColorButton* colorButtonWidget = qobject_cast<ColorButton*>
                (getFieldRoleWidgetFromFormRow(row));
            if (colorButtonWidget) {
                colorButtonWidget->setButtonColor(
                    QColor(THIS_DEFAULT_VALUE));
            }
            continue;
        }

        // Get QComboBox for Language.
        if (THIS_VALUETYPE == SettingsHelper::COMBOBOX_VALUETYPE &&
            THIS_KEY == SettingsHelper::APP_LANGUAGE) {
            QComboBox* langComboWidget = qobject_cast<QComboBox*>
                (getFieldRoleWidgetFromFormRow(row));
            if (langComboWidget) {
                const int LANG_INDEX = ALL_LANGUAGES.indexOf(
                    THIS_DEFAULT_VALUE);
                langComboWidget->setCurrentIndex(LANG_INDEX);
            }
            continue;
        }
    }

    mSettingChanges.fill(true);
    mApplyButton->setEnabled(true);
}

/**
 * Update any runtime dialog controls, range settings, etc.
 */
void
ConfigDialog::updateConfigDialog() {

    for (int row = 0; row < SettingsHelper::PROPERTIES.size(); row++) {
        const SettingsHelper::SettingsProperty THIS_SETTING =
            SettingsHelper::PROPERTIES[row];

        // Reset desktop preference slider for 2 reasons.
        if (THIS_SETTING.name == SettingsHelper::PREFERRED_DESKTOP) {
            QSlider* sliderEditWidget = qobject_cast<QSlider*>(
                getFieldRoleWidgetFromFormRow(row));

            if (sliderEditWidget) {
                // Reset preferred desktop slider range maximum
                // as OS can change max desktops while dialog open.
                const int CURRENT_MAX = sliderEditWidget->maximum();
                const int ACTUAL_MAX = mXHelper->getMaximumDesktops() - 1;
                if (CURRENT_MAX != ACTUAL_MAX) {
                    sliderEditWidget->setMaximum(ACTUAL_MAX);
                }

                // Reset current desktop slider value as window drag
                // can change preferred desktop while dialog open.
                const int SLIDER_CURRENT = sliderEditWidget->
                    sliderPosition();
                const int VALUE_CURRENT = mSettingsHelper->getIntSetting(
                    mSettingsHelper->SettingsHelper::PREFERRED_DESKTOP);
                if (SLIDER_CURRENT != VALUE_CURRENT) {
                    sliderEditWidget->setSliderPosition(VALUE_CURRENT);
                    mSettingChanges[row] = false;
                    const bool APPLY_BUTTON_ENABLED =
                        mSettingChanges.contains(true);
                    mApplyButton->setEnabled(APPLY_BUTTON_ENABLED);
                }
            }
        }
    }
}

/**
 * Build the UI form layout.
 */
void
ConfigDialog::createConfigDialog() {

    for (int row = 0; row < SettingsHelper::PROPERTIES.size(); row++) {
        const SettingsHelper::SettingsProperty THIS_SETTING =
            SettingsHelper::PROPERTIES[row];

        const QString THIS_KEY = THIS_SETTING.name;
        const QString THIS_HINT = THIS_SETTING.hint;
        const SettingsHelper::SettingsPropertyType THIS_VALUETYPE =
            THIS_SETTING.valueType;
        const QString I18N_DISPLAY_KEY = I18N(THIS_KEY);

        // Get QLineEdit for Divider lines.
        if (THIS_VALUETYPE == SettingsHelper::DIVIDER_VALUETYPE) {
            QLabel* dividerWidget = new QLabel(this);
            dividerWidget->setObjectName(THIS_KEY);
            const int SLIDER_HEIGHT_VALUE = mSettingsHelper->
                getIntSetting(THIS_KEY);
            dividerWidget->setFixedHeight(SLIDER_HEIGHT_VALUE);
            addFormRow(row, "", dividerWidget);
            continue;
        }

        // Get QCheckBox for Booleans.
        if (THIS_VALUETYPE == SettingsHelper::BOOL_VALUETYPE) {
            QCheckBox* checkboxWidget = new QCheckBox(this);
            checkboxWidget->setObjectName(THIS_KEY);
            addFormRow(row, I18N_DISPLAY_KEY, checkboxWidget);
            connect(checkboxWidget, &QCheckBox::toggled,
                this, [this, row] (bool checked) {
                mSettingChanges[row] = true;
                mApplyButton->setEnabled(true);
            });
            QLabel* HINT_LABEL = qobject_cast<QLabel*>
                (getLabelWidgetFromFormRow(checkboxWidget, row));
            if (HINT_LABEL) {
                HINT_LABEL->installEventFilter(
                    new SettingsDescriptionHints(this, THIS_HINT));
            }
            continue;
        }

        // Get QColorButton for Colors.
        if (THIS_VALUETYPE == SettingsHelper::COLOR_VALUETYPE) {
            ColorButton* colorButtonWidget = new ColorButton(
                THIS_KEY, this);
            colorButtonWidget->setObjectName(THIS_KEY);
            addFormRow(row, I18N_DISPLAY_KEY, colorButtonWidget);
            connect(colorButtonWidget, &ColorButton::colorChanged,
                this, [this, row] (const QColor &color) {
                mSettingChanges[row] = true;
                mApplyButton->setEnabled(true);
            });
            QLabel* HINT_LABEL = qobject_cast<QLabel*>
                (getLabelWidgetFromFormRow(colorButtonWidget, row));
            if (HINT_LABEL) {
                HINT_LABEL->installEventFilter(
                    new SettingsDescriptionHints(this, THIS_HINT));
            }
            continue;
        }

        // Get QSlider for preferredDesktop.
        if (THIS_VALUETYPE == SettingsHelper::SLIDER_VALUETYPE) {
            QSlider* sliderEditWidget = new QSlider(Qt::Horizontal, this);
            sliderEditWidget->setObjectName(THIS_KEY);
            sliderEditWidget->setFixedWidth(160);
            addFormRow(row, I18N_DISPLAY_KEY, sliderEditWidget);

            if (THIS_KEY == SettingsHelper::ANIMATION_SPEED) {
                const int STEP_SIZE = 25;
                sliderEditWidget->setSingleStep(STEP_SIZE);
                sliderEditWidget->setPageStep(STEP_SIZE);
                sliderEditWidget->setTickInterval(STEP_SIZE);
                sliderEditWidget->setTickPosition(QSlider::TicksBelow);
                sliderEditWidget->setStyle(QStyleFactory::create("Fusion"));
                connect(sliderEditWidget, &QSlider::valueChanged,
                    this, [this, row, sliderEditWidget] (int value) {
                    const int SNAPPED_VALUE = ((value + STEP_SIZE / 2) /
                        STEP_SIZE) * STEP_SIZE;
                    if (value != SNAPPED_VALUE) {
                        const QSignalBlocker BLOCKER(sliderEditWidget);
                        sliderEditWidget->setValue(SNAPPED_VALUE);
                        value = SNAPPED_VALUE;
                    }
                    const QString TOOLTIP_TEXT = QString::number(
                        value) + "%";
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT,
                        sliderEditWidget);
                    mSettingChanges[row] = true;
                    mApplyButton->setEnabled(true);
                });
                QLabel* HINT_LABEL = qobject_cast<QLabel*>
                    (getLabelWidgetFromFormRow(sliderEditWidget, row));
                if (HINT_LABEL) {
                    HINT_LABEL->installEventFilter(
                        new SettingsDescriptionHints(this, THIS_HINT));
                }
                sliderEditWidget->installEventFilter(
                    new PercentageHints(sliderEditWidget));
                continue;
            }

            if (THIS_KEY == SettingsHelper::ANIMATION_FLAVOR) {
                const int STEP_SIZE = 1;
                sliderEditWidget->setSingleStep(STEP_SIZE);
                sliderEditWidget->setPageStep(STEP_SIZE);
                sliderEditWidget->setTickInterval(STEP_SIZE);
                sliderEditWidget->setTickPosition(QSlider::TicksBelow);
                sliderEditWidget->setStyle(QStyleFactory::create("Fusion"));
                connect(sliderEditWidget, &QSlider::valueChanged,
                    this, [this, row, sliderEditWidget] (int value) {
                    const QStringList ANIMATION_SPEEDS { "Lethargic",
                        "Slow", "Moving", "Fast", "Swift", "Quick" };
                    const QString TOOLTIP_TEXT =
                        I18N(ANIMATION_SPEEDS[value]);
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT,
                        sliderEditWidget);
                    mSettingChanges[row] = true;
                    mApplyButton->setEnabled(true);
                });
                QLabel* HINT_LABEL = qobject_cast<QLabel*>
                    (getLabelWidgetFromFormRow(sliderEditWidget, row));
                if (HINT_LABEL) {
                    HINT_LABEL->installEventFilter(
                        new SettingsDescriptionHints(this, THIS_HINT));
                }
                sliderEditWidget->installEventFilter(
                    new AnimationFlavorHints(sliderEditWidget));
                continue;
            }

            if (THIS_KEY == SettingsHelper::ANIMATION_OPACITY) {
                connect(sliderEditWidget, &QSlider::valueChanged,
                    this, [this, row, sliderEditWidget] (int value) {
                    const int VALUE_PCT = 100 * value / 255;
                    const QString TOOLTIP_TEXT =
                        QString::number(VALUE_PCT) + "%";
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT,
                        sliderEditWidget);
                    mSettingChanges[row] = true;
                    mApplyButton->setEnabled(true);
                });
                QLabel* HINT_LABEL = qobject_cast<QLabel*>
                    (getLabelWidgetFromFormRow(sliderEditWidget, row));
                if (HINT_LABEL) {
                    HINT_LABEL->installEventFilter(
                        new SettingsDescriptionHints(this, THIS_HINT));
                }
                sliderEditWidget->installEventFilter(
                    new OpacityHints(sliderEditWidget));
                continue;
            }

            if (THIS_KEY == SettingsHelper::DOT_SIZE) {
                const int STEP_SIZE = 1;
                sliderEditWidget->setSingleStep(STEP_SIZE);
                sliderEditWidget->setPageStep(STEP_SIZE);
                sliderEditWidget->setTickInterval(STEP_SIZE);
                sliderEditWidget->setTickPosition(QSlider::TicksBelow);
                sliderEditWidget->setStyle(QStyleFactory::create("Fusion"));
                connect(sliderEditWidget, &QSlider::valueChanged,
                    this, [this, row, sliderEditWidget] (int value) {
                    const QString I18N_PIXELS = (value == 1) ?
                            I18N("pixel") : I18N("pixels");
                    const QString TOOLTIP_TEXT = QString::number(value) +
                        " " + I18N_PIXELS;
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT,
                        sliderEditWidget);
                    mSettingChanges[row] = true;
                    mApplyButton->setEnabled(true);
                });
                QLabel* HINT_LABEL = qobject_cast<QLabel*>
                    (getLabelWidgetFromFormRow(sliderEditWidget, row));
                if (HINT_LABEL) {
                    HINT_LABEL->installEventFilter(
                        new SettingsDescriptionHints(this, THIS_HINT));
                }
                sliderEditWidget->installEventFilter(
                    new PixelSizeHints(sliderEditWidget));
                continue;
            }

            if (THIS_KEY == SettingsHelper::TRAIL_LENGTH) {
                const int STEP_SIZE = 1;
                sliderEditWidget->setSingleStep(STEP_SIZE);
                sliderEditWidget->setPageStep(STEP_SIZE);
                sliderEditWidget->setTickInterval(STEP_SIZE);
                sliderEditWidget->setTickPosition(QSlider::TicksBelow);
                sliderEditWidget->setStyle(QStyleFactory::create("Fusion"));
                connect(sliderEditWidget, &QSlider::valueChanged,
                    this, [this, row, sliderEditWidget] (int value) {
                    const QStringList TRAIL_LENGTHS { "Shortest", "Short",
                        "Medium", "Long", "Longest" };
                    const QString TOOLTIP_TEXT = I18N(TRAIL_LENGTHS[value]);
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT,
                        sliderEditWidget);
                    mSettingChanges[row] = true;
                    mApplyButton->setEnabled(true);
                });
                QLabel* HINT_LABEL = qobject_cast<QLabel*>(
                    getLabelWidgetFromFormRow(sliderEditWidget, row));
                if (HINT_LABEL) {
                    HINT_LABEL->installEventFilter(
                        new SettingsDescriptionHints(this, THIS_HINT));
                }
                sliderEditWidget->installEventFilter(
                    new TrailLengthHints(sliderEditWidget));
                continue;
            }

            if (THIS_KEY == SettingsHelper::BACKGROUND_OPACITY) {
                connect(sliderEditWidget, &QSlider::valueChanged,
                    this, [this, row, sliderEditWidget] (int value) {
                    const int VALUE_PCT = 100 * value / 255;
                    const QString TOOLTIP_TEXT =
                        QString::number(VALUE_PCT) + "%";
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT,
                        sliderEditWidget);
                    mSettingChanges[row] = true;
                    mApplyButton->setEnabled(true);
                });
                QLabel* HINT_LABEL = qobject_cast<QLabel*>
                    (getLabelWidgetFromFormRow(sliderEditWidget, row));
                if (HINT_LABEL) {
                    HINT_LABEL->installEventFilter(
                        new SettingsDescriptionHints(this, THIS_HINT));
                }
                sliderEditWidget->installEventFilter(
                    new OpacityHints(sliderEditWidget));
                continue;
            }

            if (THIS_KEY == SettingsHelper::BACKGROUND_SIZE) {
                const int STEP_SIZE = 10;
                sliderEditWidget->setSingleStep(STEP_SIZE);
                sliderEditWidget->setPageStep(STEP_SIZE);
                sliderEditWidget->setTickInterval(STEP_SIZE);
                sliderEditWidget->setTickPosition(QSlider::TicksBelow);
                sliderEditWidget->setStyle(QStyleFactory::create("Fusion"));
                connect(sliderEditWidget, &QSlider::valueChanged,
                    this, [this, row, sliderEditWidget] (int value) {
                    const int SNAPPED_VALUE = ((value + STEP_SIZE / 2) /
                        STEP_SIZE) * STEP_SIZE;
                    if (value != SNAPPED_VALUE) {
                        const QSignalBlocker BLOCKER(sliderEditWidget);
                        sliderEditWidget->setValue(SNAPPED_VALUE);
                        value = SNAPPED_VALUE;
                    }
                    const QString TOOLTIP_TEXT = QString::number(
                        value) + "%";
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT,
                        sliderEditWidget);
                    mSettingChanges[row] = true;
                    mApplyButton->setEnabled(true);
                });
                QLabel* HINT_LABEL = qobject_cast<QLabel*>
                    (getLabelWidgetFromFormRow(sliderEditWidget, row));
                if (HINT_LABEL) {
                    HINT_LABEL->installEventFilter(
                        new SettingsDescriptionHints(this, THIS_HINT));
                }
                sliderEditWidget->installEventFilter(
                    new PercentageHints(sliderEditWidget));
                continue;
            }

            if (THIS_KEY == SettingsHelper::PREFERRED_DESKTOP) {
                // Sliders with tick marks get Fusion stlye.
                sliderEditWidget->setTickInterval(1);
                sliderEditWidget->setTickPosition(QSlider::TicksBelow);
                sliderEditWidget->setStyle(QStyleFactory::create("Fusion"));
                connect(sliderEditWidget, &QSlider::valueChanged,
                    this, [this, row, sliderEditWidget] (int value) {
                    // Use the calculated center of the slider for
                    // ToolTip, as updates happen during window drag and
                    // pointer is nowhere near the slider at that point.
                    const QPoint LOCAL_POSITION = sliderEditWidget->
                        rect().center();
                    const QPoint GLOBAL_POSITION = sliderEditWidget->
                        mapToGlobal(LOCAL_POSITION);
                    const QString TOOLTIP_TEXT = (value == -1) ?
                        I18N("All") : I18N("Desktop") + " " +
                        QString::number(value + 1);
                    QToolTip::showText(GLOBAL_POSITION, TOOLTIP_TEXT,
                        sliderEditWidget);
                    mSettingChanges[row] = true;
                    mApplyButton->setEnabled(true);
                });
                QLabel* HINT_LABEL = qobject_cast<QLabel*>
                    (getLabelWidgetFromFormRow(sliderEditWidget, row));
                if (HINT_LABEL) {
                    HINT_LABEL->installEventFilter(
                        new SettingsDescriptionHints(this, THIS_HINT));
                }
                sliderEditWidget->installEventFilter(
                    new DesktopPreferenceHints(sliderEditWidget));
                continue;
            }

            // Nice tooltip on slow hover.
            if (THIS_KEY == SettingsHelper::AUTOHIDE_DELAY) {
                const int STEP_SIZE = 1;
                sliderEditWidget->setSingleStep(STEP_SIZE);
                sliderEditWidget->setPageStep(STEP_SIZE);
                sliderEditWidget->setTickInterval(STEP_SIZE);
                sliderEditWidget->setTickPosition(QSlider::TicksBelow);
                sliderEditWidget->setStyle(QStyleFactory::create("Fusion"));
                connect(sliderEditWidget, &QSlider::valueChanged,
                    this, [this, row, sliderEditWidget] (int value) {
                    const QString I18N_TIME = (value == 1) ?
                        I18N("second") : I18N("seconds");
                    const QString TOOLTIP_TEXT = QString::number(value) +
                        " " + I18N_TIME;
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT,
                        sliderEditWidget);
                    mSettingChanges[row] = true;
                    mApplyButton->setEnabled(true);
                });
                QLabel* HINT_LABEL = qobject_cast<QLabel*>
                    (getLabelWidgetFromFormRow(sliderEditWidget, row));
                if (HINT_LABEL) {
                    HINT_LABEL->installEventFilter(
                        new SettingsDescriptionHints(this, THIS_HINT));
                }
                sliderEditWidget->installEventFilter(
                    new SecondsHints(sliderEditWidget));
                continue;
            }
        }

        // Get QComboBox for Language.
        if (THIS_VALUETYPE == SettingsHelper::COMBOBOX_VALUETYPE &&
            THIS_KEY == SettingsHelper::APP_LANGUAGE) {
            QComboBox* langComboWidget = new QComboBox(this);
            langComboWidget->setItemDelegate(new ComboboxDelegate(
                langComboWidget));
            langComboWidget->addItems(ALL_LANGUAGES);
            langComboWidget->setObjectName(THIS_KEY);
            addFormRow(row, I18N_DISPLAY_KEY, langComboWidget);
            connect(langComboWidget, &QComboBox::currentIndexChanged,
                this, [this, row] (int index) {
                mSettingChanges[row] = true;
                mApplyButton->setEnabled(true);
            });
            QLabel* HINT_LABEL = qobject_cast<QLabel*>
                (getLabelWidgetFromFormRow(langComboWidget, row));
            if (HINT_LABEL) {
                HINT_LABEL->installEventFilter(
                    new SettingsDescriptionHints(this, THIS_HINT));
            }
            continue;
        }
    }
}

/**
 * Called on Ok button of Dialog clicked.
 */
void
ConfigDialog::okConfigDialog() {

    acceptConfigDialog();
    accept();
}

/**
 * Called on Accept button of Dialog clicked.
 */
void
ConfigDialog::acceptConfigDialog() {
    if (!mSettingChanges.contains(true)) {
        return;
    }

    for (int row = 0; row < SettingsHelper::PROPERTIES.size(); row++) {
        const SettingsHelper::SettingsProperty THIS_SETTING =
            SettingsHelper::PROPERTIES[row];

        const QString THIS_KEY = THIS_SETTING.name;
        const SettingsHelper::SettingsPropertyType THIS_VALUETYPE =
            THIS_SETTING.valueType;

        // Ignore Divider lines.
        if (THIS_VALUETYPE == SettingsHelper::DIVIDER_VALUETYPE) {
            continue;
        }

        // Get QCheckBox for Booleans.
        if (THIS_VALUETYPE == SettingsHelper::BOOL_VALUETYPE) {
            QCheckBox* checkboxWidget = qobject_cast<QCheckBox*>
                (getFieldRoleWidgetFromFormRow(row));
            if (checkboxWidget) {
                const bool VALUE = checkboxWidget->checkState();
                mSettingsHelper->getQSettings()->
                    setValue(THIS_KEY, VALUE);
            }
            continue;
        }

        // Get QColorButton for Colors.
        if (THIS_VALUETYPE == SettingsHelper::COLOR_VALUETYPE) {
            ColorButton* colorButtonWidget = qobject_cast<ColorButton*>
                (getFieldRoleWidgetFromFormRow(row));
            if (colorButtonWidget) {
                const QString VALUE = colorButtonWidget->
                    getButtonColor().name();
                mSettingsHelper->getQSettings()->
                    setValue(THIS_KEY, VALUE);
            }
            continue;
        }

        // Get QSlider for preferredDesktop.
        if (THIS_VALUETYPE == SettingsHelper::SLIDER_VALUETYPE) {
            QSlider* sliderEditWidget = qobject_cast<QSlider*>
                (getFieldRoleWidgetFromFormRow(row));
            if (sliderEditWidget) {
                const int VALUE = sliderEditWidget->value();
                mSettingsHelper->setIntSetting(THIS_KEY, VALUE);
            }
            continue;
        }

        // Get QComboBox for Language.
        if (THIS_VALUETYPE == SettingsHelper::COMBOBOX_VALUETYPE &&
            THIS_KEY == SettingsHelper::APP_LANGUAGE) {
            QComboBox* langComboWidget = qobject_cast<QComboBox*>
                (getFieldRoleWidgetFromFormRow(row));
            if (langComboWidget) {
                const QString VALUE = langComboWidget->currentText();
                mSettingsHelper->setStringSetting(THIS_KEY, VALUE);
            }
            continue;
        }
    }

    // Signal X11 thread we're updated with a settings change that
    // needs a canvas redraw. We use shorthand "Any changeds to
    // a setting in the PROPERTIES list before the LANGUAGE setting
    // appears in the Dialog will force a canvas redraw.
    bool canvasNeedsRedraw = false;
    for (int row = 0; row < SettingsHelper::PROPERTIES.size(); row++) {
        const SettingsHelper::SettingsProperty THIS_SETTING =
            SettingsHelper::PROPERTIES[row];
        if (THIS_SETTING.name == SettingsHelper::APP_LANGUAGE) {
            break;
        }
        if (mSettingChanges[row] == true) {
            canvasNeedsRedraw = true;
            break;
        }
    }
    sendConfigDialogUpdatedEvent(canvasNeedsRedraw);

    // Translate controls to new lang for next time.
    translateConfigDialog();

    // Set or clear Tab & Button icons.
    setDialogIcons();

    // Done.
    mSettingChanges.fill(false);
    mApplyButton->setEnabled(false);
}

/**
 * Send an event to the X11 thread telling it to redraw
 * canvas with new user config settings.
 */
void
ConfigDialog::sendConfigDialogUpdatedEvent(
    const bool canvasNeedsRedraw) {

    XEvent event{};
    event.xclient.type = ClientMessage;
    event.xclient.message_type = mConfigUpdated;

    event.xclient.window = getWindow();
    event.xclient.format = 32;

    event.xclient.data.l[0] = canvasNeedsRedraw ? 1L : 0L;

    XSendEvent(mDisplay, getWindow(), False, NoEventMask, &event);
    XFlush(mDisplay);
}

/**
 * Keep users preferred Dialog size.
 */
void
ConfigDialog::resizeEvent(QResizeEvent* event) {
    QDialog::resizeEvent(event);

    // Handle new dialog size.
    const QSize CONFIG_SIZE = event->size();
    mSettingsHelper->setConfigDialogWidth(CONFIG_SIZE.width());
    mSettingsHelper->setConfigDialogHeight(CONFIG_SIZE.height());
}

/**
 * Set or clear Tab & Button icons.
 */
void
ConfigDialog::setDialogIcons() {
    const bool SHOULD_DISPLAY_ICONS = mSettingsHelper->
        getBoolSetting(SettingsHelper::SHOW_ICONS_ON_BUTTONS);

    if (SHOULD_DISPLAY_ICONS) {
        mTabWidget->setTabIcon(0, QIcon::fromTheme("Stencils-general"));
        mTabWidget->setTabIcon(1, QIcon::fromTheme("Stencils-background"));
        mTabWidget->setTabIcon(2, QIcon::fromTheme("Stencils-advanced"));
        mResetButton->setIcon(QIcon::fromTheme("edit-undo"));
        mAboutButton->setIcon(QIcon::fromTheme("help-about"));
        mOkButton->setIcon(QIcon::fromTheme("dialog-ok"));
        mApplyButton->setIcon(QIcon::fromTheme("dialog-ok-apply"));
        mCancelButton->setIcon(QIcon::fromTheme("dialog-cancel"));
        return;
    }

    mTabWidget->setTabIcon(0, QIcon());
    mTabWidget->setTabIcon(1, QIcon());
    mTabWidget->setTabIcon(2, QIcon());
    mResetButton->setIcon(QIcon());
    mAboutButton->setIcon(QIcon());
    mOkButton->setIcon(QIcon());
    mApplyButton->setIcon(QIcon());
    mCancelButton->setIcon(QIcon());
}

/**
 * Show this apps "About" dialog.
 */
void
ConfigDialog::showAboutDialog() {
    mAboutDialog = new AboutDialog(this);

    mAboutDialog->show();
    mAboutDialog->raise();
    mAboutDialog->activateWindow();
}
