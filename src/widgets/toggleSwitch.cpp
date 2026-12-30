#include "toggleSwitch.h"

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPropertyAnimation>

#include "../themeManager.h"

namespace
{
constexpr int    ANIM_DURATION_MS     = 150;
constexpr qreal  KNOB_POS_ON          = 1.0;
constexpr int    KNOB_INSET           = 5;
constexpr qreal  TRACK_INSET          = 0.5;
} // namespace

ToggleSwitch::ToggleSwitch(QWidget* parent) : QWidget(parent)
{
    setFixedSize(ToggleSwitch::sizeHint());
    setFocusPolicy(Qt::TabFocus);
    setAttribute(Qt::WA_Hover);
    connect(&ThemeManager::instance(), &ThemeManager::changed, this, qOverload<>(&QWidget::update));
    m_anim = new QPropertyAnimation(this, "knobPos", this);
    m_anim->setDuration(ANIM_DURATION_MS);
    m_anim->setEasingCurve(QEasingCurve::InOutQuad);
}

void ToggleSwitch::setOn(const bool on, const bool animate)
{
    if (m_on == on) return;
    m_on = on;

    m_anim->stop();

    if (animate == true)
    {
        m_anim->setStartValue(m_knobPos);
        m_anim->setEndValue(on == true ? KNOB_POS_ON : 0.0);
        m_anim->start();
    }
    else
    {
        m_knobPos = on == true ? KNOB_POS_ON : 0.0;
        update();
    }
}

void ToggleSwitch::setOnAsUser(const bool on)
{
    if (m_on == on) return;
    setOn(on);
    emit toggled(m_on);
}

void ToggleSwitch::paintEvent(QPaintEvent*)
{
    const ThemeColors& colors = ThemeManager::instance().colors();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF track = QRectF(rect()).adjusted(TRACK_INSET, TRACK_INSET, -TRACK_INSET, -TRACK_INSET);
    const qreal radius = track.height() / 2.0;

    // An outline while off, which the accent color fills as it turns on.
    p.setPen(QPen(isEnabled() == true ? colors.textSecondary : colors.textDisabled, 1.0));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(track, radius, radius);
    p.setPen(Qt::NoPen);
    p.setOpacity(m_knobPos);
    p.setBrush(isEnabled() == true ? colors.accent.normal : colors.textDisabled);
    p.drawRoundedRect(QRectF(rect()), height() / 2.0, height() / 2.0);
    p.setOpacity(1.0);

    const qreal knob = height() - 2 * KNOB_INSET;
    // On is where lines end.
    const qreal position = isRightToLeft() == true ? 1.0 - m_knobPos : m_knobPos;
    const qreal x = KNOB_INSET + (width() - 2 * KNOB_INSET - knob) * position;
    p.setBrush(m_on == true ? colors.accentText : colors.textSecondary);
    p.drawEllipse(QRectF(x, KNOB_INSET, knob, knob));

    if (hasFocus() == true)
    {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(colors.text, 1.0));
        p.drawRoundedRect(track, radius, radius);
    }
}

void ToggleSwitch::mousePressEvent(QMouseEvent* e)
{
    if (e->button() == Qt::LeftButton)
    {
        setOnAsUser(m_on == false);
    }
    QWidget::mousePressEvent(e);
}

void ToggleSwitch::keyPressEvent(QKeyEvent* e)
{
    if (e->key() == Qt::Key_Space)
    {
        setOnAsUser(m_on == false);
        return;
    }
    QWidget::keyPressEvent(e);
}
