#pragma once

// graphParameter.h
// A letter in an equation that stands for a number, such as the a and b of
// "y = ax + b", and the values that its slider can be moved to.

struct GraphParameter
{
    double value = 1.0;
    double minimum = -10.0;
    double maximum = 10.0;
    double step = 0.1;

    // Makes room on the slider for a value beyond its ends.
    void setValue(double newValue);
    // Also changes the step, to one that suits the range. Nothing happens unless
    // the minimum is below the maximum.
    void setRange(double newMinimum, double newMaximum);
    // Nothing happens unless it is above 0 and fits into the range.
    void setStep(double newStep);

    // The slider's places are numbered from 0 to positions().
    [[nodiscard]] int positions() const;
    [[nodiscard]] int position() const;
    void moveTo(int position);
};
