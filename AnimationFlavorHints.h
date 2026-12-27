
#pragma once

// Qt Headers.
#include <QEvent>
#include <QToolTip>

// Qt6 forward decls.
class QSlider;

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"

/**
 * Tooltip hints for sliders that represent a percentage of 100.
 */
struct AnimationFlavorHints : public QObject {

    public:
        /**
         * Constructor.
         */
        AnimationFlavorHints(QSlider* slider) :
             QObject(slider), s(slider) {
        }

    protected:
        /**
         * Catch events to trigger hover info.
         */
        bool eventFilter(QObject* o, QEvent* e) override {
            // Show the immediate millisecond the mouse
            // crosses into the slider.
            if (e->type() == QEvent::Enter) {
                if (!s->isSliderDown()) {
                    const QStringList ANIMATION_SPEEDS { "Lethargic",
                        "Slow", "Moving", "Fast", "Swift", "Quick" };
                    const QString TOOLTIP_TEXT =
                        I18N(ANIMATION_SPEEDS[s->value()]);
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT, s);
                }
                return false;
            }

            // Show also on interaction.
            if (e->type() == QEvent::ToolTip ||
                e->type() == QEvent::MouseMove) {
                if (!s->isSliderDown()) {
                    const QStringList ANIMATION_SPEEDS { "Lethargic",
                        "Slow", "Moving", "Fast", "Swift", "Quick" };
                    const QString TOOLTIP_TEXT =
                        I18N(ANIMATION_SPEEDS[s->value()]);
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT, s);
                }
            }
            return false;
        }

    private:
        // Members.
        QSlider* s = nullptr;

};

#pragma GCC diagnostic pop
