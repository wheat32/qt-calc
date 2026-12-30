#pragma once

#include <QWidget>

class QLineEdit;
class QListWidget;

// The constants library: a searchable list, shown in a Flyout.
class ConstantPicker : public QWidget
{
    Q_OBJECT

public:
    explicit ConstantPicker(QWidget* parent = nullptr);

signals:
    // `index` is one of Constants::all().
    void chosen(int index);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void refresh();

    QLineEdit* m_search;
    QListWidget* m_list;
};
