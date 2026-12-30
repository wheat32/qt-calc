#pragma once

#include <QWidget>

#include "../math/graphParameter.h"

class NumberField;
class ParameterSlider;

// A letter in the equations of a graph: its value as a number and on a slider,
// and on request the range and the step of the slider.
class ParameterRow : public QWidget
{
    Q_OBJECT

public:
    ParameterRow(const QString& name, const GraphParameter& parameter, QWidget* parent = nullptr);

    [[nodiscard]] QString name() const { return m_name; }
    [[nodiscard]] const GraphParameter& parameter() const { return m_parameter; }
    void setParameter(const GraphParameter& parameter);

signals:
    // While the slider moves, or a number is typed.
    void changed();
    // The slider was let go, or a number is complete.
    void finished();

private:
    void createRange(QWidget* range);
    void readRange();
    void readStep();
    // Shows the parameter, but leaves the text alone that is being typed.
    void refresh();

    QString m_name;
    GraphParameter m_parameter;
    NumberField* m_value;
    ParameterSlider* m_slider;
    NumberField* m_minimum = nullptr;
    NumberField* m_step = nullptr;
    NumberField* m_maximum = nullptr;
};
