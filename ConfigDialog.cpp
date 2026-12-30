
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

    // Set button initial states.
    mResetButton->setEnabled(false);
    mApplyButton->setEnabled(false);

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

    //
    connect(mTabWidget, &QTabWidget::currentChanged,
        this, [this] (int) {
        QTimer::singleShot(0, this, [this] {
            alignDecoratedFormRows();
        });
    });

    // Init settings change list, size / value.
    mSettingChanges.fill(false, SettingsHelper::PROPERTIES.size());

    //
    mMainLayout->activate();
    alignDecoratedFormRows();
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
 * This helper adds a full-width widget to a form row.
 */
void
ConfigDialog::addSpanningFormRow(const int row, QWidget* widget) {
    if (row < 0 || row >= SettingsHelper::PROPERTIES.size()) {
        return;
    }

    const QString TAB_NAME = SettingsHelper::PROPERTIES[row].tabname;

    for (int tab = 0; tab < mSettingsTabs.size(); tab++) {
        if (mSettingsTabs[tab].tabName == TAB_NAME) {
            if (mSettingsTabs[tab].form) {
                mSettingsTabs[tab].form->addRow(widget);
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
                const QLayoutItem* SPANNING_ITEM = mSettingsTabs[tab].
                    form->itemAt(formRow, QFormLayout::SpanningRole);
                if (SPANNING_ITEM) {
                    QWidget* ROW_WIDGET = SPANNING_ITEM->widget();
                    return ROW_WIDGET ?
                        ROW_WIDGET->findChild<QLabel*>() : nullptr;
                }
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
                if (FIELD_ITEM) {
                    return FIELD_ITEM->widget();
                }
                const QLayoutItem* SPANNING_ITEM = mSettingsTabs[tab].
                    form->itemAt(formRow, QFormLayout::SpanningRole);
                if (SPANNING_ITEM) {
                    QWidget* ROW_WIDGET = SPANNING_ITEM->widget();
                    if (ROW_WIDGET) {
                        return ROW_WIDGET->findChild<QWidget*>(
                            SettingsHelper::PROPERTIES[row].name);
                    }
                }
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
        QWidget* FIELD_WIDGET = getFieldRoleWidgetFromFormRow(row);
        QLabel* LABEL = FIELD_WIDGET ? qobject_cast<QLabel*>(
            getLabelWidgetFromFormRow(FIELD_WIDGET, row)) : nullptr;
        if (LABEL) {
            LABEL->setText(I18N(THIS_SETTING.name));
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

    // Realign decorated rows after translation.
    mMainLayout->activate();
    alignDecoratedFormRows();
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
                    value(THIS_KEY, THIS_SETTING.initialValue).toString();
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
                    value(THIS_KEY, THIS_SETTING.initialValue).toString();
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

    // Update button states after loading settings.
    updateApplyButtonState();
    updateResetButtonState();
}

/**
 * Load dialog with DEFAULT settings values.
 */
void
ConfigDialog::loadConfigDialogWithDefaults() {
    mSettingChanges.fill(false);
    mApplyButton->setEnabled(false);

    for (int row = 0; row < SettingsHelper::PROPERTIES.size(); row++) {
        // Ignore Divider lines.
        const SettingsHelper::SettingsProperty S = SettingsHelper::
            PROPERTIES[row];
        if (S.valueType == SettingsHelper::DIVIDER_VALUETYPE) {
            continue;
        }

        // Get QCheckBox for Booleans.
        if (S.valueType == SettingsHelper::BOOL_VALUETYPE) {
            QCheckBox* checkboxWidget = qobject_cast<QCheckBox*>
                (getFieldRoleWidgetFromFormRow(row));
            if (checkboxWidget) {
                const bool DEFAULT_VALUE = (S.initialValue == "true");
                const bool CURRENT_VALUE = (mSettingsHelper->
                    getQSettings()->value(S.name, S.initialValue).
                        toString() == "true");
                checkboxWidget->setCheckState(DEFAULT_VALUE ?
                    Qt::Checked : Qt::Unchecked);
                mSettingChanges[row] = (DEFAULT_VALUE != CURRENT_VALUE);
            }
            continue;
        }

        // Get QSliders.
        if (S.valueType == SettingsHelper::SLIDER_VALUETYPE) {
            QSlider* sliderEditWidget = qobject_cast<QSlider*>
                (getFieldRoleWidgetFromFormRow(row));
            if (sliderEditWidget) {
                const int DEFAULT_VALUE = S.initialValue.toInt();
                const int CURRENT_VALUE = mSettingsHelper->
                    getIntSetting(S.name);
                sliderEditWidget->setSliderPosition(DEFAULT_VALUE);
                mSettingChanges[row] = (DEFAULT_VALUE != CURRENT_VALUE);
            }
            continue;
        }

        // Get QColorButton for Colors.
        if (S.valueType == SettingsHelper::COLOR_VALUETYPE) {
            ColorButton* colorButtonWidget = qobject_cast<ColorButton*>
                (getFieldRoleWidgetFromFormRow(row));
            if (colorButtonWidget) {
                const QColor DEFAULT_COLOR(S.initialValue);
                const QColor CURRENT_COLOR(mSettingsHelper->
                    getQSettings()->value(S.name, S.initialValue).
                        toString());
                colorButtonWidget->setButtonColor(DEFAULT_COLOR);
                mSettingChanges[row] = (DEFAULT_COLOR != CURRENT_COLOR);
            }
            continue;
        }

        // Get QComboBox for Language.
        if (S.valueType == SettingsHelper::COMBOBOX_VALUETYPE &&
            S.name == SettingsHelper::APP_LANGUAGE) {
            QComboBox* langComboWidget = qobject_cast<QComboBox*>
                (getFieldRoleWidgetFromFormRow(row));
            if (langComboWidget) {
                const QString DEFAULT_VALUE = S.initialValue;
                const QString CURRENT_VALUE = mSettingsHelper->
                    getStringSetting(S.name);
                const int LANG_INDEX = ALL_LANGUAGES.indexOf(
                    DEFAULT_VALUE);
                langComboWidget->setCurrentIndex(LANG_INDEX);
                mSettingChanges[row] = (DEFAULT_VALUE != CURRENT_VALUE);
            }
            continue;
        }
    }

    // Update button states after restoring defaults.
    updateApplyButtonState();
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
                    updateApplyButtonState();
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
            if (THIS_SETTING.sectionNameDecorations) {
                checkboxWidget->setSizePolicy(QSizePolicy::Expanding,
                    QSizePolicy::Preferred);
                checkboxWidget->setStyleSheet("QCheckBox {border-bottom:"
                    " 2px solid palette(mid);}");
            }
            addFormRow(row, I18N_DISPLAY_KEY, checkboxWidget);
            QLabel* hintLabel = qobject_cast<QLabel*>
                (getLabelWidgetFromFormRow(checkboxWidget, row));
            if (hintLabel) {
                if (THIS_SETTING.sectionNameDecorations) {
                    hintLabel->setAlignment(Qt::AlignLeft |
                        Qt::AlignVCenter);
                    hintLabel->setSizePolicy(QSizePolicy::Expanding,
                        QSizePolicy::Preferred);
                    hintLabel->setStyleSheet("QLabel { font-weight: bold;"
                        "border: 2px solid palette(mid); border-top: none;"
                        "border-left: none; border-right: none;}"
                    );
                }
                hintLabel->installEventFilter(
                    new SettingsDescriptionHints(this, THIS_HINT));
            }
            connect(checkboxWidget, &QCheckBox::toggled,
                this, [this, row] (bool) {
                updateApplyButtonState();
            });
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
                updateApplyButtonState();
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
                    updateApplyButtonState();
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
                    updateApplyButtonState();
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
                    updateApplyButtonState();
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
                    updateApplyButtonState();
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
                    const QString TOOLTIP_TEXT = QString::number(value) +
                        " " + I18N("dots");
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT,
                        sliderEditWidget);
                    updateApplyButtonState();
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
                    updateApplyButtonState();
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
                    updateApplyButtonState();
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
                    updateApplyButtonState();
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
                    updateApplyButtonState();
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
                updateApplyButtonState();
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
 * Update Reset button enabled state.
 */
void
ConfigDialog::updateResetButtonState() {

    bool resetButtonEnabled = false;

    for (int row = 0; row < SettingsHelper::PROPERTIES.size(); row++) {
        const SettingsHelper::SettingsProperty S =
            SettingsHelper::PROPERTIES[row];
        if (S.valueType == SettingsHelper::DIVIDER_VALUETYPE) {
            continue;
        }

        const QString SAVED_VALUE = mSettingsHelper->getQSettings()->
            value(S.name, S.initialValue).toString();

        if (S.valueType == SettingsHelper::BOOL_VALUETYPE) {
            if ((SAVED_VALUE == "true") != (S.initialValue == "true")) {
                resetButtonEnabled = true;
                break;
            }
        }
        if (S.valueType == SettingsHelper::SLIDER_VALUETYPE) {
            if (SAVED_VALUE.toInt() != S.initialValue.toInt()) {
                resetButtonEnabled = true;
                break;
            }
        }
        if (S.valueType == SettingsHelper::COLOR_VALUETYPE) {
            if (QColor(SAVED_VALUE) != QColor(S.initialValue)) {
                resetButtonEnabled = true;
                break;
            }
        }
        if (S.valueType == SettingsHelper::COMBOBOX_VALUETYPE &&
            S.name == SettingsHelper::APP_LANGUAGE) {
            if (SAVED_VALUE != S.initialValue) {
                resetButtonEnabled = true;
                break;
            }
        }
    }

    mResetButton->setEnabled(resetButtonEnabled);
}

/**
 * Update Apply button enabled state.
 */
void
ConfigDialog::updateApplyButtonState() {

    mSettingChanges.fill(false);

    for (int row = 0; row < SettingsHelper::PROPERTIES.size(); row++) {
        const SettingsHelper::SettingsProperty S =
            SettingsHelper::PROPERTIES[row];
        if (S.valueType == SettingsHelper::DIVIDER_VALUETYPE) {
            continue;
        }

        if (S.valueType == SettingsHelper::BOOL_VALUETYPE) {
            QCheckBox* widget = qobject_cast<QCheckBox*>(
                getFieldRoleWidgetFromFormRow(row));
            if (widget) {
                const bool SAVED_VALUE = mSettingsHelper->
                    getQSettings()->value(S.name, S.initialValue).
                        toString() == "true";
                mSettingChanges[row] = (widget->isChecked() !=
                    SAVED_VALUE);
            }
        }
        if (S.valueType == SettingsHelper::SLIDER_VALUETYPE) {
            QSlider* widget = qobject_cast<QSlider*>(
                getFieldRoleWidgetFromFormRow(row));
            if (widget) {
                const int SAVED_VALUE = mSettingsHelper->
                    getIntSetting(S.name);
                mSettingChanges[row] = (widget->value() != SAVED_VALUE);
            }
        }
        if (S.valueType == SettingsHelper::COLOR_VALUETYPE) {
            ColorButton* widget = qobject_cast<ColorButton*>(
                getFieldRoleWidgetFromFormRow(row));
            if (widget) {
                const QColor SAVED_COLOR(mSettingsHelper->
                    getQSettings()->value(S.name, S.initialValue).
                        toString());
                mSettingChanges[row] = (widget->getButtonColor() !=
                    SAVED_COLOR);
            }
        }
        if (S.valueType == SettingsHelper::COMBOBOX_VALUETYPE &&
            S.name == SettingsHelper::APP_LANGUAGE) {
            QComboBox* widget = qobject_cast<QComboBox*>(
                getFieldRoleWidgetFromFormRow(row));
            if (widget) {
                const QString SAVED_VALUE = mSettingsHelper->
                    getStringSetting(S.name);
                mSettingChanges[row] = (widget->currentText() !=
                    SAVED_VALUE);
            }
        }
    }

    mApplyButton->setEnabled(mSettingChanges.contains(true));
}

/**
 * Align decorated Boolean rows with the active form field column.
 */
void
ConfigDialog::alignDecoratedFormRows() {
    if (!mTabWidget) {
        return;
    }

    const int CURRENT_TAB = mTabWidget->currentIndex();
    if (CURRENT_TAB < 0 || CURRENT_TAB >= mSettingsTabs.size()) {
        return;
    }

    QFormLayout* FORM = mSettingsTabs[CURRENT_TAB].form;
    if (FORM) {
        FORM->activate();
    } else {
        return;
    }

    // Find an ordinary form label to control label-column width.
    QLabel* FORM_LABEL = nullptr;
    for (int row = 0; row < FORM->rowCount(); row++) {
        const QLayoutItem* LABEL_ITEM = FORM->itemAt(row,
            QFormLayout::LabelRole);
        if (!LABEL_ITEM) {
            continue;
        }
        QLabel* CANDIDATE = qobject_cast<QLabel*>(LABEL_ITEM->widget());
        if (CANDIDATE && !CANDIDATE->text().isEmpty()) {
            FORM_LABEL = CANDIDATE;
            break;
        }
    }
    if (!FORM_LABEL) {
        return;
    }

    // Reset previous expansion before measuring translations.
    FORM_LABEL->setMinimumWidth(0);
    FORM->activate();

    // Find the widest decorated setting name.
    int DECORATED_LABEL_WIDTH = 0;
    for (int row = 0; row < FORM->rowCount(); row++) {
        const QLayoutItem* SPANNING_ITEM = FORM->itemAt(row,
            QFormLayout::SpanningRole);
        if (!SPANNING_ITEM) {
            continue;
        }
        QWidget* ROW_WIDGET = SPANNING_ITEM->widget();
        if (!ROW_WIDGET || ROW_WIDGET->objectName() !=
            "sectionNameDecorationsRow") {
            continue;
        }
        QLabel* HINT_LABEL = ROW_WIDGET->findChild<QLabel*>();
        if (HINT_LABEL) {
            DECORATED_LABEL_WIDTH = max(DECORATED_LABEL_WIDTH,
                HINT_LABEL->sizeHint().width());
        }
    }
    if (DECORATED_LABEL_WIDTH == 0) {
        return;
    }

    // Expand the actual form label column when necessary.
    FORM_LABEL->setMinimumWidth(DECORATED_LABEL_WIDTH);
    FORM->activate();

    // Find the actual field column position.
    QWidget* FIELD_WIDGET = nullptr;
    for (int row = 0; row < FORM->rowCount(); row++) {
        const QLayoutItem* FIELD_ITEM = FORM->itemAt(row,
            QFormLayout::FieldRole);
        if (!FIELD_ITEM || !FIELD_ITEM->widget()) {
            continue;
        }
        QWidget* CANDIDATE = FIELD_ITEM->widget();
        if (CANDIDATE->objectName() == "sectionNameDecorationsRow") {
            continue;
        }
        FIELD_WIDGET = CANDIDATE;
        break;
    }
    if (!FIELD_WIDGET) {
        return;
    }

    // Align decorated rows with the expanded field column.
    const QPoint FIELD_GLOBAL = FIELD_WIDGET->mapToGlobal(QPoint(0, 0));

    for (int row = 0; row < FORM->rowCount(); row++) {
        const QLayoutItem* SPANNING_ITEM = FORM->itemAt(
            row, QFormLayout::SpanningRole);
        if (!SPANNING_ITEM) {
            continue;
        }
        QWidget* ROW_WIDGET = SPANNING_ITEM->widget();
        if (!ROW_WIDGET || ROW_WIDGET->objectName() !=
            "sectionNameDecorationsRow") {
            continue;
        }
        QLabel* HINT_LABEL = ROW_WIDGET->findChild<QLabel*>();
        QHBoxLayout* ROW_LAYOUT = qobject_cast<QHBoxLayout*>(
            ROW_WIDGET->layout());
        if (!HINT_LABEL || !ROW_LAYOUT) {
            continue;
        }
        const int FIELD_X = ROW_WIDGET->mapFromGlobal(FIELD_GLOBAL).x();
        const int LABEL_WIDTH = FIELD_X - ROW_LAYOUT->
            contentsMargins().left() - ROW_LAYOUT->spacing();
        if (LABEL_WIDTH <= 0) {
            continue;
        }
        HINT_LABEL->setFixedWidth(LABEL_WIDTH);
        ROW_LAYOUT->setStretch(0, 0);
        ROW_LAYOUT->setStretch(1, 1);
    }

    FORM->activate();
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
    updateResetButtonState();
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
