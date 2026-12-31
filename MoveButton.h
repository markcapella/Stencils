
#pragma once


/**
 * Simple class to represent a MoveButton.
 *
 */
class MoveButton : public Button {
    public:
        MoveButton(const double mXPos, const double mYPos) :
            Button(mXPos, mYPos) { setDraggable(true); }

        void click(const Window window) override;

        void updateDialog() override;
};
