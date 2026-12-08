#include "ui/HistoryItemDelegate.h"

#include <QAbstractItemModel>
#include <QAbstractItemView>
#include <QFontDatabase>
#include <QIcon>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOptionViewItem>

#include "ui/Theme.h"

#include <cmath>

namespace {

constexpr qreal kPi = 3.14159265358979323846;
constexpr int kSideInset = 2;
constexpr int kTopInset = 3;
constexpr int kBottomInset = 3;
constexpr int kRadius = 8;
constexpr int kPadding = 12;
constexpr int kMetaHeight = 18;
constexpr int kGap = 4;
constexpr int kThumbSize = 44;
constexpr int kThumbRadius = 6;
constexpr int kStarSize = 16;
constexpr int kHitPadding = 10;
constexpr int kBodyPixel = 13;
constexpr int kMetaPixel = 11;
constexpr int kCollapsedLines = 2;
constexpr int kExpandedLines = 40;

QPainterPath starPath(const QRectF &rect)
{
    QPainterPath path;
    const qreal centerX = rect.center().x();
    const qreal centerY = rect.center().y();
    const qreal outer = qMin(rect.width(), rect.height()) / 2.0;
    const qreal inner = outer * 0.45;

    for (int i = 0; i < 10; ++i) {
        const qreal radius = (i % 2 == 0) ? outer : inner;
        const qreal angle = -kPi / 2 + i * kPi / 5;
        const QPointF point(centerX + radius * std::cos(angle), centerY + radius * std::sin(angle));
        if (i == 0)
            path.moveTo(point);
        else
            path.lineTo(point);
    }
    path.closeSubpath();
    return path;
}

QFont bodyFont(const QFont &base)
{
    QFont font = base;
    font.setPixelSize(kBodyPixel);
    return font;
}

QFont metaFont(const QFont &base)
{
    QFont font = base;
    font.setPixelSize(kMetaPixel);
    return font;
}

QFont timeFont()
{
    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setPixelSize(kMetaPixel);
    return font;
}

// 按宽度贪心折行；最后一行放不下时用省略号收尾。
QStringList wrapText(const QFont &font, const QString &text, int width, int maxLines)
{
    QFontMetrics metrics(font);
    QString remaining = text.simplified();
    QStringList lines;

    while (!remaining.isEmpty() && lines.size() < maxLines) {
        if (lines.size() == maxLines - 1) {
            lines.append(metrics.elidedText(remaining, Qt::ElideRight, width));
            break;
        }
        if (metrics.horizontalAdvance(remaining) <= width) {
            lines.append(remaining);
            break;
        }

        int low = 0;
        int high = remaining.size();
        while (low < high) {
            const int mid = (low + high + 1) / 2;
            if (metrics.horizontalAdvance(remaining.left(mid)) <= width)
                low = mid;
            else
                high = mid - 1;
        }

        int cut = qMax(1, low);
        const int space = remaining.lastIndexOf(QLatin1Char(' '), cut - 1);
        if (space > cut / 2)
            cut = space;

        lines.append(remaining.left(cut).trimmed());
        remaining = remaining.mid(cut).trimmed();
    }

    return lines;
}

} // namespace

HistoryItemDelegate::HistoryItemDelegate(QAbstractItemView *view, QObject *parent)
    : QStyledItemDelegate(parent)
    , m_view(view)
{
}

QRect HistoryItemDelegate::starRect(const QStyleOptionViewItem &option,
                                    const QModelIndex &index) const
{
    // editorEvent 里的 option.rect 宽度随内容变化，visualRect 才是可视区内的实际几何。
    QRect item = option.rect;
    if (m_view && index.isValid())
        item = m_view->visualRect(index);

    const QRect card = item.adjusted(kSideInset, kTopInset, -kSideInset, -kBottomInset);
    return QRect(card.right() - kPadding - kStarSize, card.top() + kPadding, kStarSize, kStarSize);
}

QRect HistoryItemDelegate::hitRect(const QStyleOptionViewItem &option,
                                   const QModelIndex &index) const
{
    return starRect(option, index).adjusted(-kHitPadding, -kHitPadding, kHitPadding, kHitPadding);
}

void HistoryItemDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                                const QModelIndex &index) const
{
    const Theme::Colors &colors = Theme::colors();
    const QRect item = m_view ? m_view->visualRect(index) : option.rect;
    const QRect card = item.adjusted(kSideInset, kTopInset, -kSideInset, -kBottomInset);
    if (card.width() <= 0 || card.height() <= 0)
        return;

    const bool selected = option.state & QStyle::State_Selected;
    const bool hovered = option.state & QStyle::State_MouseOver;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    const QColor background =
        selected ? colors.cardSelected : (hovered ? colors.cardHover : colors.card);
    QPainterPath cardPath;
    cardPath.addRoundedRect(QRectF(card), kRadius, kRadius);
    painter->fillPath(cardPath, background);
    if (selected) {
        QPen pen(colors.accent);
        pen.setWidthF(1.0);
        painter->setPen(pen);
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(cardPath);
    }

    const QIcon icon = qvariant_cast<QIcon>(index.data(Qt::DecorationRole));
    int contentLeft = card.left() + kPadding;
    if (!icon.isNull()) {
        const QRect thumb(card.left() + kPadding, card.top() + kPadding, kThumbSize, kThumbSize);
        painter->save();
        QPainterPath clip;
        clip.addRoundedRect(QRectF(thumb), kThumbRadius, kThumbRadius);
        painter->setClipPath(clip);
        painter->fillRect(thumb, colors.tagBg);

        const QPixmap pixmap = icon.pixmap(thumb.size());
        if (!pixmap.isNull()) {
            const QPixmap scaled = pixmap.scaled(thumb.size(), Qt::KeepAspectRatioByExpanding,
                                                 Qt::SmoothTransformation);
            const QRect target(thumb.center().x() - scaled.width() / 2,
                               thumb.center().y() - scaled.height() / 2, scaled.width(),
                               scaled.height());
            painter->drawPixmap(target, scaled);
        }
        painter->restore();
        contentLeft = thumb.right() + 1 + kGap * 3;
    }

    const int metaRight = card.right() - kPadding - kStarSize - kGap * 2;
    const QRect metaRect(contentLeft, card.top() + kPadding, qMax(0, metaRight - contentLeft),
                         kMetaHeight);

    const QFont time = timeFont();
    const QFont meta = metaFont(option.font);
    const QFontMetrics timeMetrics(time);
    const QFontMetrics metaMetrics(meta);

    const QString stamp = index.data(HistoryItemRole::Time).toString();
    if (!stamp.isEmpty()) {
        painter->setFont(time);
        painter->setPen(colors.textMuted);
        painter->drawText(metaRect, Qt::AlignLeft | Qt::AlignVCenter, stamp);

        int x = metaRect.left() + timeMetrics.horizontalAdvance(stamp) + kGap * 2;
        const QString tag = index.data(HistoryItemRole::Tag).toString();
        if (!tag.isEmpty()) {
            const int tagWidth = metaMetrics.horizontalAdvance(tag) + kPadding;
            const QRect tagRect(x, metaRect.top() + (kMetaHeight - 18) / 2, tagWidth, 18);
            painter->setPen(Qt::NoPen);
            painter->setBrush(colors.tagBg);
            painter->drawRoundedRect(QRectF(tagRect), 9, 9);
            painter->setFont(meta);
            painter->setPen(colors.textMuted);
            painter->drawText(tagRect, Qt::AlignCenter, tag);
        }
    }

    const QString content = index.data(HistoryItemRole::Content).toString();
    const int maxLines =
        index.data(HistoryItemRole::Expanded).toBool() ? kExpandedLines : kCollapsedLines;
    const QFont body = bodyFont(option.font);
    const QRect contentRect(
        contentLeft, card.top() + kPadding + kMetaHeight + kGap,
        qMax(0, card.right() - kPadding - contentLeft),
        qMax(0, card.bottom() - kPadding - (card.top() + kPadding + kMetaHeight + kGap)));
    if (!content.isEmpty() && contentRect.width() > 0) {
        const QStringList lines = wrapText(body, content, contentRect.width(), maxLines);
        painter->setFont(body);
        painter->setPen(colors.text);
        const QFontMetrics bodyMetrics(body);
        const int lineHeight = bodyMetrics.lineSpacing();
        int y = contentRect.top();
        for (const QString &line : lines) {
            painter->drawText(QRect(contentRect.left(), y, contentRect.width(), lineHeight),
                              Qt::AlignLeft | Qt::AlignVCenter, line);
            y += lineHeight;
        }
    }

    const QRect star = starRect(option, index);
    const bool favorite = index.data(HistoryItemRole::Favorite).toBool();
    QPainterPath path = starPath(QRectF(star));
    if (favorite) {
        painter->setBrush(colors.favorite);
        painter->setPen(Qt::NoPen);
    } else {
        painter->setBrush(Qt::NoBrush);
        QPen pen(selected ? colors.accentText : colors.textMuted);
        pen.setWidthF(1.4);
        painter->setPen(pen);
    }
    painter->drawPath(path);

    painter->restore();
}

QSize HistoryItemDelegate::sizeHint(const QStyleOptionViewItem &option,
                                    const QModelIndex &index) const
{
    const int viewWidth =
        m_view && m_view->viewport() ? m_view->viewport()->width() : option.rect.width();
    const int cardWidth = qMax(1, viewWidth - kSideInset * 2);
    const QIcon icon = qvariant_cast<QIcon>(index.data(Qt::DecorationRole));
    const int textLeft = kPadding + (icon.isNull() ? 0 : kThumbSize + kGap * 3);
    const int textWidth = qMax(40, cardWidth - textLeft - kPadding);

    const QString content = index.data(HistoryItemRole::Content).toString();
    const int maxLines =
        index.data(HistoryItemRole::Expanded).toBool() ? kExpandedLines : kCollapsedLines;
    const QFont body = bodyFont(option.font);
    const int lines = content.isEmpty() ? 0 : wrapText(body, content, textWidth, maxLines).size();

    int height = kPadding * 2 + kMetaHeight;
    if (lines > 0)
        height += kGap + lines * QFontMetrics(body).lineSpacing();
    // 带缩略图的条目至少要容纳 44px 的图片。
    height = qMax(height, kPadding * 2 + kThumbSize);

    return QSize(0, height + kTopInset + kBottomInset);
}

bool HistoryItemDelegate::editorEvent(QEvent *event, QAbstractItemModel *model,
                                      const QStyleOptionViewItem &option, const QModelIndex &index)
{
    if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonRelease ||
        event->type() == QEvent::MouseButtonDblClick) {
        auto *mouseEvent = static_cast<QMouseEvent *>(event);
        if (!hitRect(option, index).contains(mouseEvent->position().toPoint()))
            return QStyledItemDelegate::editorEvent(event, model, option, index);

        if (event->type() == QEvent::MouseButtonRelease)
            emit starToggled(index.data(HistoryItemRole::Id).toLongLong());
        return true;
    }

    return QStyledItemDelegate::editorEvent(event, model, option, index);
}
