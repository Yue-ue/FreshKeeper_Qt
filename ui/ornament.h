#ifndef ORNAMENT_H
#define ORNAMENT_H

#include <QLabel>
#include <QRect>

class QPaintEvent;

class GoldOutlineLabel : public QLabel {
public:
    explicit GoldOutlineLabel(const QString &text = {}, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};

// 首页四处小字的四种"托底"处理，风格统一在羊皮纸棕色系内，但彼此手法不同：
//   OrnamentTitle —— 木刻标题：右侧细线收菱形 + 下方长短双线（无底色）
//   ChipLabel     —— 小贴纸：米色半透底 + 棕细边 + 圆角（样式走 QSS）
//   LedgerBand    —— 账本横条：上下细线夹浅色带，两端菱形
//   RibbonLabel   —— 丝带托底：两端燕尾剪口的窄缎带，文字压其上

class OrnamentTitle : public GoldOutlineLabel {
    Q_OBJECT
public:
    explicit OrnamentTitle(const QString &text, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;
};

class ChipLabel : public GoldOutlineLabel {
    Q_OBJECT
public:
    explicit ChipLabel(const QString &text, QWidget *parent = nullptr);
    // 贴在指定矩形的右缘，垂直居中；宽度按文字自适应
    void anchorRightIn(const QRect &rect);

protected:
    void changeEvent(QEvent *event) override;

private:
    void updateChipSize();
    QRect m_anchor;
};

class LedgerBand : public GoldOutlineLabel {
    Q_OBJECT
public:
    explicit LedgerBand(const QString &text, QWidget *parent = nullptr);
    // 在指定矩形内居中，宽度按文字自适应（避免横条超出纸面）
    void anchorCenterIn(const QRect &rect);
    // 换文字后重新量宽
    void setBandText(const QString &text);

protected:
    void changeEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void updateBandSize();
    QRect m_anchor;
};

class RibbonLabel : public GoldOutlineLabel {
    Q_OBJECT
public:
    explicit RibbonLabel(const QString &text, QWidget *parent = nullptr);
    // 在指定矩形内居中，宽度按文字自适应
    void anchorCenterIn(const QRect &rect);

protected:
    void changeEvent(QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    void updateRibbonSize();
    QRect m_anchor;
};

#endif  // ORNAMENT_H
