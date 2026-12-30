#pragma once

#include <QAbstractButton>
#include <QString>

// ---------------------------------------------------------------------------
// CalcButton - every button of the calculator: the keys of the keypads, and
// the flat ones in the header, the memory row and the toolbars.
//
// The label is text with simple markup, or an icon from :/assets:
//   "x^{2}"        a raised part
//   "log_{y}x"     a lowered part
//   "@backspace"   the icon backspace.svg
// ---------------------------------------------------------------------------
class CalcButton : public QAbstractButton
{
    Q_OBJECT

public:
    enum class Role
    {
        Number,   // the digits
        Function, // the operators and functions
        Accent,   // the equals key
        Subtle,   // no background until hovered
    };

    // `name` is what the key does, for the tooltip and for screen readers.
    explicit CalcButton(const QString& label, Role role, const QString& name = QString(), QWidget* parent = nullptr);

    void setLabel(const QString& label);
    [[nodiscard]] QString label() const { return m_label; }
    // Changes the name given to the constructor. `shortcut` is added to the
    // tooltip only.
    void setName(const QString& name, const QString& shortcut = QString());

    // Shows a small arrow after the label: the button opens a flyout.
    void setHasMenu(bool hasMenu);
    // Text at the start of the line instead of centered.
    void setLeftAligned(bool leftAligned);
    // The largest label size, in pixels; keys shrink it to fit.
    void setLabelSize(int pixels);
    void setBold(bool bold);
    // Enlarges the label or icon, in a large window.
    void setLabelScale(double scale);
    // How a checkable button shows that it is on: with an accent line under
    // it (the default), or filled with the accent color.
    void setFilledWhenChecked(bool filled);

    [[nodiscard]] QSize sizeHint() const override;
    [[nodiscard]] QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    [[nodiscard]] bool isIcon() const;
    [[nodiscard]] QFont labelFont(int pixels) const;

    QString m_label;
    Role m_role;
    bool m_hasMenu = false;
    bool m_leftAligned = false;
    bool m_filledWhenChecked = false;
    int m_labelSize = 0;
    double m_labelScale = 1.0;
    bool m_bold = false;
};

// Draws and measures text with the markup of a CalcButton's label.
namespace MarkupText
{
[[nodiscard]] qreal width(const QString& markup, const QFont& font);
void paint(QPainter* painter, const QRectF& rect, const QString& markup, const QFont& font, Qt::Alignment alignment);
} // namespace MarkupText
