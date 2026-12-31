
#pragma once

/**
 * Simple class to represent a PinButton.
 */
class PinButton : public Button {
    public:
        PinButton(const double mXPos, const double mYPos) :
            Button(mXPos, mYPos) { }

        void click(const Window window) override;

        void updateDialog() override;
};
