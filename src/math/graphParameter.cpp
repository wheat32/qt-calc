#include "graphParameter.h"

#include <algorithm>
#include <cmath>

#include "graphMath.h"

namespace
{
// A step that suits a range divides it into about this many.
constexpr double SUITABLE_STEPS = 200.0;
constexpr double MAX_STEPS = 100000.0;
// What is left of a step where the value should be 0.
constexpr double ROUNDING = 1e-6;
} // namespace

void GraphParameter::setValue(const double newValue)
{
    if (std::isfinite(newValue) == false) return;
    value = newValue;
    if (value < minimum || value > maximum)
    {
        setRange(std::min(minimum, value), std::max(maximum, value));
    }
}

void GraphParameter::setRange(const double newMinimum, const double newMaximum)
{
    if (std::isfinite(newMaximum - newMinimum) == false || newMinimum >= newMaximum) return;
    minimum = newMinimum;
    maximum = newMaximum;
    value = std::clamp(value, minimum, maximum);
    step = GraphMath::gridStep(maximum - minimum, SUITABLE_STEPS, 1.0);
}

void GraphParameter::setStep(const double newStep)
{
    if (std::isfinite(newStep) == false || newStep <= 0.0 || newStep > maximum - minimum) return;
    step = newStep;
}

int GraphParameter::positions() const
{
    // The last step may be shorter, to end at the maximum.
    const double steps = (maximum - minimum) / step;
    return static_cast<int>(std::ceil(std::min(steps - ROUNDING, MAX_STEPS)));
}

int GraphParameter::position() const
{
    if (value >= maximum)
    {
        return positions();
    }
    return static_cast<int>(std::lround(std::clamp((value - minimum) / step, 0.0,
                                                   static_cast<double>(positions()))));
}

void GraphParameter::moveTo(const int position)
{
    if (position >= positions())
    {
        value = maximum;
        return;
    }
    value = minimum + std::max(position, 0) * step;
    if (std::abs(value) < step * ROUNDING)
    {
        value = 0.0;
    }
}
