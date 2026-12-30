#include "recordList.h"

#include <QEvent>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPainter>
#include <QResizeEvent>
#include <QVBoxLayout>

#include "../themeManager.h"
#include "calcButton.h"

namespace
{
constexpr int DEFAULT_TEXT_SIZE = 20;
constexpr int CAPTION_SIZE      = 13;
constexpr int ROW_PADDING       = 8;
constexpr int ROW_SPACING       = 2;
constexpr qreal ROW_RADIUS      = 4.0;
constexpr int ACTION_LABEL_SIZE = 12;
constexpr int MIN_WRAP_WIDTH    = 40;
// Long lines may break anywhere, as they have few spaces.
constexpr int WRAP_FLAGS = Qt::TextWrapAnywhere | Qt::AlignRight;

class RecordRow : public QAbstractButton
{
public:
    RecordRow(const RecordList::Record& record, const int textSize, const QList<RecordList::Action>& actions,
              const std::function<void(int)>& onAction, QWidget* parent)
        : QAbstractButton(parent), m_record(record), m_textSize(textSize), m_buttons(new QWidget(this))
    {
        setLayoutDirection(Qt::LeftToRight); // numbers, in every language
        setFocusPolicy(Qt::TabFocus);
        setAttribute(Qt::WA_Hover);
        QSizePolicy policy(QSizePolicy::Ignored, QSizePolicy::Fixed);
        policy.setHeightForWidth(true);
        setSizePolicy(policy);
        // What screen readers say: a calculation and its result.
        setAccessibleName(record.caption.isEmpty() == true ? record.text
                                                           : record.caption + QLatin1Char(' ') + record.text);

        QHBoxLayout* layout = new QHBoxLayout(m_buttons);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);
        for (int i = 0; i < actions.size(); ++i)
        {
            CalcButton* button = new CalcButton(actions.at(i).label, CalcButton::Role::Subtle, actions.at(i).name,
                                                m_buttons);
            button->setLabelSize(ACTION_LABEL_SIZE);
            connect(button, &QAbstractButton::clicked, this, [onAction, i]()
            {
                onAction(i);
            });
            layout->addWidget(button);
        }
        m_buttons->hide();
    }

    [[nodiscard]] QSize sizeHint() const override { return {0, heightForWidth(width())}; }
    [[nodiscard]] bool hasHeightForWidth() const override { return true; }

    [[nodiscard]] int heightForWidth(const int width) const override
    {
        const int available = qMax(MIN_WRAP_WIDTH, width - 2 * ROW_PADDING);
        int height = 2 * ROW_PADDING + textHeight(m_record.text, m_textSize, available);
        if (m_record.caption.isEmpty() == false)
        {
            height += textHeight(m_record.caption, CAPTION_SIZE, available) + ROW_SPACING;
        }
        return height;
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        const ThemeColors& colors = ThemeManager::instance().colors();
        QPainter painter(this);
        // Not the app's direction, which a painter takes by itself.
        painter.setLayoutDirection(layoutDirection());
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(hasFocus() == true ? QPen(colors.text) : QPen(Qt::NoPen));
        if (isDown() == true)
        {
            painter.setBrush(colors.subtle.pressed);
        }
        else if (underMouse() == true)
        {
            painter.setBrush(colors.subtle.hover);
        }
        painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), ROW_RADIUS, ROW_RADIUS);

        QRect area = rect().adjusted(ROW_PADDING, ROW_PADDING, -ROW_PADDING, -ROW_PADDING);
        if (m_record.caption.isEmpty() == false)
        {
            const int height = textHeight(m_record.caption, CAPTION_SIZE, area.width());
            painter.setFont(fontOf(CAPTION_SIZE));
            painter.setPen(colors.textSecondary);
            painter.drawText(QRect(area.topLeft(), QSize(area.width(), height)), WRAP_FLAGS, m_record.caption);
            area.setTop(area.top() + height + ROW_SPACING);
        }
        painter.setFont(fontOf(m_textSize));
        painter.setPen(colors.text);
        painter.drawText(area, WRAP_FLAGS, m_record.text);
    }

    void keyPressEvent(QKeyEvent* event) override
    {
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)
        {
            click();
            return;
        }
        QAbstractButton::keyPressEvent(event);
    }

    bool event(QEvent* event) override
    {
        if (event->type() == QEvent::HoverEnter || event->type() == QEvent::FocusIn)
        {
            m_buttons->show();
        }
        else if (event->type() == QEvent::HoverLeave || event->type() == QEvent::FocusOut)
        {
            m_buttons->setVisible(underMouse());
        }
        return QAbstractButton::event(event);
    }

    void resizeEvent(QResizeEvent* event) override
    {
        if (event->oldSize().width() != width())
        {
            updateGeometry(); // the texts need fewer lines, or more
        }
        // At the left, where a right-aligned result rarely reaches.
        const QSize size = m_buttons->sizeHint();
        m_buttons->setGeometry(ROW_SPACING, height() - size.height() - ROW_SPACING, size.width(), size.height());
    }

private:
    [[nodiscard]] QFont fontOf(const int pixels) const
    {
        QFont result = font();
        result.setPixelSize(pixels);
        if (pixels != CAPTION_SIZE)
        {
            result.setWeight(QFont::DemiBold);
        }
        return result;
    }

    [[nodiscard]] int textHeight(const QString& text, const int pixels, const int width) const
    {
        return QFontMetrics(fontOf(pixels)).boundingRect(QRect(0, 0, width, QWIDGETSIZE_MAX), WRAP_FLAGS, text)
            .height();
    }

    RecordList::Record m_record;
    int m_textSize;
    QWidget* m_buttons;
};
} // namespace

RecordList::RecordList(const QString& emptyText, const QList<Action>& actions, QWidget* parent)
    : QScrollArea(parent), m_actions(actions), m_textSize(DEFAULT_TEXT_SIZE), m_empty(new QLabel(emptyText)),
      m_rows(new QWidget), m_layout(new QVBoxLayout(m_rows))
{
    setFrameShape(QFrame::NoFrame);
    setWidgetResizable(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setFocusPolicy(Qt::NoFocus);
    viewport()->setAutoFillBackground(false);
    m_layout->setContentsMargins(0, 0, 0, 0);
    m_layout->setSpacing(ROW_SPACING);
    m_empty->setWordWrap(true);
    m_empty->setMargin(ROW_PADDING);
    m_layout->addWidget(m_empty);
    m_layout->addStretch();
    setWidget(m_rows);
    // After setWidget(), which turns it on.
    m_rows->setAutoFillBackground(false);
}

void RecordList::setRecords(const QList<Record>& records)
{
    const QList<QAbstractButton*> old = m_rows->findChildren<QAbstractButton*>(Qt::FindDirectChildrenOnly);
    for (QAbstractButton* row : old)
    {
        m_layout->removeWidget(row);
        row->hide();
        // Later, because this may be the answer to a click on one of them.
        row->deleteLater();
    }
    m_empty->setVisible(records.isEmpty());
    for (int i = 0; i < records.size(); ++i)
    {
        RecordRow* row = new RecordRow(records.at(i), m_textSize, m_actions, [this, i](const int action)
        {
            emit actionTriggered(i, action);
        }, m_rows);
        connect(row, &QAbstractButton::clicked, this, [this, i]()
        {
            emit chosen(i);
        });
        // Before the stretch at the end.
        m_layout->insertWidget(m_layout->count() - 1, row);
    }
}
