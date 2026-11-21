#pragma once

#include <QPushButton>
#include <QRectF>
#include <QWidget>

// 华丽复古底图：整个窗口是一幅 1536x1024 的手绘厨房场景插画，
// 所有控件按底图坐标系定位后缩放到固定窗口 1080x720。
namespace Backdrop {

constexpr int BASE_W = 1536;
constexpr int BASE_H = 1024;
constexpr int WIN_W = 1440;
constexpr int WIN_H = 960;

inline double scale() { return WIN_W / double(BASE_W); }

inline QRectF baseRect(int x, int y, int w, int h) { return QRectF(x, y, w, h); }

inline QRect winRect(const QRectF &base) {
    return QRect(int(base.x() * scale()), int(base.y() * scale()),
                 int(base.width() * scale()), int(base.height() * scale()));
}

// 顶部匾额标题区
inline QRectF titlePlaque() { return baseRect(555, 30, 423, 100); }
inline QRectF subtitleRect() { return baseRect(555, 108, 423, 40); }

// 左右六个挂牌（导航）：0-2 在左列，3-5 在右列
inline QRectF navPlaque(int index) {
    static const QRectF rects[6] = {
        baseRect(82, 160, 152, 188),  baseRect(82, 398, 152, 174),
        baseRect(82, 630, 152, 170),  baseRect(1304, 160, 140, 188),
        baseRect(1304, 398, 140, 174), baseRect(1304, 630, 140, 170),
    };
    return rects[index];
}

// 中央羊皮纸面板与内部三条横条
inline QRectF panel() { return baseRect(434, 210, 682, 594); }
// 羊皮纸面板内沿：内容一律落在这个范围内，不压雕花框
inline QRectF panelInner() { return baseRect(460, 245, 630, 510); }
inline QRectF strip(int index) {
    static const QRectF rects[3] = {
        baseRect(491, 282, 564, 133), baseRect(491, 435, 564, 131),
        baseRect(491, 590, 564, 121),
    };
    return rects[index];
}

// 底部三个木牌按钮（矩形按底图牌面多阈值扫描实测对齐：中心 487 / 770 / 1048）
inline QRectF woodButton(int index) {
    static const QRectF rects[3] = {
        baseRect(412, 836, 150, 84), baseRect(702, 836, 136, 84),
        baseRect(978, 836, 140, 84),
    };
    return rects[index];
}

}  // namespace Backdrop

// 画整幅手绘底图的中央控件（随当前页切换场景）
class BackdropWidget : public QWidget {
    Q_OBJECT

public:
    explicit BackdropWidget(QWidget *parent = nullptr);
    void setPage(int page);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int m_page = 0;
};

// 挂牌导航按钮：平时透明，选中时在牌面画金色描边与微光
class PlaqueButton : public QPushButton {
    Q_OBJECT

public:
    explicit PlaqueButton(const QString &text, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};

// 底部木牌按钮：同样的自绘语言，字号更小
class WoodButton : public QPushButton {
    Q_OBJECT

public:
    explicit WoodButton(const QString &text, QWidget *parent = nullptr);
    // 个别底图牌面图案在按钮矩形内不居中，用文字水平偏移修正
    void setTextOffsetDx(int dx) { m_textDx = dx; }

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int m_textDx = 0;
};
