#pragma once

// Qt Headers.
#include <QEvent>
#include <QToolTip>
#include <QSlider>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"

/**
 * Tooltip hints for sliders that represent 5 Rose trail lengths:
 *
 * { "Shortest", "Short", "Medium", "Long", "Longest" };
 */
struct TrailLengthHints : public QObject {

    public:
        /**
         * Constructor.
         */
        TrailLengthHints(QSlider* slider) : QObject(slider), s(slider) { }

    protected:
        /**
         * Catch events to trigger hover info.
         */
        bool eventFilter(QObject* o, QEvent* e) override {
            // Show the immediate millisecond the mouse
            // crosses into the slider.
            if (e->type() == QEvent::Enter) {
                if (!s->isSliderDown()) {
                    const QStringList TRAIL_LENGTHS { "Shortest", "Short",
                        "Medium", "Long", "Longest" };
                    const QString TOOLTIP_TEXT =
                        I18N(TRAIL_LENGTHS[s->value()]);
                    QToolTip::showText(QCursor::pos(), TOOLTIP_TEXT, s);
                }
                return false;
            }

            // Show also on interaction.
            if (e->type() == QEvent::ToolTip ||
                e->type() == QEvent::MouseMove) {
                if (!s->isSliderDown()) {
                    const QStringList TRAIL_LENGTHS { "Shortest", "Short",
                        "Medium", "Long", "Longest" };
                    const QString TOOLTIP_TEXT =
                        I18N(TRAIL_LENGTHS[s->value()]);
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
