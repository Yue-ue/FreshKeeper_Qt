#include "ornament.h"

#include <QEvent>
#include <QFontMetrics>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QStyle>
#include <QStyleOption>

namespace {
const QColor kInk(0x2E, 0x1D, 0x0C);
const QColor kLine(0xA5, 0x82, 0x4F);
const QColor kLineSoft(0x7A, 0x5A, 0x33);
const QColor kRibbon(0xC7, 0xA1, 0x6E);
const QColor kRibbonEdge(0x8E, 0x6B, 0x3F);
}  // namespace

GoldOutlineLabel::GoldOutlineLabel(const QString &text, QWidget *parent)
    : QLabel(text, parent) {}

void GoldOutlineLabel::paintEvent(QPaintEvent *event) {
    if (!property("goldOutline").toBool()) {
        QLabel::paintEvent(event);
        return;
    }
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QStyleOption option;
    option.initFrom(this);
    style()->drawPrimitive(QStyle::PE_Widget, &option, &painter, this);

    const QString labelText = text();
    if (labelText.isEmpty()) return;
    const QFont labelFont = font();
    const QFontMetrics metrics(labelFont);
    const QRect area = contentsRect();
    const int textWidth = metrics.horizontalAdvance(labelText);
    int x = area.left();
    if (alignment() & Qt::AlignHCenter) x = area.center().x() - textWidth / 2;
    else if (alignment() & Qt::AlignRight) x = area.right() - textWidth + 1;
    else if (alignment() & Qt::AlignAbsolute) x = area.left();
    const int baseline = area.top() + (area.height() - metrics.height()) / 2 + metrics.ascent();

    QPainterPath glyphs;
    glyphs.addText(x, baseline, labelFont, labelText);
    const QPen goldPen(QColor(0xC4, 0x91, 0x3C), 1.15, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.strokePath(glyphs, goldPen);
    painter.fillPath(glyphs, palette().color(isEnabled() ? QPalette::Active : QPalette::Disabled, QPalette::WindowText));
}

// ---------------------------------------------------------------- 木刻标题

OrnamentTitle::OrnamentTitle(const QString &text, QWidget *parent) : GoldOutlineLabel(text, parent) {
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void OrnamentTitle::paintEvent(QPaintEvent *event) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QFontMetrics fm(font());
    const int textW = fm.horizontalAdvance(text());
    const int textH = fm.height();
    const int top = (height() - textH) / 2;
    const int midY = top + textH / 2;

    // 文字右侧延伸细线，末端收一枚小菱形
    const int x0 = textW + 12;
    const int x1 = width() - 8;
    if (x1 > x0 + 10) {
        QPen pen(QColor(0x8A, 0x6A, 0x3F, 220), 1);
        p.setPen(pen);
        p.drawLine(x0, midY, x1 - 8, midY);
        QPolygonF dia;
        dia << QPointF(x1 - 6, midY - 3.5) << QPointF(x1 - 2, midY)
            << QPointF(x1 - 6, midY + 3.5) << QPointF(x1 - 10, midY);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0x8A, 0x6A, 0x3F, 235));
        p.drawPolygon(dia);
    }

    // 文字下方：一长一短两条细线
    const int y = top + textH + 3;
    if (y < height() - 1) {
        QPen longPen(QColor(0x6B, 0x4A, 0x28, 190), 1);
        p.setPen(longPen);
        p.drawLine(2, y, 80, y);
        QPen shortPen(QColor(0x6B, 0x4A, 0x28, 150), 1);
        p.setPen(shortPen);
        p.drawLine(86, y, 112, y);
    }

    p.end();
    GoldOutlineLabel::paintEvent(event);
}

// ---------------------------------------------------------------- 小贴纸

ChipLabel::ChipLabel(const QString &text, QWidget *parent) : GoldOutlineLabel(text, parent) {
    setAlignment(Qt::AlignCenter);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void ChipLabel::anchorRightIn(const QRect &rect) {
    m_anchor = rect;
    updateChipSize();
}

void ChipLabel::changeEvent(QEvent *event) {
    QLabel::changeEvent(event);
    if (event->type() == QEvent::StyleChange || event->type() == QEvent::FontChange) updateChipSize();
}

void ChipLabel::updateChipSize() {
    if (text().isEmpty()) return;
    const QFontMetrics fm(font());
    const int w = fm.horizontalAdvance(text()) + 24;  // 左右各 10px 内边距 + 边框余量
    const int h = fm.height() + 10;                   // 上下各 3px 内边距 + 边框余量
    setFixedSize(w, h);
    if (!m_anchor.isNull())
        setGeometry(m_anchor.right() - w + 1, m_anchor.center().y() - h / 2, w, h);
}

// ---------------------------------------------------------------- 账本横条

LedgerBand::LedgerBand(const QString &text, QWidget *parent) : GoldOutlineLabel(text, parent) {
    setAlignment(Qt::AlignCenter);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void LedgerBand::anchorCenterIn(const QRect &rect) {
    m_anchor = rect;
    updateBandSize();
}

void LedgerBand::changeEvent(QEvent *event) {
    QLabel::changeEvent(event);
    if (event->type() == QEvent::StyleChange || event->type() == QEvent::FontChange) updateBandSize();
}

void LedgerBand::setBandText(const QString &text) {
    setText(text);
    updateBandSize();
}

void LedgerBand::updateBandSize() {
    if (text().isEmpty()) return;
    const QFontMetrics fm(font());
    const int w = fm.horizontalAdvance(text()) + 76;  // 文字两侧留出菱形与空隙
    const int h = fm.height() + 12;
    setFixedSize(w, h);
    if (!m_anchor.isNull())
        setGeometry(m_anchor.center().x() - w / 2, m_anchor.center().y() - h / 2, w, h);
}

void LedgerBand::paintEvent(QPaintEvent *event) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF r = QRectF(rect()).adjusted(1, 2, -1, -2);
    p.fillRect(r, QColor(255, 250, 238, 150));

    QPen pen(QColor(0x8A, 0x6A, 0x3F, 235), 1);
    p.setPen(pen);
    p.drawLine(QPointF(r.left(), r.top()), QPointF(r.right(), r.top()));
    p.drawLine(QPointF(r.left(), r.bottom()), QPointF(r.right(), r.bottom()));

    // 菱形收口贴在文字两侧，而不是横条两端（两端离文字太远看不见）
    const QFontMetrics fm(font());
    const qreal textW = fm.horizontalAdvance(text());
    const qreal cy = r.center().y();
    const qreal size = 3.2;
    const qreal lx = (r.width() - textW) / 2 - 14;
    const qreal rx = (r.width() + textW) / 2 + 14;
    if (lx > r.left() + 12 && rx < r.right() - 12) {
        QPolygonF left;
        left << QPointF(lx, cy - size) << QPointF(lx + size * 1.4, cy)
             << QPointF(lx, cy + size) << QPointF(lx - size * 1.4, cy);
        QPolygonF right;
        right << QPointF(rx, cy - size) << QPointF(rx + size * 1.4, cy)
              << QPointF(rx, cy + size) << QPointF(rx - size * 1.4, cy);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0x8A, 0x6A, 0x3F, 235));
        p.drawPolygon(left);
        p.drawPolygon(right);
    }

    p.end();
    GoldOutlineLabel::paintEvent(event);
}

// ---------------------------------------------------------------- 丝带托底

RibbonLabel::RibbonLabel(const QString &text, QWidget *parent) : GoldOutlineLabel(text, parent) {
    setAlignment(Qt::AlignCenter);
    setAttribute(Qt::WA_TransparentForMouseEvents);
}

void RibbonLabel::anchorCenterIn(const QRect &rect) {
    m_anchor = rect;
    updateRibbonSize();
}

void RibbonLabel::changeEvent(QEvent *event) {
    QLabel::changeEvent(event);
    if (event->type() == QEvent::StyleChange || event->type() == QEvent::FontChange) updateRibbonSize();
}

void RibbonLabel::updateRibbonSize() {
    if (text().isEmpty()) return;
    const QFontMetrics fm(font());
    const int w = fm.horizontalAdvance(text()) + 46;  // 两侧留出燕尾剪口 + 内边距
    const int h = fm.height() + 8;
    setFixedSize(w, h);
    if (!m_anchor.isNull())
        setGeometry(m_anchor.center().x() - w / 2, m_anchor.center().y() - h / 2, w, h);
}

void RibbonLabel::paintEvent(QPaintEvent *event) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const qreal w = width();
    const qreal h = height();
    const qreal notch = 7.0;
    QPolygonF ribbon;
    ribbon << QPointF(0, 1) << QPointF(w, 1) << QPointF(w - notch, h / 2)
           << QPointF(w, h - 1) << QPointF(0, h - 1) << QPointF(notch, h / 2);

    p.setPen(QPen(QColor(kRibbonEdge.red(), kRibbonEdge.green(), kRibbonEdge.blue(), 170), 1));
    p.setBrush(kRibbon);
    p.drawPolygon(ribbon);

    p.end();
    GoldOutlineLabel::paintEvent(event);
}
