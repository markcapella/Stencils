
#pragma once

#include <QDesktopServices>
#include <QLabel>
#include <QMessageBox>
#include <QVBoxLayout>

/**
 * Simple class to represent an AboutDialog.
 *
 */
class AboutDialog : public QDialog {
    Q_OBJECT

    public:
        static inline const int FONT_BASE_SIZE = 10;

        // Tiling Window managers.
        static inline const QStringList TILING_WM_NAMES = {
            "awesome", "i3", "dwm", "bspwm", "xmonad", "herbstluftwm"
        };

        /**
         * Constructor.
         */
        explicit AboutDialog(QWidget* parent = nullptr);

        /**
         * Setters for wind status & velocity.
         */
        void setWindStatus(const QString status) {
            const QString STATUS_LABEL = "Wind status : " + status;
            if (mWindStatusLabel->text() != STATUS_LABEL) {
                mWindStatusLabel->setText(STATUS_LABEL);
            }
        }

        void setWindVelocity(const float velocity) {
            QString windVelocity = QString::number(std::abs(velocity),
                'f', 1);
            if (velocity > 0.0f) {
                windVelocity.prepend("→");
            } else if (velocity < 0.0f) {
                windVelocity.prepend("←");
            } else windVelocity.prepend(" ");

            const QString VELOCITY_LABEL = "Wind dir & vel : " +
                windVelocity;
            if (mWindVelocityLabel->text() != VELOCITY_LABEL) {
                mWindVelocityLabel->setText(VELOCITY_LABEL);
            }
        }

    protected:
        /**
         * Close the AboutDialog when the window is closed
         * by clicking top-right 'X' button.
         *
         * Accept the close event so the system knows we handled
         * the window destruction.
         */
        void closeEvent(QCloseEvent* event) override;

    private:
        /**
         * Members.
         */

        QLabel* mWindStatusLabel = nullptr;
        QLabel* mWindVelocityLabel = nullptr;
};
