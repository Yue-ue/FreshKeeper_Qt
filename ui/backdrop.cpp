#include "backdrop.h"

#include <QPainter>
#include <QPainterPath>
#include <QFontMetrics>
#include <QPaintEvent>
#include <QPen>
#include <QPixmap>

BackdropWidget::BackdropWidget(QWidget *parent) : QWidget(parent) {}

void BackdropWidget::setPage(int page) {
    // pageStack 索引 -> 底图主题；越界或未知页一律回首页晨光厨房
    if (page < 0 || page > 8) page = 0;
    if (m_page == page) return;
    m_page = page;
    update();
}

void BackdropWidget::paintEvent(QPaintEvent *event) {
    QWidget::paintEvent(event);
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    // 0 首页 1 食材管理 2 消耗记录 3 菜谱推荐 4 家人爱吃 5 食光小屋
    // 6 库存总览复用储物间 7 AI 助手复用账房 8 烹饪游戏复用小馆
    static const int themeForPage[9] = {0, 1, 2, 3, 4, 5, 1, 2, 3};
    static const char *themes[6] = {
        "backdrop_home.jpg",    "backdrop_inventory.jpg", "backdrop_record.jpg",
        "backdrop_recipe.jpg",  "backdrop_family.jpg",    "backdrop_energy.jpg"};
    const int theme = themeForPage[m_page];
    const QPixmap backdrop(QStringLiteral(":/images/deco/%1").arg(themes[theme]));
    if (!backdrop.isNull()) {
        p.drawPixmap(rect(), backdrop,
                     QRectF(0, 0, Backdrop::BASE_W, Backdrop::BASE_H));
    } else {
        p.fillRect(rect(), QColor(0x33, 0x25, 0x1A));
    }
}

namespace {
// 自绘挂牌/木牌按钮的主体：透明底 + 选中金边 + 悬停微光 + 楷体文字
void paintTagButton(QPushButton *button, QPainter &p, int fontSize,
                    const QColor &textColor, int textDx = 0) {
    if (button->isChecked()) {
        p.setPen(QPen(QColor(0xE8, 0xC8, 0x7A, 230), 3));
        p.setBrush(QColor(255, 244, 214, 70));
        p.drawRoundedRect(button->rect().adjusted(3, 3, -3, -3), 8, 8);
    } else if (button->underMouse()) {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 248, 226, 46));
        p.drawRoundedRect(button->rect().adjusted(3, 3, -3, -3), 8, 8);
    }

    QFont font = p.font();
    // 华文中宋：印刷书卷气，与华丽复古底图协调；无华文环境退回楷体
    font.setFamilies({QStringLiteral("STZhongsong"), QStringLiteral("华文中宋"),
                      QStringLiteral("STSong"), QStringLiteral("华文宋体"),
                      QStringLiteral("KaiTi"), QStringLiteral("楷体")});
    font.setPixelSize(fontSize);
    font.setBold(true);
    font.setLetterSpacing(QFont::AbsoluteSpacing, 1.0);
    p.setFont(font);
    // 深色字芯配细金边，贴合主页羊皮纸与木牌的视觉效果。
    const QRect textRect = button->rect().adjusted(textDx, 0, textDx, 0);
    const QFontMetrics metrics(font);
    const int x = textRect.center().x() - metrics.horizontalAdvance(button->text()) / 2;
    const int baseline = textRect.center().y() + (metrics.ascent() - metrics.descent()) / 2;
    QPainterPath glyphs;
    glyphs.addText(x, baseline, font, button->text());
    p.strokePath(glyphs, QPen(QColor(0xC4, 0x91, 0x3C), 1.15, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.fillPath(glyphs, textColor);
}
}  // namespace

PlaqueButton::PlaqueButton(const QString &text, QWidget *parent)
    : QPushButton(text, parent) {
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);
    setCursor(Qt::PointingHandCursor);
}

void PlaqueButton::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    paintTagButton(this, p, 18, QColor(0x2B, 0x1C, 0x0B));
}

WoodButton::WoodButton(const QString &text, QWidget *parent)
    : QPushButton(text, parent) {
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover, true);
}

void WoodButton::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    paintTagButton(this, p, 17, QColor(0x24, 0x17, 0x08), m_textDx);
}
