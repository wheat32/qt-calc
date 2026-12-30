#include "constantPicker.h"

#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QVBoxLayout>

#include "../math/constants.h"
#include "../math/numberFormat.h"
#include "../themeManager.h"

namespace
{
constexpr int TITLE_SIZE  = 16;
constexpr int NAME_SIZE   = 14;
constexpr int VALUE_SIZE  = 12;
constexpr int ROW_PADDING = 8;
constexpr int LINE_GAP    = 2;
constexpr int SYMBOL_GAP  = 12;
constexpr int VALUE_DIGITS = 12;
constexpr qreal ROW_RADIUS = 4.0;

constexpr int INDEX_ROLE  = Qt::UserRole;
constexpr int VALUE_ROLE  = Qt::UserRole + 1;
constexpr int SYMBOL_ROLE = Qt::UserRole + 2;

QFont sized(QFont font, const int pixels)
{
    font.setPixelSize(pixels);
    return font;
}

// Of a line of text. Other scripts come from other fonts, which can be taller
// than the app's.
int lineHeight(const QFont& font, const QString& text)
{
    const QFontMetrics metrics(font);
    return qMax(metrics.height(), metrics.size(Qt::TextSingleLine, text).height());
}

// The name with the value under it and the symbol at the right; categories
// as headings.
class ConstantDelegate : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    [[nodiscard]] QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        int height = 2 * ROW_PADDING + lineHeight(sized(option.font, NAME_SIZE), index.data().toString());
        if (index.data(INDEX_ROLE).isValid() == true)
        {
            height += LINE_GAP + QFontMetrics(sized(option.font, VALUE_SIZE)).height();
        }
        return {0, height};
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        const ThemeColors& colors = ThemeManager::instance().colors();
        const bool isHeading = index.data(INDEX_ROLE).isValid() == false;
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        if (isHeading == false && (option.state & (QStyle::State_MouseOver | QStyle::State_Selected)) != 0)
        {
            painter->setPen(Qt::NoPen);
            painter->setBrush(colors.subtle.hover);
            painter->drawRoundedRect(option.rect, ROW_RADIUS, ROW_RADIUS);
        }
        const QRect area = option.rect.adjusted(ROW_PADDING, ROW_PADDING, -ROW_PADDING, -ROW_PADDING);
        QFont nameFont = sized(option.font, NAME_SIZE);
        if (isHeading == true)
        {
            nameFont.setWeight(QFont::DemiBold);
        }

        const QString symbol = index.data(SYMBOL_ROLE).toString();
        painter->setFont(nameFont);
        painter->setPen(colors.textSecondary);
        // Symbols and values read from left to right in every language.
        painter->setLayoutDirection(Qt::LeftToRight);
        painter->drawText(area, QStyle::visualAlignment(option.direction, Qt::AlignRight) | Qt::AlignVCenter, symbol);
        painter->setLayoutDirection(option.direction);
        const int width = area.width() - painter->fontMetrics().horizontalAdvance(symbol) - SYMBOL_GAP;

        painter->setPen(isHeading == true ? colors.textSecondary : colors.text);
        const QString name = index.data().toString();
        painter->drawText(area, Qt::AlignLeft | Qt::AlignTop,
                          painter->fontMetrics().elidedText(name, Qt::ElideRight, width));
        if (isHeading == false)
        {
            painter->setFont(sized(option.font, VALUE_SIZE));
            painter->setPen(colors.textSecondary);
            const Qt::Alignment start = QStyle::visualAlignment(option.direction, Qt::AlignLeft);
            painter->setLayoutDirection(Qt::LeftToRight);
            painter->drawText(area.adjusted(0, lineHeight(nameFont, name) + LINE_GAP, 0, 0), start | Qt::AlignTop,
                              painter->fontMetrics().elidedText(index.data(VALUE_ROLE).toString(), Qt::ElideRight,
                                                                width));
        }
        painter->restore();
    }
};
} // namespace

ConstantPicker::ConstantPicker(QWidget* parent)
    : QWidget(parent), m_search(new QLineEdit(this)), m_list(new QListWidget(this))
{
    QVBoxLayout* layout = new QVBoxLayout(this);
    QLabel* title = new QLabel(tr("Constants"), this);
    QFont titleFont = sized(title->font(), TITLE_SIZE);
    titleFont.setWeight(QFont::DemiBold);
    title->setFont(titleFont);
    layout->addWidget(title);
    m_search->setPlaceholderText(tr("Search constants"));
    m_search->setClearButtonEnabled(true);
    layout->addWidget(m_search);
    m_list->setItemDelegate(new ConstantDelegate(m_list));
    m_list->setMouseTracking(true);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setFocusPolicy(Qt::NoFocus);
    layout->addWidget(m_list, 1);
    setFocusProxy(m_search);
    m_search->installEventFilter(this);

    connect(m_search, &QLineEdit::textChanged, this, &ConstantPicker::refresh);
    connect(m_search, &QLineEdit::returnPressed, this, [this]()
    {
        const QListWidgetItem* item = m_list->currentItem();
        if (item == nullptr || item->data(INDEX_ROLE).isValid() == false) return;
        emit chosen(item->data(INDEX_ROLE).toInt());
    });
    connect(m_list, &QListWidget::itemClicked, this, [this](const QListWidgetItem* item)
    {
        if (item->data(INDEX_ROLE).isValid() == false) return;
        emit chosen(item->data(INDEX_ROLE).toInt());
    });
    refresh();
}

void ConstantPicker::refresh()
{
    m_list->clear();
    NumberFormat::Options options;
    options.digits = VALUE_DIGITS;
    options.grouping = false;
    QString category;
    bool selected = false;
    const QList<Constants::Constant>& all = Constants::all();
    for (int i = 0; i < all.size(); ++i)
    {
        const Constants::Constant& constant = all.at(i);
        if (Constants::matches(constant, m_search->text()) == false) continue;
        if (Constants::categoryName(constant) != category)
        {
            category = Constants::categoryName(constant);
            QListWidgetItem* heading = new QListWidgetItem(category, m_list);
            heading->setFlags(Qt::NoItemFlags);
        }
        QListWidgetItem* item = new QListWidgetItem(Constants::name(constant), m_list);
        item->setData(INDEX_ROLE, i);
        item->setData(SYMBOL_ROLE, QString::fromUtf8(constant.symbol));
        const QString value = NumberFormat::format(Constants::value(constant), options, QLocale());
        const QString unit = QString::fromUtf8(constant.unit);
        item->setData(VALUE_ROLE, unit.isEmpty() == true ? value : value + QLatin1Char(' ') + unit);
        if (selected == false && m_search->text().isEmpty() == false)
        {
            // The best match is what Enter takes.
            m_list->setCurrentItem(item);
            selected = true;
        }
    }
    if (m_list->count() == 0)
    {
        QListWidgetItem* nothing = new QListWidgetItem(tr("No constants found."), m_list);
        nothing->setFlags(Qt::NoItemFlags);
    }
}

bool ConstantPicker::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() != QEvent::KeyPress)
    {
        return QWidget::eventFilter(watched, event);
    }
    const int key = static_cast<QKeyEvent*>(event)->key();
    if (key != Qt::Key_Down && key != Qt::Key_Up)
    {
        return QWidget::eventFilter(watched, event);
    }
    // The arrow keys move through the list while typing goes on in the field.
    const int step = key == Qt::Key_Down ? 1 : -1;
    int row = m_list->currentRow() + step;
    while (row >= 0 && row < m_list->count() && m_list->item(row)->data(INDEX_ROLE).isValid() == false)
    {
        row += step;
    }
    if (row >= 0 && row < m_list->count())
    {
        m_list->setCurrentRow(row);
    }
    return true;
}
