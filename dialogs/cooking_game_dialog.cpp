#include "cooking_game_dialog.h"

#include <QColor>
#include <QDateTime>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLinearGradient>
#include <QList>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPolygonF>
#include <QProgressBar>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSet>
#include <QStyle>
#include <QTimer>
#include <QVBoxLayout>

#include <functional>
#include <utility>
#include <QtMath>

#include "../database/database_manager.h"

namespace {

QColor ingredientColor(const QString &name) {
    if (name.contains(QStringLiteral("西红柿")) || name.contains(QStringLiteral("番茄"))) return QColor(QStringLiteral("#d94f3d"));
    if (name.contains(QStringLiteral("土豆"))) return QColor(QStringLiteral("#c89b62"));
    if (name.contains(QStringLiteral("胡萝卜"))) return QColor(QStringLiteral("#e8913a"));
    if (name.contains(QStringLiteral("鸡蛋"))) return QColor(QStringLiteral("#f3d58a"));
    if (name.contains(QStringLiteral("青椒"))) return QColor(QStringLiteral("#5da44f"));
    if (name.contains(QStringLiteral("黄瓜"))) return QColor(QStringLiteral("#5f9e55"));
    if (name.contains(QStringLiteral("洋葱"))) return QColor(QStringLiteral("#d7b98c"));
    if (name.contains(QStringLiteral("青菜"))) return QColor(QStringLiteral("#6eb45e"));
    if (name.contains(QStringLiteral("蘑菇"))) return QColor(QStringLiteral("#c6a984"));
    return QColor(QStringLiteral("#b98a68"));
}

bool isEgg(const QString &name) {
    return name.contains(QStringLiteral("鸡蛋")) || name.contains(QStringLiteral("蛋"));
}

QString ingredientSlug(const QString &name) {
    if (name.contains(QStringLiteral("西红柿")) || name.contains(QStringLiteral("番茄"))) return QStringLiteral("ing_tomato");
    if (name.contains(QStringLiteral("土豆"))) return QStringLiteral("ing_potato");
    if (name.contains(QStringLiteral("胡萝卜"))) return QStringLiteral("ing_carrot");
    if (name.contains(QStringLiteral("鸡蛋"))) return QStringLiteral("ing_egg");
    if (name.contains(QStringLiteral("青椒"))) return QStringLiteral("ing_green_pepper");
    if (name.contains(QStringLiteral("黄瓜"))) return QStringLiteral("ing_cucumber");
    if (name.contains(QStringLiteral("青菜"))) return QStringLiteral("ing_greens");
    if (name.contains(QStringLiteral("蘑菇"))) return QStringLiteral("ing_mushroom");
    return QStringLiteral("ing_tomato");
}

QPixmap spritePixmap(const QString &slug) {
    return QPixmap(QStringLiteral(":/images/sprites/%1.png").arg(slug));
}

QPixmap dishPixmap(const QString &name) {
    if (name.contains(QStringLiteral("西红柿炒鸡蛋")) || name.contains(QStringLiteral("番茄炒蛋"))) return spritePixmap(QStringLiteral("dish_tomato_egg"));
    if (name.contains(QStringLiteral("番茄土豆炖菜"))) return spritePixmap(QStringLiteral("dish_tomato_potato_stew"));
    if (name.contains(QStringLiteral("蔬菜沙拉"))) return spritePixmap(QStringLiteral("dish_veggie_salad"));
    if (name.contains(QStringLiteral("番茄鸡蛋面"))) return spritePixmap(QStringLiteral("dish_tomato_egg_noodles"));
    if (name.contains(QStringLiteral("青椒土豆丝"))) return spritePixmap(QStringLiteral("dish_pepper_potato_shreds"));
    if (name.contains(QStringLiteral("蘑菇炒蛋"))) return spritePixmap(QStringLiteral("dish_mushroom_egg"));
    return spritePixmap(QStringLiteral("dish_empty_plate"));
}

void drawPixmapFit(QPainter &p, const QPixmap &pix, const QRectF &rect) {
    if (pix.isNull() || pix.width() <= 0 || pix.height() <= 0) return;
    const qreal scale = qMin(rect.width() / pix.width(), rect.height() / pix.height());
    const QSizeF size(pix.width() * scale, pix.height() * scale);
    const QRectF dst(rect.center().x() - size.width() / 2.0,
                     rect.center().y() - size.height() / 2.0,
                     size.width(), size.height());
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawPixmap(dst, pix, QRectF(pix.rect()));
}

void drawIngredientShape(QPainter &p, const QString &name, const QRectF &rect) {
    const QPointF c = rect.center();
    const qreal s = qMin(rect.width(), rect.height()) / 2.0;
    p.setRenderHint(QPainter::Antialiasing);

    if (name.contains(QStringLiteral("西红柿")) || name.contains(QStringLiteral("番茄"))) {
        p.setPen(QPen(QColor(QStringLiteral("#a83428")), qMax(1.5, s * 0.08)));
        p.setBrush(QColor(QStringLiteral("#e6503f")));
        p.drawEllipse(c, s * 0.76, s * 0.72);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 70));
        p.drawEllipse(QPointF(c.x() - s * 0.30, c.y() - s * 0.28), s * 0.20, s * 0.15);
        p.setBrush(QColor(QStringLiteral("#3f9a4a")));
        for (int i = -1; i <= 1; ++i) {
            p.drawEllipse(QRectF(c.x() + i * s * 0.20 - s * 0.12, c.y() - s * 0.72 - s * 0.18, s * 0.24, s * 0.30));
        }
    } else if (name.contains(QStringLiteral("鸡蛋")) || name.contains(QStringLiteral("蛋"))) {
        p.setPen(QPen(QColor(QStringLiteral("#c7b58e")), qMax(1.5, s * 0.08)));
        p.setBrush(QColor(QStringLiteral("#fdf6e3")));
        p.drawEllipse(c, s * 0.60, s * 0.76);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 160));
        p.drawEllipse(QPointF(c.x() - s * 0.20, c.y() - s * 0.30), s * 0.14, s * 0.10);
    } else if (name.contains(QStringLiteral("土豆"))) {
        p.setPen(QPen(QColor(QStringLiteral("#8c6239")), qMax(1.5, s * 0.08)));
        p.setBrush(QColor(QStringLiteral("#c89b62")));
        p.drawEllipse(c, s * 0.72, s * 0.60);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(0, 0, 0, 35));
        p.drawEllipse(QPointF(c.x() - s * 0.20, c.y() + s * 0.15), s * 0.09, s * 0.07);
        p.drawEllipse(QPointF(c.x() + s * 0.25, c.y() - s * 0.20), s * 0.08, s * 0.06);
    } else if (name.contains(QStringLiteral("胡萝卜"))) {
        QPainterPath path;
        path.moveTo(c.x() - s * 0.42, c.y() - s * 0.70);
        path.lineTo(c.x() + s * 0.42, c.y() - s * 0.70);
        path.lineTo(c.x(), c.y() + s * 0.75);
        path.closeSubpath();
        p.setPen(QPen(QColor(QStringLiteral("#c96f1f")), qMax(1.5, s * 0.08)));
        p.setBrush(QColor(QStringLiteral("#ee9b3d")));
        p.drawPath(path);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(QStringLiteral("#4da04f")));
        p.drawEllipse(QRectF(c.x() - s * 0.14, c.y() - s * 0.98, s * 0.28, s * 0.32));
    } else if (name.contains(QStringLiteral("青椒"))) {
        QPainterPath path;
        path.moveTo(c.x(), c.y() + s * 0.72);
        path.quadTo(c.x() + s * 0.55, c.y() + s * 0.20, c.x() + s * 0.45, c.y() - s * 0.25);
        path.quadTo(c.x() + s * 0.22, c.y() - s * 0.50, c.x(), c.y() - s * 0.30);
        path.quadTo(c.x() - s * 0.22, c.y() - s * 0.50, c.x() - s * 0.45, c.y() - s * 0.25);
        path.quadTo(c.x() - s * 0.55, c.y() + s * 0.20, c.x(), c.y() + s * 0.72);
        path.closeSubpath();
        p.setPen(QPen(QColor(QStringLiteral("#2f7433")), qMax(1.5, s * 0.08)));
        p.setBrush(QColor(QStringLiteral("#57a44e")));
        p.drawPath(path);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(QStringLiteral("#3f8f45")));
        p.drawRoundedRect(QRectF(c.x() - s * 0.08, c.y() - s * 0.55, s * 0.16, s * 0.32), s * 0.06, s * 0.06);
    } else if (name.contains(QStringLiteral("黄瓜"))) {
        p.setPen(QPen(QColor(QStringLiteral("#2f7433")), qMax(1.5, s * 0.08)));
        p.setBrush(QColor(QStringLiteral("#5f9e55")));
        p.drawRoundedRect(QRectF(c.x() - s * 0.30, c.y() - s * 0.78, s * 0.60, s * 1.56), s * 0.28, s * 0.28);
        p.setPen(QPen(QColor(255, 255, 255, 90), qMax(1.0, s * 0.06)));
        p.drawLine(QPointF(c.x(), c.y() - s * 0.60), QPointF(c.x(), c.y() + s * 0.60));
    } else if (name.contains(QStringLiteral("洋葱"))) {
        p.setPen(QPen(QColor(QStringLiteral("#8d6aa8")), qMax(1.5, s * 0.08)));
        p.setBrush(QColor(QStringLiteral("#c6a5d8")));
        p.drawEllipse(c, s * 0.70, s * 0.60);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(QStringLiteral("#9c7bb8")));
        p.drawEllipse(QPointF(c.x(), c.y() - s * 0.48), s * 0.10, s * 0.20);
    } else if (name.contains(QStringLiteral("青菜"))) {
        p.setPen(QPen(QColor(QStringLiteral("#2f7433")), qMax(1.5, s * 0.08)));
        p.setBrush(QColor(QStringLiteral("#69b65b")));
        p.drawEllipse(QRectF(c.x() - s * 0.65, c.y() - s * 0.45, s * 0.58, s * 0.78));
        p.drawEllipse(QRectF(c.x() - s * 0.10, c.y() - s * 0.70, s * 0.60, s * 0.80));
        p.drawEllipse(QRectF(c.x() + s * 0.10, c.y() - s * 0.38, s * 0.52, s * 0.72));
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(QStringLiteral("#d9ead9")));
        p.drawRoundedRect(QRectF(c.x() - s * 0.16, c.y() - s * 0.20, s * 0.32, s * 0.48), s * 0.08, s * 0.08);
    } else if (name.contains(QStringLiteral("蘑菇"))) {
        p.setPen(QPen(QColor(QStringLiteral("#8c5a3b")), qMax(1.5, s * 0.08)));
        p.setBrush(QColor(QStringLiteral("#e8e2d8")));
        p.drawRoundedRect(QRectF(c.x() - s * 0.20, c.y(), s * 0.40, s * 0.60), s * 0.12, s * 0.12);
        QPainterPath cap;
        cap.moveTo(c.x() - s * 0.70, c.y() + s * 0.05);
        cap.quadTo(c.x(), c.y() - s * 0.85, c.x() + s * 0.70, c.y() + s * 0.05);
        cap.closeSubpath();
        p.setBrush(QColor(QStringLiteral("#b97952")));
        p.drawPath(cap);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 80));
        p.drawEllipse(QPointF(c.x() - s * 0.25, c.y() - s * 0.35), s * 0.12, s * 0.10);
    } else {
        p.setPen(QPen(QColor(QStringLiteral("#6d4a33")), qMax(1.5, s * 0.08)));
        p.setBrush(QColor(QStringLiteral("#b98a68")));
        p.drawEllipse(c, s * 0.66, s * 0.66);
    }
}

void drawIngredient(QPainter &p, const QString &name, const QRectF &rect) {
    const QRectF shapeRect(rect.x(), rect.y(), rect.width(), rect.height() * 0.72);
    const QRectF labelRect(rect.x(), rect.y() + rect.height() * 0.66, rect.width(), rect.height() * 0.34);
    const QPixmap pix = spritePixmap(ingredientSlug(name));
    if (!pix.isNull()) drawPixmapFit(p, pix, shapeRect);
    else drawIngredientShape(p, name, shapeRect);
    p.setPen(QColor(QStringLiteral("#4e3b2e")));
    QFont f = p.font();
    f.setPixelSize(qMax(10, int(labelRect.height() * 0.40)));
    f.setBold(true);
    p.setFont(f);
    p.drawText(labelRect, Qt::AlignHCenter | Qt::AlignVCenter, name);
}

void drawChoppedPieces(QPainter &p, const QString &name, const QRectF &rect) {
    const int pieces = 5;
    const qreal piece = qMin(rect.height() * 0.30, rect.width() / (pieces + 1.0));
    const qreal total = pieces * (piece + 3.0) - 3.0;
    p.setPen(Qt::NoPen);
    p.setBrush(ingredientColor(name));
    for (int i = 0; i < pieces; ++i) {
        const qreal x = rect.center().x() - total / 2.0 + i * (piece + 3.0);
        p.drawRoundedRect(QRectF(x, rect.center().y() - piece / 2.0, piece, piece), 4, 4);
    }
}

void drawBeatenEgg(QPainter &p, const QRectF &rect) {
    p.setPen(QPen(QColor(QStringLiteral("#8a6a4b")), 2));
    p.setBrush(QColor(QStringLiteral("#f7f3ea")));
    p.drawEllipse(rect);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(QStringLiteral("#f3d58a")));
    p.drawEllipse(rect.adjusted(rect.width() * 0.12, rect.height() * 0.12,
                                -rect.width() * 0.12, -rect.height() * 0.12));
    p.setPen(QPen(QColor(QStringLiteral("#e8a33d")), 2));
    p.drawArc(rect.adjusted(rect.width() * 0.20, rect.height() * 0.20,
                            -rect.width() * 0.20, -rect.height() * 0.20), 30 * 16, 130 * 16);
}

void drawStar(QPainter &p, const QPointF &c, qreal outer) {
    QPolygonF poly;
    const qreal inner = outer * 0.45;
    const double pi = 3.14159265358979323846;
    for (int i = 0; i < 10; ++i) {
        const qreal r = (i % 2 == 0) ? outer : inner;
        const double a = -pi / 2.0 + i * pi / 5.0;
        poly << QPointF(c.x() + r * qCos(a), c.y() + r * qSin(a));
    }
    p.setPen(QPen(QColor(QStringLiteral("#d99b2b")), 2));
    p.setBrush(QColor(QStringLiteral("#f2c14e")));
    p.drawPolygon(poly);
}

void drawHintBubble(QPainter &p, const QString &text, const QRectF &area) {
    QFont f = p.font();
    f.setPixelSize(16);
    f.setBold(true);
    p.setFont(f);
    const QFontMetrics fm(f);
    const QRect textRect = fm.boundingRect(QRect(0, 0, 2000, 2000), Qt::AlignCenter, text);
    const qreal pad = 18.0;
    const QRectF bubble(area.center().x() - textRect.width() / 2.0 - pad,
                        area.center().y() - textRect.height() / 2.0 - 10.0,
                        textRect.width() + pad * 2.0,
                        textRect.height() + 20.0);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(255, 250, 240, 228));
    p.drawRoundedRect(bubble, 18, 18);
    p.setPen(QColor(QStringLiteral("#5b4329")));
    p.drawText(bubble, Qt::AlignCenter, text);
}

} // namespace

struct CookPrompt {
    double triggerAt = 0.0;
    bool triggered = false;
    bool resolved = false;
    bool hit = false;
    double activeLeft = 0.0;
    QPointF pos;
    QString label;
    QString tool;
};

class KitchenScene : public QWidget {
public:
    explicit KitchenScene(QWidget *parent = nullptr) : QWidget(parent) {
        setMouseTracking(true);
        m_timer = new QTimer(this);
        m_timer->setInterval(16);
        connect(m_timer, &QTimer::timeout, this, &KitchenScene::tick);
    }

    std::function<void(int)> onScoreChanged;
    std::function<void(int)> onTimeLeftChanged;
    std::function<void(bool)> onPlateReadyChanged;
    std::function<void(int, bool)> onOrderFinished;
    std::function<void(const QStringList &)> onPlacedChanged;
    std::function<void(const QString &, const QString &)> onStepChanged;

    void pause() {
        m_timer->stop();
    }

    void resume() {
        if (m_phase != Phase::Done && m_phase != Phase::Failed) m_timer->start();
    }

    void setRecipe(const GameRecipe &recipe) {
        m_recipe = recipe;
        m_phase = Phase::Select;
        if (onStepChanged) {
            onStepChanged(recipe.steps.isEmpty() ? QStringLiteral("准备食材") : QStringLiteral("① ") + recipe.steps.first(),
                          QStringLiteral("icon_step_chop"));
        }
        m_trayNames.clear();
        m_trayEmoji.clear();
        const QStringList combined = recipe.ingredients + recipe.distractors;
        const QStringList combinedEmoji = recipe.ingredientEmoji + recipe.distractorEmoji;
        const int order[6] = {0, 3, 1, 4, 2, 5};
        for (int slot = 0; slot < 6; ++slot) {
            m_trayNames.append(combined.at(order[slot]));
            m_trayEmoji.append(combinedEmoji.at(order[slot]));
        }
        m_neededTray.clear();
        m_neededTray.insert(0);
        m_neededTray.insert(2);
        m_neededTray.insert(4);
        m_placed.clear();
        if (onPlacedChanged) onPlacedChanged(QStringList());
        m_globalLeft = 75.0;
        m_score = 100;
        m_cutIndex = 0;
        m_ringPhase = 1.0;
        m_chopped = false;
        m_chopAnim = 0.0;
        m_cookProgress = 0.0;
        m_lidOpen = 0.15;
        m_steamPhase = 0.0;
        m_transferLeft = 0.0;
        m_stirAnim = 0.0;
        m_saltAnim = 0.0;
        m_stirring = false;
        m_salting = false;
        m_pourAnim = 0.0;
        m_pouring = false;
        m_cookHasFire = true;
        m_shake = 0.0;
        m_discarded = false;
        m_dragTray = -1;
        m_lastTimeShown = -1;
        if (onScoreChanged) onScoreChanged(m_score);
        if (onTimeLeftChanged) onTimeLeftChanged(int(m_globalLeft));
        if (onPlateReadyChanged) onPlateReadyChanged(false);
        if (isVisible()) m_timer->start();
        update();
    }

    void discardOrder() {
        if (m_phase == Phase::Done || m_phase == Phase::Failed) return;
        m_timer->stop();
        m_phase = Phase::Failed;
        m_discarded = true;
        if (onPlateReadyChanged) onPlateReadyChanged(false);
        if (onOrderFinished) onOrderFinished(m_score, false);
        update();
    }

    void plateOrder() {
        if (m_phase != Phase::Cook) return;
        m_phase = Phase::Plate;
        m_plateLeft = 0.9;
    }

protected:
    void paintEvent(QPaintEvent *) override {
        computeLayout();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const QPixmap bg(QStringLiteral(":/images/kitchen_bg.png"));
        if (!bg.isNull()) {
            p.drawPixmap(rect(), bg);
        } else {
            QLinearGradient fallback(0, 0, 0, height());
            fallback.setColorAt(0, QColor(QStringLiteral("#f9f0dc")));
            fallback.setColorAt(1, QColor(QStringLiteral("#e8c9a0")));
            p.fillRect(rect(), fallback);
        }

        const double shakeX = m_shake > 0 ? (QRandomGenerator::global()->bounded(7.0) - 3.5) : 0.0;
        p.translate(shakeX, 0);

        if (m_phase == Phase::Select || m_phase == Phase::Cut || m_phase == Phase::Transfer) drawBoard(p);
        if (m_phase == Phase::Cook || m_phase == Phase::Plate || m_phase == Phase::Failed) drawStove(p);

        if (m_phase == Phase::Select) drawSelect(p);
        else if (m_phase == Phase::Cut) drawCut(p);
        else if (m_phase == Phase::Transfer) drawTransfer(p);
        else if (m_phase == Phase::Cook) drawCook(p);
        else if (m_phase == Phase::Plate) drawPlate(p);
        else if (m_phase == Phase::Failed) drawFailed(p);

        if (m_phase == Phase::Select) drawTray(p);

        if (m_dragTray >= 0 && m_dragTray < m_trayNames.size()) {
            drawIngredient(p, m_trayNames.at(m_dragTray), QRectF(m_dragPos.x() - 34, m_dragPos.y() - 34, 68, 68));
        }
    }

    void mousePressEvent(QMouseEvent *event) override {
        const QPointF pos = event->position();
        if (m_phase == Phase::Select) {
            computeLayout();
            for (int i = 0; i < m_trayRects.size(); ++i) {
                if (m_trayRects.at(i).contains(pos)) {
                    m_dragTray = i;
                    m_dragPos = pos;
                    break;
                }
            }
        } else if (m_phase == Phase::Cut) {
            handleCutClick();
        } else if (m_phase == Phase::Cook) {
            handleCookClick(pos);
        }
    }

    void mouseMoveEvent(QMouseEvent *event) override {
        if (m_dragTray >= 0) m_dragPos = event->position();
    }

    void mouseReleaseEvent(QMouseEvent *event) override {
        if (m_dragTray < 0) return;
        computeLayout();
        if (m_boardRect.contains(event->position())) {
            placeIngredient(m_dragTray);
        }
        m_dragTray = -1;
    }

private:
    enum class Phase { Select, Cut, Transfer, Cook, Plate, Done, Failed };

    void computeLayout() {
        const qreal w = width();
        const qreal h = height();
        m_tableRect = QRectF(0, h * 0.16, w, h * 0.84);
        m_boardRect = QRectF(w * 0.34 - 110, h * 0.60 - 65, 220, 130);
        m_stoveRect = QRectF(w * 0.68 - 105, h * 0.60 - 85, 210, 170);
        m_spoonPos = QPointF(w * 0.18, h * 0.78);
        m_saltPos = QPointF(w * 0.84, h * 0.78);
        m_liquidPos = QPointF(w * 0.50, h * 0.80);
        m_spoonRect = QRectF(m_spoonPos.x() - 34, m_spoonPos.y() - 34, 68, 68);
        m_saltRect = QRectF(m_saltPos.x() - 34, m_saltPos.y() - 34, 68, 68);
        m_liquidRect = QRectF(m_liquidPos.x() - 34, m_liquidPos.y() - 34, 68, 68);
        m_trayRects.clear();
        const qreal chipW = (w - 60) / 6.0;
        for (int i = 0; i < 6; ++i) {
            m_trayRects.append(QRectF(20 + i * chipW + 4, h - 92, chipW - 8, 72));
        }
        m_ringMax = qMin(w, h) * 0.30;
        m_ringMin = 14.0;
        m_ringTarget = m_ringMax * 0.42;
    }

    void placeIngredient(int trayIndex) {
        if (m_neededTray.contains(trayIndex) && !m_placed.contains(trayIndex)) {
            m_placed.insert(trayIndex);
            QStringList placedNames;
            for (int tray : m_neededTray) if (m_placed.contains(tray)) placedNames << m_trayNames.at(tray);
            if (onPlacedChanged) onPlacedChanged(placedNames);
            if (m_placed.size() == 3) startCut();
        } else {
            m_score = qMax(0, m_score - 10);
            if (onScoreChanged) onScoreChanged(m_score);
            m_shake = 0.35;
        }
    }

    void startCut() {
        m_phase = Phase::Cut;
        m_cutIndex = 0;
        m_ringPhase = 1.0;
        m_chopped = false;
        m_chopAnim = 0.0;
    }

    void startCook() {
        m_phase = Phase::Cook;
        m_fireLeft = 20.0;
        m_cookProgress = 0.0;
        m_lidOpen = 0.15;
        m_steamPhase = 0.0;
        m_prompts.clear();
        m_cookHasFire = (m_recipe.cookMode != QStringLiteral("mix"));
        if (m_recipe.cookMode == QStringLiteral("fry")) {
            m_liquidSlug = QStringLiteral("tool_oil");
            m_prompts.append({15.0, false, false, false, 0.0, QPointF(), QStringLiteral("倒油"), QStringLiteral("liquid")});
            m_prompts.append({10.0, false, false, false, 0.0, QPointF(), QStringLiteral("翻炒"), QStringLiteral("spoon")});
            m_prompts.append({5.0, false, false, false, 0.0, QPointF(), QStringLiteral("加盐"), QStringLiteral("salt")});
        } else if (m_recipe.cookMode == QStringLiteral("boil")) {
            m_liquidSlug = QStringLiteral("tool_water");
            m_prompts.append({15.0, false, false, false, 0.0, QPointF(), QStringLiteral("加水"), QStringLiteral("liquid")});
            m_prompts.append({10.0, false, false, false, 0.0, QPointF(), QStringLiteral("搅拌"), QStringLiteral("spoon")});
            m_prompts.append({5.0, false, false, false, 0.0, QPointF(), QStringLiteral("加盐"), QStringLiteral("salt")});
        } else {
            m_liquidSlug = QStringLiteral("tool_vinegar");
            m_prompts.append({12.0, false, false, false, 0.0, QPointF(), QStringLiteral("淋油醋"), QStringLiteral("liquid")});
            m_prompts.append({6.0, false, false, false, 0.0, QPointF(), QStringLiteral("拌匀"), QStringLiteral("spoon")});
        }
        if (onStepChanged) {
            QString summary;
            if (m_recipe.cookMode == QStringLiteral("fry")) summary = QStringLiteral("② 倒油 → 翻炒 → 加盐");
            else if (m_recipe.cookMode == QStringLiteral("boil")) summary = QStringLiteral("② 加水 → 搅拌 → 加盐");
            else summary = QStringLiteral("② 淋油醋 → 拌匀");
            QString iconSlug = QStringLiteral("icon_step_stirfry");
            if (m_recipe.cookMode == QStringLiteral("boil")) iconSlug = QStringLiteral("icon_step_boil");
            else if (m_recipe.cookMode == QStringLiteral("mix")) iconSlug = QStringLiteral("icon_step_mix");
            onStepChanged(summary, iconSlug);
        }
    }

    void startTransfer() {
        m_phase = Phase::Transfer;
        m_transferLeft = 0.8;
    }

    double ringRadiusNow() const {
        return m_ringMin + (m_ringMax - m_ringMin) * m_ringPhase;
    }

    void handleCutClick() {
        const double radius = ringRadiusNow();
        const double distance = qAbs(radius - m_ringTarget);
        if (distance <= m_ringMax * 0.20) {
            m_chopped = true;
            m_chopAnim = 1.0;
            m_cutIndex += 1;
            m_ringPhase = 1.0;
            if (m_cutIndex >= 3) startTransfer();
        } else {
            m_score = qMax(0, m_score - 5);
            if (onScoreChanged) onScoreChanged(m_score);
            m_ringPhase = 1.0;
        }
    }

    void handleCookClick(const QPointF &pos) {
        for (CookPrompt &pr : m_prompts) {
            if (pr.triggered && !pr.resolved && pr.activeLeft > 0) {
                const QRectF *hit = nullptr;
                if (pr.tool == QStringLiteral("spoon")) hit = &m_spoonRect;
                else if (pr.tool == QStringLiteral("salt")) hit = &m_saltRect;
                else hit = &m_liquidRect;
                if (hit->contains(pos)) {
                    pr.hit = true;
                    pr.resolved = true;
                    if (pr.tool == QStringLiteral("spoon")) {
                        m_stirring = true;
                        m_stirAnim = 0.0;
                    } else if (pr.tool == QStringLiteral("salt")) {
                        m_salting = true;
                        m_saltAnim = 0.0;
                    } else {
                        m_pouring = true;
                        m_pourAnim = 0.0;
                    }
                }
            }
        }
    }

    void tick() {
        const double dt = 1.0 / 60.0;
        if (m_phase == Phase::Select || m_phase == Phase::Cut || m_phase == Phase::Cook) {
            m_globalLeft -= dt;
            if (m_globalLeft <= 0) {
                m_globalLeft = 0;
                finish(false);
                return;
            }
            const int seconds = int(m_globalLeft);
            if (seconds != m_lastTimeShown) {
                m_lastTimeShown = seconds;
                if (onTimeLeftChanged) onTimeLeftChanged(seconds);
            }
        }
        if (m_shake > 0) m_shake -= dt;

        if (m_phase == Phase::Cut) {
            if (m_chopAnim > 0) m_chopAnim = qMax(0.0, m_chopAnim - dt * 2.5);
            m_ringPhase -= dt / 1.6;
            if (m_ringPhase <= 0) {
                m_score = qMax(0, m_score - 5);
                if (onScoreChanged) onScoreChanged(m_score);
                m_ringPhase = 1.0;
            }
        } else if (m_phase == Phase::Transfer) {
            m_transferLeft -= dt;
            if (m_transferLeft <= 0) startCook();
        } else if (m_phase == Phase::Cook) {
            m_fireLeft -= dt;
            if (m_cookHasFire && m_fireLeft <= 0) {
                m_fireLeft = 0;
                finish(false);
                return;
            }
            m_cookProgress = m_cookHasFire ? qBound(0.0, 1.0 - m_fireLeft / 20.0, 1.0) : 0.0;
            double lidTarget = 0.15 + 0.75 * m_cookProgress;
            for (const CookPrompt &pr : m_prompts) if (pr.triggered && !pr.resolved) lidTarget = qMax(lidTarget, 1.0);
            if (m_salting) lidTarget = 1.0;
            m_lidOpen += (lidTarget - m_lidOpen) * qMin(1.0, dt * 3.0);
            m_steamPhase += dt;
            if (m_stirring) {
                m_stirAnim += dt / 1.2;
                if (m_stirAnim >= 1.0) {
                    m_stirAnim = 1.0;
                    m_stirring = false;
                }
            }
            if (m_salting) {
                m_saltAnim += dt / 1.2;
                if (m_saltAnim >= 1.0) {
                    m_saltAnim = 1.0;
                    m_salting = false;
                }
            }
            if (m_pouring) {
                m_pourAnim += dt / 1.2;
                if (m_pourAnim >= 1.0) {
                    m_pourAnim = 1.0;
                    m_pouring = false;
                }
            }
            bool allResolved = true;
            for (CookPrompt &pr : m_prompts) {
                if (!pr.triggered && m_fireLeft <= pr.triggerAt) {
                    pr.triggered = true;
                    pr.activeLeft = 2.0;
                    pr.pos = QPointF(90 + QRandomGenerator::global()->bounded(qMax(1, int(width()) - 180)),
                                     70 + QRandomGenerator::global()->bounded(qMax(1, int(height()) - 150)));
                } else if (pr.triggered && !pr.resolved) {
                    pr.activeLeft -= dt;
                    if (pr.activeLeft <= 0) {
                        pr.resolved = true;
                        if (!pr.hit) {
                            m_score = qMax(0, m_score - 10);
                            if (onScoreChanged) onScoreChanged(m_score);
                        }
                    }
                }
                if (!pr.resolved) allResolved = false;
            }
            if (allResolved && onPlateReadyChanged) onPlateReadyChanged(true);
        } else if (m_phase == Phase::Plate) {
            m_plateLeft -= dt;
            if (m_plateLeft <= 0) finish(true);
        }
        update();
    }

    void finish(bool success) {
        if (m_phase == Phase::Done || m_phase == Phase::Failed) return;
        m_timer->stop();
        m_phase = success ? Phase::Done : Phase::Failed;
        if (onPlateReadyChanged) onPlateReadyChanged(false);
        if (onOrderFinished) onOrderFinished(m_score, success);
        update();
    }

    void drawBoard(QPainter &p) {
        p.save();

        // Give the empty work surface a softer, finished look instead of a flat
        // blank block, while keeping the same geometry used by drag/drop logic.
        p.setPen(QPen(QColor(QStringLiteral("#70452f")), 3));
        QLinearGradient outer(m_boardRect.topLeft(), m_boardRect.bottomLeft());
        outer.setColorAt(0.0, QColor(QStringLiteral("#e2b47d")));
        outer.setColorAt(0.55, QColor(QStringLiteral("#c9925e")));
        outer.setColorAt(1.0, QColor(QStringLiteral("#b77c4d")));
        p.setBrush(outer);
        p.drawRoundedRect(m_boardRect, 18, 18);

        const QRectF surface = m_boardRect.adjusted(9, 9, -9, -9);
        p.setPen(QPen(QColor(255, 244, 219, 190), 1.5));
        QLinearGradient inner(surface.topLeft(), surface.bottomLeft());
        inner.setColorAt(0.0, QColor(QStringLiteral("#d7a16d")));
        inner.setColorAt(1.0, QColor(QStringLiteral("#c58b59")));
        p.setBrush(inner);
        p.drawRoundedRect(surface, 12, 12);

        p.setClipRect(surface.adjusted(5, 5, -5, -5));
        p.setPen(QPen(QColor(111, 65, 39, 34), 1));
        for (int i = 0; i < 5; ++i) {
            const qreal y = surface.top() + 16 + i * 20;
            QPainterPath grain;
            grain.moveTo(surface.left() + 12, y);
            grain.cubicTo(surface.left() + 54, y - 8, surface.right() - 54, y + 8, surface.right() - 12, y);
            p.drawPath(grain);
        }
        p.setClipping(false);

        p.setPen(Qt::NoPen);
        p.setBrush(QColor(QStringLiteral("#f1d28b")));
        p.drawEllipse(QPointF(m_boardRect.left() + 22, m_boardRect.top() + 22), 5, 5);
        p.setBrush(QColor(104, 64, 39, 90));
        p.drawEllipse(QPointF(m_boardRect.left() + 22, m_boardRect.top() + 23), 2, 2);

        if (m_phase == Phase::Select && m_placed.isEmpty()) {
            p.setPen(QColor(255, 245, 224, 205));
            QFont labelFont = p.font();
            labelFont.setPointSize(10);
            labelFont.setBold(true);
            p.setFont(labelFont);
            p.drawText(surface.adjusted(0, 38, 0, -8), Qt::AlignCenter,
                       QStringLiteral("砧板 · 食材放这里"));
        }

        p.restore();
    }

    void drawStove(QPainter &p) {
        if (m_recipe.cookMode == QStringLiteral("mix")) return;
        const QPointF burner(m_stoveRect.center().x(), m_stoveRect.bottom() - 20);
        p.setPen(QPen(QColor(QStringLiteral("#4a3a30")), 3));
        p.setBrush(QColor(QStringLiteral("#332a23")));
        p.drawEllipse(burner, 48, 18);
        if (m_phase == Phase::Cook && m_fireLeft > 0) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(QStringLiteral("#e88943")));
            p.drawEllipse(burner, 34, 12);
            p.setBrush(QColor(QStringLiteral("#f4c05a")));
            p.drawEllipse(burner, 20, 7);
        }
        if (m_phase == Phase::Cook) {
            p.setBrush(QColor(QStringLiteral("#c65f42")));
            p.drawEllipse(burner.x() - 12, burner.y() - 14, 10, 8);
            p.drawEllipse(burner.x() + 12, burner.y() - 16, 8, 7);
        }
    }

    void drawSelect(QPainter &p) {
        drawHintBubble(p, QStringLiteral("把订单需要的 3 种食材拖到砧板上"), QRectF(width() * 0.20, 10, width() * 0.60, 44));

        int index = 0;
        for (int tray : m_neededTray) {
            if (m_placed.contains(tray)) {
                const QRectF cell(m_boardRect.x() + 28 + index * 58, m_boardRect.y() + 22, 48, 48);
                drawIngredient(p, m_trayNames.at(tray), cell);
                ++index;
            }
        }
    }

    void drawCut(QPainter &p) {
        const QPointF center = m_boardRect.center();
        const int current = m_cutIndex < 3 ? m_cutIndex : 2;
        const QString currentName = m_recipe.ingredients.at(current);
        const bool currentIsEgg = isEgg(currentName);

        int side = 0;
        for (int i = 0; i < 3; ++i) {
            if (i == current) continue;
            const QRectF cell(m_boardRect.x() + 14 + side * 52, m_boardRect.y() + 8, 42, 42);
            if (i < current) {
                if (isEgg(m_recipe.ingredients.at(i))) drawBeatenEgg(p, cell);
                else drawChoppedPieces(p, m_recipe.ingredients.at(i), cell);
            } else {
                drawIngredient(p, m_recipe.ingredients.at(i), cell);
            }
            ++side;
        }

        const QRectF currentCell(center.x() - 46, center.y() - 46, 92, 92);
        if (m_chopped) {
            if (currentIsEgg) drawBeatenEgg(p, currentCell);
            else drawChoppedPieces(p, currentName, currentCell);
        } else if (currentIsEgg) {
            p.setPen(QPen(QColor(QStringLiteral("#8a6a4b")), 2));
            p.setBrush(QColor(QStringLiteral("#f7f3ea")));
            p.drawEllipse(currentCell);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(QStringLiteral("#f3d58a")));
            p.drawEllipse(currentCell.adjusted(currentCell.width() * 0.22, currentCell.height() * 0.22,
                                               -currentCell.width() * 0.22, -currentCell.height() * 0.22));
        } else {
            drawIngredient(p, currentName, currentCell);
        }

        const double chopOffset = qSin(m_chopAnim * 3.141592653589793) * 24.0;
        if (!currentIsEgg) {
            const qreal kx = m_boardRect.right() - 4;
            const qreal ky = m_boardRect.top() - 18 + chopOffset;
            QPainterPath blade;
            blade.moveTo(kx - 4, ky + 12);
            blade.lineTo(kx + 10, ky + 30);
            blade.lineTo(kx - 2, ky + 68);
            blade.lineTo(kx - 18, ky + 30);
            blade.closeSubpath();
            p.setPen(QPen(QColor(QStringLiteral("#8f8f8f")), 2));
            p.setBrush(QColor(QStringLiteral("#dcdcdc")));
            p.drawPath(blade);
            p.setPen(QPen(QColor(QStringLiteral("#6d4a33")), 2));
            p.setBrush(QColor(QStringLiteral("#8a5a44")));
            p.drawRoundedRect(QRectF(kx - 8, ky - 12, 16, 26), 5, 5);
        } else {
            const QPixmap whisk = spritePixmap(QStringLiteral("tool_whisk"));
            if (!whisk.isNull()) {
                drawPixmapFit(p, whisk, QRectF(center.x() + 8, center.y() - 54, 52, 52));
            } else {
                p.setPen(QPen(QColor(QStringLiteral("#8a6a4b")), 3));
                p.drawLine(QPointF(center.x() + 42, center.y() - 50), QPointF(center.x() + 24, center.y() - 10));
                p.setBrush(QColor(QStringLiteral("#c9c9c9")));
                p.drawEllipse(QPointF(center.x() + 22, center.y() - 8), 10, 12);
            }
        }

        const double radius = ringRadiusNow();
        p.setPen(QPen(QColor(80, 160, 120, 120), 5));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(center, m_ringTarget, m_ringTarget);
        p.setPen(QPen(QColor(QStringLiteral("#d94f3d")), 4));
        p.drawEllipse(center, radius, radius);

        const QString verb = currentIsEgg ? QStringLiteral("搅拌") : QStringLiteral("切");
        drawHintBubble(p, QStringLiteral("缩圈贴近目标环时点击：%1第 %2 / 3 样").arg(verb).arg(current + 1),
                       QRectF(width() * 0.18, height() - 68, width() * 0.64, 46));
    }

    void drawPot(QPainter &p, qreal lidOpen, const QColor &contents, bool hasContents) {
        const QPointF c = m_stoveRect.center();
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(QStringLiteral("#3a4a52")));
        p.drawRoundedRect(QRectF(c.x() - 58, c.y() - 30, 116, 78), 14, 14);
        p.setBrush(QColor(QStringLiteral("#2f3d43")));
        p.drawRoundedRect(QRectF(c.x() - 68, c.y() - 4, 12, 30), 5, 5);
        p.drawRoundedRect(QRectF(c.x() + 56, c.y() - 4, 12, 30), 5, 5);
        p.setBrush(QColor(QStringLiteral("#506069")));
        p.drawEllipse(c, 52, 15);
        if (hasContents) {
            p.setBrush(contents);
            p.drawEllipse(QRectF(c.x() - 42, c.y() - 36, 84, 20));
        }
        const qreal lidY = c.y() - 32 - lidOpen * 38.0;
        p.setBrush(QColor(QStringLiteral("#687980")));
        p.drawEllipse(QRectF(c.x() - 54, lidY, 108, 22));
        p.setBrush(QColor(QStringLiteral("#46565c")));
        p.drawEllipse(QPointF(c.x(), lidY + 4), 12, 6);
    }

    void drawTransfer(QPainter &p) {
        const QPointF c = m_stoveRect.center();
        if (m_recipe.cookMode == QStringLiteral("fry")) {
            const QPixmap pan = spritePixmap(QStringLiteral("tool_pan"));
            if (!pan.isNull()) {
                drawPixmapFit(p, pan, QRectF(c.x() - 60, c.y() - 48, 120, 98));
            } else {
                p.setPen(QPen(QColor(QStringLiteral("#3a4a52")), 3));
                p.setBrush(QColor(QStringLiteral("#4a5a62")));
                p.drawEllipse(c, 58, 40);
            }
        } else if (m_recipe.cookMode == QStringLiteral("mix")) {
            const QPixmap bowl = spritePixmap(QStringLiteral("tool_bowl"));
            if (!bowl.isNull()) {
                drawPixmapFit(p, bowl, QRectF(c.x() - 58, c.y() - 44, 116, 92));
            } else {
                p.setPen(QPen(QColor(QStringLiteral("#8a6a4b")), 3));
                p.setBrush(QColor(QStringLiteral("#f7f3ea")));
                p.drawEllipse(c, 58, 40);
            }
        } else {
            drawPot(p, 0.9, QColor(Qt::transparent), false);
        }
        const double t = qBound(0.0, 1.0 - m_transferLeft / 0.8, 1.0);
        const QPointF from = m_boardRect.center();
        const QPointF to(m_stoveRect.center().x(), m_stoveRect.center().y() - 22);
        for (int i = 0; i < 3; ++i) {
            const double k = qBound(0.0, (t - i * 0.08) / (1.0 - i * 0.08), 1.0);
            QPointF pos = from + (to - from) * k;
            pos.setY(pos.y() - qSin(k * 3.141592653589793) * 60.0);
            drawIngredient(p, m_recipe.ingredients.at(i), QRectF(pos.x() - 17, pos.y() - 17, 34, 34));
        }
    }

    void drawSpoonTool(QPainter &p, const QPointF &c, qreal size, qreal angle) {
        const QPixmap pix = spritePixmap(QStringLiteral("tool_spoon"));
        if (!pix.isNull()) {
            p.save();
            p.translate(c);
            p.rotate(angle);
            drawPixmapFit(p, pix, QRectF(-size / 2.0, -size / 2.0, size, size));
            p.restore();
            return;
        }
        p.save();
        p.translate(c);
        p.rotate(angle);
        p.setPen(QPen(QColor(QStringLiteral("#8c5a3b")), 2));
        p.setBrush(QColor(QStringLiteral("#c8905b")));
        p.drawRoundedRect(QRectF(-size * 0.07, -size * 0.42, size * 0.14, size * 0.95), size * 0.07, size * 0.07);
        p.setBrush(QColor(QStringLiteral("#a97445")));
        p.drawEllipse(QPointF(0, -size * 0.55), size * 0.24, size * 0.32);
        p.restore();
    }

    void drawSaltTool(QPainter &p, const QPointF &c, qreal size) {
        const QPixmap pix = spritePixmap(QStringLiteral("tool_salt"));
        if (!pix.isNull()) {
            drawPixmapFit(p, pix, QRectF(c.x() - size / 2.0, c.y() - size / 2.0, size, size));
            return;
        }
        p.setPen(QPen(QColor(QStringLiteral("#8a6a4b")), 2));
        p.setBrush(QColor(QStringLiteral("#f7f3ea")));
        p.drawRoundedRect(QRectF(c.x() - size * 0.26, c.y() - size * 0.24, size * 0.52, size * 0.68), size * 0.10, size * 0.10);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(QStringLiteral("#8a6a4b")));
        p.drawRoundedRect(QRectF(c.x() - size * 0.18, c.y() - size * 0.32, size * 0.36, size * 0.14), size * 0.05, size * 0.05);
    }

    void drawLiquidTool(QPainter &p, const QPointF &c, qreal size) {
        const QPixmap pix = spritePixmap(m_liquidSlug);
        if (!pix.isNull()) {
            drawPixmapFit(p, pix, QRectF(c.x() - size / 2.0, c.y() - size / 2.0, size, size));
            return;
        }
        p.setPen(QPen(QColor(QStringLiteral("#8a6a4b")), 2));
        p.setBrush(QColor(QStringLiteral("#f7f3ea")));
        p.drawRoundedRect(QRectF(c.x() - size * 0.22, c.y() - size * 0.28, size * 0.44, size * 0.76), size * 0.08, size * 0.08);
    }

    void drawCookVessel(QPainter &p, const QColor &contentColor) {
        const QPointF c = m_stoveRect.center();
        if (m_recipe.cookMode == QStringLiteral("mix")) {
            const QPixmap bowl = spritePixmap(QStringLiteral("tool_bowl"));
            if (!bowl.isNull()) {
                drawPixmapFit(p, bowl, QRectF(c.x() - 58, c.y() - 44, 116, 92));
            } else {
                p.setPen(QPen(QColor(QStringLiteral("#8a6a4b")), 3));
                p.setBrush(QColor(QStringLiteral("#f7f3ea")));
                p.drawEllipse(c, 58, 40);
            }
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(QStringLiteral("#7fae5b")));
            p.drawEllipse(QRectF(c.x() - 42, c.y() - 20, 84, 30));
            return;
        }
        if (m_recipe.cookMode == QStringLiteral("fry")) {
            const QPixmap pan = spritePixmap(QStringLiteral("tool_pan"));
            if (!pan.isNull()) {
                drawPixmapFit(p, pan, QRectF(c.x() - 60, c.y() - 48, 120, 98));
            } else {
                p.setPen(QPen(QColor(QStringLiteral("#3a4a52")), 3));
                p.setBrush(QColor(QStringLiteral("#4a5a62")));
                p.drawEllipse(c, 58, 40);
                p.setBrush(QColor(QStringLiteral("#3a4a52")));
                p.drawRect(QRectF(c.x() + 44, c.y() - 20, 34, 10));
            }
            p.setPen(Qt::NoPen);
            p.setBrush(contentColor);
            p.drawEllipse(QRectF(c.x() - 46, c.y() - 24, 92, 28));
            return;
        }
        drawPot(p, m_lidOpen, contentColor, true);
    }

    void drawCook(QPainter &p) {
        const QPointF c = m_stoveRect.center();

        const auto mix = [](const QColor &a, const QColor &b, double k) {
            return QColor(int(a.red() + (b.red() - a.red()) * k),
                          int(a.green() + (b.green() - a.green()) * k),
                          int(a.blue() + (b.blue() - a.blue()) * k));
        };
        const QColor raw(QStringLiteral("#e58a72"));
        const QColor mid(QStringLiteral("#e8a33d"));
        const QColor done(QStringLiteral("#d99b4a"));
        QColor contentColor = m_cookProgress < 0.5 ? mix(raw, mid, m_cookProgress / 0.5) : mix(mid, done, (m_cookProgress - 0.5) / 0.5);
        drawCookVessel(p, contentColor);
        const qreal lidY = c.y() - 32 - m_lidOpen * 38.0;

        if (m_recipe.cookMode == QStringLiteral("boil") && m_cookProgress > 0.05) {
            p.setPen(Qt::NoPen);
            for (int i = 0; i < 4; ++i) {
                double t = m_steamPhase * 0.7 + i * 0.25;
                t -= int(t);
                const qreal sx = c.x() - 42 + i * 28 + qSin(m_steamPhase * 2.0 + i) * 5;
                const qreal sy = lidY - 22 - t * 48;
                p.setBrush(QColor(255, 255, 255, int(90 * (1.0 - t))));
                p.drawEllipse(QPointF(sx, sy), 6 + t * 4, 6 + t * 4);
            }
        }

        if (m_cookHasFire) {
            const double ratio = qBound(0.0, m_fireLeft / 20.0, 1.0);
            const QColor fireColor = ratio > 0.45 ? QColor(QStringLiteral("#69b45a")) : (ratio > 0.2 ? QColor(QStringLiteral("#e8a33d")) : QColor(QStringLiteral("#d94f3d")));
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(QStringLiteral("#ead4b1")));
            p.drawRoundedRect(QRectF(m_stoveRect.x() + 20, m_stoveRect.bottom() - 30, m_stoveRect.width() - 40, 14), 7, 7);
            p.setBrush(fireColor);
            p.drawRoundedRect(QRectF(m_stoveRect.x() + 20, m_stoveRect.bottom() - 30, (m_stoveRect.width() - 40) * ratio, 14), 7, 7);
        }

        const QPointF potCenter(m_stoveRect.center().x(), m_stoveRect.center().y() - 10);

        QPointF spoonPos = m_spoonPos;
        qreal spoonAngle = 0.0;
        if (m_stirring) {
            const double pr = m_stirAnim;
            if (pr < 0.3) {
                const double k = pr / 0.3;
                spoonPos = m_spoonPos + (potCenter - m_spoonPos) * k;
                spoonAngle = -18.0 * k;
            } else if (pr < 0.8) {
                const double k = (pr - 0.3) / 0.5;
                const double ang = k * 4.0 * 3.141592653589793;
                spoonPos = QPointF(potCenter.x() + qSin(ang) * 18.0, potCenter.y() + qCos(ang) * 10.0);
                spoonAngle = ang * 180.0 / 3.141592653589793;
            } else {
                const double k = (pr - 0.8) / 0.2;
                spoonPos = potCenter + (m_spoonPos - potCenter) * k;
                spoonAngle = -18.0 * (1.0 - k);
            }
        }
        drawSpoonTool(p, spoonPos, 64.0, spoonAngle);

        QPointF saltPos = m_saltPos;
        if (m_salting) {
            const double pr = m_saltAnim;
            const QPointF abovePot(potCenter.x(), potCenter.y() - 46.0);
            if (pr < 0.25) {
                const double k = pr / 0.25;
                saltPos = m_saltPos + (abovePot - m_saltPos) * k;
            } else if (pr < 0.75) {
                const double k = (pr - 0.25) / 0.5;
                saltPos = abovePot + QPointF(0.0, qSin(k * 8.0 * 3.141592653589793) * 5.0);
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(255, 255, 255, 220));
                for (int i = 0; i < 6; ++i) {
                    double tt = k + i * 0.13;
                    tt -= int(tt);
                    const qreal px = abovePot.x() - 20 + i * 8 + qSin((k + i) * 9.0) * 4.0;
                    const qreal py = abovePot.y() + 14 + tt * 34.0;
                    p.drawEllipse(QPointF(px, py), 2, 2);
                }
            } else {
                const double k = (pr - 0.75) / 0.25;
                saltPos = abovePot + (m_saltPos - abovePot) * k;
            }
        }
        drawSaltTool(p, saltPos, 56.0);

        QPointF liquidPos = m_liquidPos;
        if (m_pouring) {
            const double pr = m_pourAnim;
            const QPointF aboveVessel(potCenter.x(), potCenter.y() - 46.0);
            if (pr < 0.25) {
                const double k = pr / 0.25;
                liquidPos = m_liquidPos + (aboveVessel - m_liquidPos) * k;
            } else if (pr < 0.75) {
                const double k = (pr - 0.25) / 0.5;
                liquidPos = aboveVessel + QPointF(0.0, qSin(k * 8.0 * 3.141592653589793) * 4.0);
                p.setPen(Qt::NoPen);
                const QColor dropColor = m_recipe.cookMode == QStringLiteral("fry") ? QColor(240, 190, 70, 220) : QColor(160, 210, 240, 200);
                p.setBrush(dropColor);
                for (int i = 0; i < 5; ++i) {
                    double tt = k + i * 0.15;
                    tt -= int(tt);
                    const qreal px = aboveVessel.x() - 14 + i * 7;
                    const qreal py = aboveVessel.y() + 12 + tt * 36.0;
                    p.drawEllipse(QPointF(px, py), 2, 2);
                }
            } else {
                const double k = (pr - 0.75) / 0.25;
                liquidPos = aboveVessel + (m_liquidPos - aboveVessel) * k;
            }
        }
        drawLiquidTool(p, liquidPos, 52.0);

        for (const CookPrompt &pr : m_prompts) {
            if (!pr.triggered || pr.resolved) continue;
            QPointF hlPos = m_spoonPos;
            if (pr.tool == QStringLiteral("salt")) hlPos = m_saltPos;
            else if (pr.tool == QStringLiteral("liquid")) hlPos = m_liquidPos;
            const double pulse = 0.5 + 0.5 * qSin(m_steamPhase * 6.0);
            p.setPen(QPen(QColor(240, 168, 58, int(150 + 80 * pulse)), 3));
            p.setBrush(Qt::NoBrush);
            p.drawEllipse(hlPos, 42, 42);
            p.setPen(QColor(QStringLiteral("#70432b")));
            QFont f = p.font();
            f.setPixelSize(15);
            f.setBold(true);
            p.setFont(f);
            p.drawText(QRectF(hlPos.x() - 60, hlPos.y() - 74, 120, 26), Qt::AlignCenter, pr.label);
        }
    }

    void drawPlate(QPainter &p) {
        const QPointF c = m_stoveRect.center();
        const QPixmap dish = dishPixmap(m_recipe.name);
        if (!dish.isNull()) {
            drawPixmapFit(p, dish, QRectF(c.x() - 58, c.y() - 48, 116, 96));
        } else {
            p.setPen(QPen(QColor(QStringLiteral("#d8d2c5")), 3));
            p.setBrush(QColor(QStringLiteral("#ffffff")));
            p.drawEllipse(c, 70, 46);
            p.setBrush(QColor(QStringLiteral("#e8b35f")));
            p.drawEllipse(c, 52, 30);
        }
        p.setPen(QColor(QStringLiteral("#b8860b")));
        QFont f = p.font();
        f.setPixelSize(28);
        f.setBold(true);
        p.setFont(f);
        p.drawText(QRectF(0, m_stoveRect.bottom() + 8, width(), 40), Qt::AlignHCenter, QStringLiteral("叮—— 装盘完成！"));

        const int stars = m_score >= 90 ? 3 : (m_score >= 70 ? 2 : 1);
        const QPixmap star = spritePixmap(QStringLiteral("ui_star_big"));
        for (int i = 0; i < stars; ++i) {
            const QPointF sp(c.x() - (stars - 1) * 22.0 + i * 44.0, m_stoveRect.bottom() + 62);
            if (!star.isNull()) drawPixmapFit(p, star, QRectF(sp.x() - 18, sp.y() - 18, 36, 36));
            else drawStar(p, sp, 30.0);
        }
    }

    void drawFailed(QPainter &p) {
        const QPointF c = m_stoveRect.center();
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(QStringLiteral("#2c2725")));
        p.drawEllipse(c, 62, 52);
        p.setBrush(QColor(QStringLiteral("#4a423d")));
        p.drawEllipse(c, 48, 38);
        p.setPen(QColor(QStringLiteral("#f2e5d5")));
        QFont f = p.font();
        f.setPixelSize(26);
        f.setBold(true);
        p.setFont(f);
        const QString text = m_discarded ? QStringLiteral("本单已放弃")
                             : (m_recipe.cookMode == QStringLiteral("mix") ? QStringLiteral("时间到了，还没拌好")
                                                                          : QStringLiteral("焦了！火候没掌握好"));
        p.drawText(QRectF(0, m_stoveRect.bottom() + 8, width(), 40), Qt::AlignHCenter, text);
    }

    void drawTray(QPainter &p) {
        for (int i = 0; i < m_trayRects.size(); ++i) {
            if (m_placed.contains(i)) continue;
            p.setPen(QPen(QColor(QStringLiteral("#c59765")), 2));
            p.setBrush(QColor(255, 250, 235, 235));
            p.drawRoundedRect(m_trayRects.at(i), 12, 12);
            drawIngredient(p, m_trayNames.at(i), m_trayRects.at(i).adjusted(4, 4, -4, -4));
        }
    }

    GameRecipe m_recipe;
    Phase m_phase = Phase::Select;
    QStringList m_trayNames;
    QStringList m_trayEmoji;
    QSet<int> m_neededTray;
    QSet<int> m_placed;
    QList<CookPrompt> m_prompts;
    QTimer *m_timer = nullptr;

    double m_globalLeft = 75.0;
    int m_score = 100;
    int m_cutIndex = 0;
    double m_ringPhase = 1.0;
    double m_ringMax = 120.0;
    double m_ringMin = 14.0;
    double m_ringTarget = 50.0;
    double m_fireLeft = 20.0;
    double m_transferLeft = 0.0;
    double m_plateLeft = 0.0;
    double m_shake = 0.0;
    double m_chopAnim = 0.0;
    bool m_chopped = false;
    double m_cookProgress = 0.0;
    double m_lidOpen = 0.15;
    double m_steamPhase = 0.0;
    double m_stirAnim = 0.0;
    double m_saltAnim = 0.0;
    bool m_stirring = false;
    bool m_salting = false;
    double m_pourAnim = 0.0;
    bool m_pouring = false;
    bool m_cookHasFire = true;
    bool m_discarded = false;
    int m_dragTray = -1;
    QPointF m_dragPos;
    int m_lastTimeShown = -1;

    QRectF m_boardRect;
    QRectF m_stoveRect;
    QRectF m_tableRect;
    QPointF m_spoonPos;
    QPointF m_saltPos;
    QPointF m_liquidPos;
    QRectF m_spoonRect;
    QRectF m_saltRect;
    QRectF m_liquidRect;
    QString m_liquidSlug;
    QList<QRectF> m_trayRects;
};

CookingGameDialog::CookingGameDialog(QWidget *parent) : QWidget(parent) {
    setWindowTitle(QStringLiteral("今日小厨师 · 食光小屋"));
    resize(1080, 760);
    setMinimumSize(920, 640);
    setStyleSheet(QStringLiteral(
        "QWidget{background:#f6ead5;color:#4e3b2e;} "
        "QFrame#hud{background:#f4e5cd;border:1px solid #dcc3a2;border-radius:16px;} "
        "QFrame#hudStat{background:#fffaf0;border:1px solid #e6d2b7;border-radius:10px;} "
        "QLabel#hudCaption{background:transparent;color:#8b7467;font-size:11px;} QLabel#hudValue{background:transparent;color:#5b4329;font-size:16px;font-weight:700;} "
        "QPushButton#gameBack{background:#80513a;color:#fffaf0;border:0;border-radius:9px;padding:10px 16px;font-weight:700;} QPushButton#gameBack:hover{background:#6f4431;} "
        "QProgressBar#xpProgress{background:#eadfd0;border:0;border-radius:6px;height:10px;} QProgressBar#xpProgress::chunk{background:qlineargradient(x1:0,y1:0,x2:1,y2:0,stop:0 #f0a83a,stop:1 #f7c45b);border-radius:6px;} "
        "QFrame#orderCard{background:#fffaf0;border:1px solid #ead9c7;border-radius:16px;} "
        "QLabel#orderTitle{color:#6a3e27;font-size:22px;font-weight:700;} "
        "QLabel#orderCategory{color:#9a7043;font-size:12px;background:#f3e4d0;border-radius:9px;padding:3px 10px;} "
        "QLabel#orderHint{background:transparent;color:#8b7467;font-size:12px;} QLabel#stepHint{background:#f6ecd9;color:#684a31;font-size:13px;font-weight:600;padding:6px 9px;border-radius:8px;} QLabel#orderMeta{background:#f6ecd9;color:#694c34;font-size:12px;font-weight:600;border-radius:8px;padding:6px 8px;} "
        "QLabel#chip{color:#6d4a33;background:#f3e6d3;border:1px solid #e2cdb4;border-radius:10px;padding:4px 9px;font-size:13px;} "
        "QLabel#chipDone{color:#315a35;background:#dcefc7;border:1px solid #b7d69a;border-radius:10px;padding:4px 9px;font-size:13px;font-weight:600;} "
        "QPushButton#plate{background:#78a95d;color:#ffffff;border:0;border-radius:12px;padding:13px 30px;font-size:16px;font-weight:700;} "
        "QPushButton#plate:disabled{background:#d9c7ad;color:#f7f0e4;} "
        "QPushButton#plate:hover:!disabled{background:#64904c;} QPushButton#plate:pressed:!disabled{background:#577f43;} "
        "QPushButton#discard{background:#d8845f;color:#ffffff;border:0;border-radius:12px;padding:13px 24px;font-weight:700;} "
        "QPushButton#discard:hover{background:#bc6b48;} QPushButton#discard:pressed{background:#a95d3d;} "
        "QFrame#settlementPanel{background:rgba(58,36,26,150);border:0;border-radius:18px;} "
        "QFrame#settleCard{background:#fffaf0;border:1px solid #ead9c7;border-radius:20px;} "
        "QLabel#settleTitle{color:#6a3e27;font-size:26px;font-weight:700;} QLabel#settleRewards{color:#6a5a4a;font-size:15px;font-weight:600;} "
        "QLabel#settleStars{color:#f0a83a;font-size:40px;font-weight:700;} "
        "QPushButton#primary{background:#f1c45b;color:#5b4329;border:0;border-radius:11px;padding:11px 28px;font-size:15px;font-weight:700;} "
        "QPushButton#primary:hover{background:#ffd773;} QPushButton#primary:pressed{background:#ddad3c;} "
        "QPushButton#secondary{background:#8a5a44;color:#ffffff;border:0;border-radius:11px;padding:11px 24px;font-size:15px;font-weight:600;} "
        "QPushButton#secondary:hover{background:#704a3c;}"));

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(18, 16, 18, 18);
    root->setSpacing(12);

    auto *hud = new QFrame(this);
    hud->setObjectName("hud");
    auto *hudLayout = new QHBoxLayout(hud);
    hudLayout->setContentsMargins(12, 9, 12, 9);
    hudLayout->setSpacing(9);
    auto *backButton = new QPushButton(QStringLiteral("← 返回食光小屋"), hud);
    backButton->setObjectName(QStringLiteral("gameBack"));
    backButton->setFixedHeight(40);
    hudLayout->addWidget(backButton);
    hudLayout->addStretch(1);
    auto addStat = [hud](const QString &caption, QLabel *&value, int width) {
        auto *card = new QFrame(hud);
        card->setObjectName(QStringLiteral("hudStat"));
        card->setFixedWidth(width);
        auto *box = new QVBoxLayout(card);
        box->setContentsMargins(10, 5, 10, 5);
        box->setSpacing(1);
        auto *c = new QLabel(caption, card);
        c->setObjectName("hudCaption");
        value = new QLabel(QStringLiteral("--"), card);
        value->setObjectName("hudValue");
        box->addWidget(c);
        box->addWidget(value);
        return card;
    };
    hudLayout->addWidget(addStat(QStringLiteral("等级"), m_levelLabel, 82));
    auto *xpCard = new QFrame(hud);
    xpCard->setObjectName(QStringLiteral("hudStat"));
    xpCard->setFixedWidth(164);
    auto *xpBox = new QVBoxLayout(xpCard);
    xpBox->setContentsMargins(10, 5, 10, 5);
    xpBox->setSpacing(3);
    auto *xpTop = new QHBoxLayout;
    auto *xpCaption = new QLabel(QStringLiteral("经验"), xpCard);
    xpCaption->setObjectName("hudCaption");
    m_xpTextLabel = new QLabel(QStringLiteral("0 / 30"), xpCard);
    m_xpTextLabel->setObjectName("hudValue");
    xpTop->addWidget(xpCaption);
    xpTop->addStretch();
    xpTop->addWidget(m_xpTextLabel);
    xpBox->addLayout(xpTop);
    m_xpProgress = new QProgressBar(xpCard);
    m_xpProgress->setObjectName("xpProgress");
    m_xpProgress->setRange(0, 30);
    m_xpProgress->setValue(0);
    m_xpProgress->setTextVisible(false);
    m_xpProgress->setFixedHeight(8);
    xpBox->addWidget(m_xpProgress);
    hudLayout->addWidget(xpCard);
    hudLayout->addWidget(addStat(QStringLiteral("金币"), m_coinsLabel, 72));
    hudLayout->addWidget(addStat(QStringLiteral("食光值"), m_energyLabel, 82));
    root->addWidget(hud);

    auto *orderCard = new QFrame(this);
    orderCard->setObjectName("orderCard");
    auto *orderLayout = new QHBoxLayout(orderCard);
    orderLayout->setContentsMargins(18, 12, 18, 12);
    orderLayout->setSpacing(14);
    m_dishImage = new QLabel(orderCard);
    m_dishImage->setFixedSize(64, 64);
    m_dishImage->setAlignment(Qt::AlignCenter);
    m_dishImage->setStyleSheet(QStringLiteral("background:#f6e7d2;border-radius:12px;"));
    orderLayout->addWidget(m_dishImage);
    auto *orderMid = new QVBoxLayout;
    orderMid->setSpacing(6);
    auto *titleRow = new QHBoxLayout;
    m_orderTitle = new QLabel(orderCard);
    m_orderTitle->setObjectName("orderTitle");
    m_categoryLabel = new QLabel(orderCard);
    m_categoryLabel->setObjectName("orderCategory");
    titleRow->addWidget(m_orderTitle);
    titleRow->addWidget(m_categoryLabel);
    titleRow->addStretch();
    orderMid->addLayout(titleRow);
    auto *chipRow = new QHBoxLayout;
    chipRow->setSpacing(8);
    for (int i = 0; i < 3; ++i) {
        auto *chip = new QLabel(orderCard);
        chip->setObjectName("chip");
        m_ingredientChips.append(chip);
        chipRow->addWidget(chip);
    }
    chipRow->addStretch();
    orderMid->addLayout(chipRow);
    m_progressLabel = new QLabel(QStringLiteral("进度 0 / 3 已备"), orderCard);
    m_progressLabel->setObjectName("orderHint");
    orderMid->addWidget(m_progressLabel);
    auto *stepRow = new QHBoxLayout;
    stepRow->setSpacing(8);
    m_stepIcon = new QLabel(orderCard);
    m_stepIcon->setFixedSize(28, 28);
    m_stepIcon->setAlignment(Qt::AlignCenter);
    stepRow->addWidget(m_stepIcon);
    m_stepLabel = new QLabel(orderCard);
    m_stepLabel->setObjectName("stepHint");
    m_stepLabel->setWordWrap(true);
    stepRow->addWidget(m_stepLabel, 1);
    orderMid->addLayout(stepRow);
    orderLayout->addLayout(orderMid, 1);
    auto *orderRight = new QVBoxLayout;
    orderRight->setSpacing(6);
    orderRight->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_scoreLabel = new QLabel(QStringLiteral("评分 100"), orderCard);
    m_scoreLabel->setObjectName("orderMeta");
    m_timeLabel = new QLabel(orderCard);
    m_timeLabel->setObjectName("orderMeta");
    orderRight->addWidget(m_scoreLabel);
    orderRight->addWidget(m_timeLabel);
    orderLayout->addLayout(orderRight);
    root->addWidget(orderCard);

    m_scene = new KitchenScene(this);
    m_scene->setMinimumHeight(320);
    root->addWidget(m_scene, 1);

    auto *actions = new QHBoxLayout;
    m_discardButton = new QPushButton(QStringLiteral("丢弃本单"), this);
    m_discardButton->setObjectName("discard");
    actions->addWidget(m_discardButton);
    actions->addStretch();
    auto *hint = new QLabel(QStringLiteral("拖动食材 → 缩圈切配 → 控火 → 装盘"), this);
    hint->setStyleSheet(QStringLiteral("background:#fff8e8;color:#5b4329;border:1px solid #ead9c7;border-radius:12px;padding:8px 16px;font-size:14px;font-weight:600;"));
    actions->addWidget(hint);
    actions->addStretch();
    m_plateButton = new QPushButton(QStringLiteral("装盘"), this);
    m_plateButton->setObjectName("plate");
    m_plateButton->setEnabled(false);
    actions->addWidget(m_plateButton);
    root->addLayout(actions);

    m_settlementPanel = new QFrame(m_scene);
    m_settlementPanel->setObjectName("settlementPanel");
    m_settlementPanel->hide();
    auto *panelLayout = new QVBoxLayout(m_settlementPanel);
    panelLayout->setAlignment(Qt::AlignCenter);
    auto *card = new QFrame(m_settlementPanel);
    card->setObjectName("settleCard");
    card->setFixedWidth(420);
    auto *settleLayout = new QVBoxLayout(card);
    settleLayout->setAlignment(Qt::AlignCenter);
    settleLayout->setSpacing(12);
    settleLayout->setContentsMargins(28, 28, 28, 28);
    m_settleTitle = new QLabel(card);
    m_settleTitle->setObjectName("settleTitle");
    m_settleTitle->setAlignment(Qt::AlignCenter);
    m_settleDish = new QLabel(card);
    m_settleDish->setAlignment(Qt::AlignCenter);
    m_settleDish->setFixedSize(96, 96);
    m_settleStars = new QLabel(card);
    m_settleStars->setObjectName("settleStars");
    m_settleStars->setAlignment(Qt::AlignCenter);
    m_settleRewards = new QLabel(card);
    m_settleRewards->setObjectName("settleRewards");
    m_settleRewards->setAlignment(Qt::AlignCenter);
    auto *settleButtons = new QHBoxLayout;
    settleButtons->setAlignment(Qt::AlignCenter);
    settleButtons->setSpacing(14);
    m_settleNext = new QPushButton(QStringLiteral("下一道菜"), card);
    m_settleNext->setObjectName("primary");
    m_settleBack = new QPushButton(QStringLiteral("返回食光小屋"), card);
    m_settleBack->setObjectName("secondary");
    settleButtons->addWidget(m_settleNext);
    settleButtons->addWidget(m_settleBack);
    settleLayout->addWidget(m_settleTitle);
    settleLayout->addWidget(m_settleDish);
    settleLayout->addWidget(m_settleStars);
    settleLayout->addWidget(m_settleRewards);
    settleLayout->addLayout(settleButtons);
    panelLayout->addWidget(card);
    connect(m_settleNext, &QPushButton::clicked, this, [this] { m_settlementPanel->hide(); nextOrder(); });
    connect(m_settleBack, &QPushButton::clicked, this, [this] { m_settlementPanel->hide(); emit backRequested(); });

    connect(backButton, &QPushButton::clicked, this, &CookingGameDialog::backRequested);
    connect(m_discardButton, &QPushButton::clicked, this, &CookingGameDialog::discardOrder);
    connect(m_plateButton, &QPushButton::clicked, this, [this] { m_scene->plateOrder(); });
    m_scene->onScoreChanged = [this](int score) { m_scoreLabel->setText(QStringLiteral("评分 %1").arg(score)); };
    m_scene->onTimeLeftChanged = [this](int seconds) { m_timeLabel->setText(QStringLiteral("剩余 %1 秒").arg(seconds)); };
    m_scene->onPlateReadyChanged = [this](bool ready) { m_plateButton->setEnabled(ready); };
    m_scene->onOrderFinished = [this](int score, bool success) { finishOrder(score, success); };
    m_scene->onPlacedChanged = [this](const QStringList &names) { updateIngredientChips(names); };
    m_scene->onStepChanged = [this](const QString &text, const QString &iconSlug) {
        m_stepLabel->setText(text);
        const QPixmap pix = spritePixmap(iconSlug);
        if (!pix.isNull()) m_stepIcon->setPixmap(pix.scaled(28, 28, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    };

    buildRecipes();
    applyRecipe(0);
}

void CookingGameDialog::buildRecipes() {
    m_recipes.clear();
    m_recipes.append({QStringLiteral("西红柿炒鸡蛋"), 1, QStringLiteral("家常菜"), QStringLiteral("fry"),
                      {QStringLiteral("西红柿"), QStringLiteral("鸡蛋"), QStringLiteral("青椒")},
                      {QStringLiteral("🍅"), QStringLiteral("🥚"), QStringLiteral("🫑")},
                      {QStringLiteral("土豆"), QStringLiteral("黄瓜"), QStringLiteral("胡萝卜")},
                      {QStringLiteral("🥔"), QStringLiteral("🥒"), QStringLiteral("🥕")},
                      {QStringLiteral("西红柿切块，青椒切丁，鸡蛋打散"),
                       QStringLiteral("热锅倒油，蛋液炒凝固盛出"),
                       QStringLiteral("下青椒西红柿翻炒出汁"),
                       QStringLiteral("倒回鸡蛋，加盐炒匀装盘")}});
    m_recipes.append({QStringLiteral("番茄土豆炖菜"), 2, QStringLiteral("家常菜"), QStringLiteral("boil"),
                      {QStringLiteral("西红柿"), QStringLiteral("土豆"), QStringLiteral("胡萝卜")},
                      {QStringLiteral("🍅"), QStringLiteral("🥔"), QStringLiteral("🥕")},
                      {QStringLiteral("鸡蛋"), QStringLiteral("黄瓜"), QStringLiteral("青菜")},
                      {QStringLiteral("🥚"), QStringLiteral("🥒"), QStringLiteral("🥬")},
                      {QStringLiteral("西红柿、土豆、胡萝卜全部切块"),
                       QStringLiteral("热锅倒油，先炒西红柿出汁"),
                       QStringLiteral("加土豆胡萝卜，加水没过食材"),
                       QStringLiteral("盖盖小火炖煮，土豆变软加盐装碗")}});
    m_recipes.append({QStringLiteral("蔬菜沙拉"), 2, QStringLiteral("低脂餐"), QStringLiteral("mix"),
                      {QStringLiteral("西红柿"), QStringLiteral("黄瓜"), QStringLiteral("青菜")},
                      {QStringLiteral("🍅"), QStringLiteral("🥒"), QStringLiteral("🥬")},
                      {QStringLiteral("土豆"), QStringLiteral("胡萝卜"), QStringLiteral("蘑菇")},
                      {QStringLiteral("🥔"), QStringLiteral("🥕"), QStringLiteral("🍄")},
                      {QStringLiteral("青菜撕片，黄瓜切片，西红柿切块"),
                       QStringLiteral("全部放进碗里"),
                       QStringLiteral("淋上油盐和一点醋，拌匀")}});
    m_recipes.append({QStringLiteral("番茄鸡蛋面"), 3, QStringLiteral("主食"), QStringLiteral("boil"),
                      {QStringLiteral("西红柿"), QStringLiteral("鸡蛋"), QStringLiteral("青菜")},
                      {QStringLiteral("🍅"), QStringLiteral("🥚"), QStringLiteral("🥬")},
                      {QStringLiteral("土豆"), QStringLiteral("胡萝卜"), QStringLiteral("蘑菇")},
                      {QStringLiteral("🥔"), QStringLiteral("🥕"), QStringLiteral("🍄")},
                      {QStringLiteral("西红柿切块，鸡蛋打散，青菜洗净"),
                       QStringLiteral("炒西红柿出汁，加水煮开做汤底"),
                       QStringLiteral("倒入蛋液，放入面条和青菜"),
                       QStringLiteral("煮熟后加盐调味，装碗")}});
    m_recipes.append({QStringLiteral("青椒土豆丝"), 3, QStringLiteral("家常菜"), QStringLiteral("fry"),
                      {QStringLiteral("青椒"), QStringLiteral("土豆"), QStringLiteral("胡萝卜")},
                      {QStringLiteral("🫑"), QStringLiteral("🥔"), QStringLiteral("🥕")},
                      {QStringLiteral("西红柿"), QStringLiteral("鸡蛋"), QStringLiteral("黄瓜")},
                      {QStringLiteral("🍅"), QStringLiteral("🥚"), QStringLiteral("🥒")},
                      {QStringLiteral("土豆、胡萝卜、青椒全部切丝"),
                       QStringLiteral("土豆丝泡水去掉淀粉"),
                       QStringLiteral("热锅倒油，先炒土豆胡萝卜丝"),
                       QStringLiteral("下青椒丝，加盐和醋快炒装盘")}});
    m_recipes.append({QStringLiteral("蘑菇炒蛋"), 3, QStringLiteral("家常菜"), QStringLiteral("fry"),
                      {QStringLiteral("蘑菇"), QStringLiteral("鸡蛋"), QStringLiteral("青椒")},
                      {QStringLiteral("🍄"), QStringLiteral("🥚"), QStringLiteral("🫑")},
                      {QStringLiteral("土豆"), QStringLiteral("黄瓜"), QStringLiteral("胡萝卜")},
                      {QStringLiteral("🥔"), QStringLiteral("🥒"), QStringLiteral("🥕")},
                      {QStringLiteral("蘑菇切片，青椒切丁，鸡蛋打散"),
                       QStringLiteral("热锅倒油，炒熟蛋液后盛出"),
                       QStringLiteral("下蘑菇和青椒翻炒到变软"),
                       QStringLiteral("倒回鸡蛋，加盐炒匀装盘")}});
}

void CookingGameDialog::shuffleRecipes() {
    for (int i = m_recipes.size() - 1; i > 0; --i) {
        const int j = QRandomGenerator::global()->bounded(i + 1);
        std::swap(m_recipes[i], m_recipes[j]);
    }
}

void CookingGameDialog::resetGame() {
    m_level = 1;
    m_xp = 0;
    m_coins = 0;
    m_mood = 100;
    m_ordersCompleted = 0;
    m_currentRecipe = 0;
    m_orderActive = true;
    shuffleRecipes();
    applyRecipe(0);
}

void CookingGameDialog::applyRecipe(int index) {
    if (index < 0 || index >= m_recipes.size()) return;
    m_currentRecipe = index;
    const GameRecipe &recipe = m_recipes.at(index);
    m_orderTitle->setText(recipe.name);
    m_categoryLabel->setText(recipe.category);
    const QPixmap pix = dishPixmap(recipe.name);
    if (!pix.isNull()) {
        m_dishImage->setPixmap(pix.scaled(60, 60, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        m_dishImage->setText(QStringLiteral("成品"));
    }
    m_placedNames.clear();
    updateIngredientChips(QStringList());
    m_progressLabel->setText(QStringLiteral("进度 0 / 3 已备"));
    m_timeLabel->setText(QStringLiteral("剩余 75 秒"));
    m_scoreLabel->setText(QStringLiteral("评分 100"));
    m_plateButton->setEnabled(false);
    m_discardButton->setText(QStringLiteral("丢弃本单"));
    m_discardButton->setVisible(true);
    m_plateButton->setVisible(true);
    m_orderActive = true;
    m_settlementPanel->hide();
    m_scene->setRecipe(recipe);
    updateDisplay();
}

void CookingGameDialog::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    if (m_scene) m_scene->resume();
}

void CookingGameDialog::hideEvent(QHideEvent *event) {
    if (m_scene) m_scene->pause();
    QWidget::hideEvent(event);
}

void CookingGameDialog::nextOrder() {
    applyRecipe((m_currentRecipe + 1) % m_recipes.size());
}

void CookingGameDialog::discardOrder() {
    if (m_orderActive) m_scene->discardOrder();
    else nextOrder();
}

void CookingGameDialog::finishOrder(int score, bool success) {
    if (!m_orderActive) return;
    m_orderActive = false;
    int stars = 0;
    int coinsGain = 0;
    int xpGain = 0;
    if (success) {
        stars = starCount(score);
        coinsGain = stars * 100;
        xpGain = stars * 10;
        m_coins += coinsGain;
        m_ordersCompleted += 1;
        m_mood = qMin(100, m_mood + 5);
        addXp(xpGain);
        DatabaseManager::addPointEvent(QStringLiteral("game-order:%1").arg(QDateTime::currentMSecsSinceEpoch()),
                                       QStringLiteral("完成烹饪"), 3,
                                       QStringLiteral("小游戏完成订单：%1").arg(m_recipes.at(m_currentRecipe).name));
        m_settleTitle->setText(QStringLiteral("上菜成功！"));
    } else {
        m_mood = qMax(0, m_mood - 10);
        m_settleTitle->setText(QStringLiteral("订单结束"));
    }
    const QPixmap dish = dishPixmap(m_recipes.at(m_currentRecipe).name);
    if (!dish.isNull()) m_settleDish->setPixmap(dish.scaled(92, 92, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    else m_settleDish->setText(QStringLiteral("🍽"));
    m_settleStars->setText(QString(stars, QChar(0x2605)));

    m_settleRewards->setText(success ? QStringLiteral("金币 +%1 · 经验 +%2 · 食光值 +3").arg(coinsGain).arg(xpGain)
                                      : QStringLiteral("再接再厉，下次掌握好火候"));
    m_discardButton->setVisible(false);
    m_plateButton->setVisible(false);
    m_settlementPanel->setGeometry(m_scene->rect());
    m_settlementPanel->raise();
    m_settlementPanel->show();
    updateDisplay();
}

void CookingGameDialog::addXp(int amount) {
    m_xp += amount;
    const int newLevel = m_xp >= 70 ? 3 : (m_xp >= 30 ? 2 : 1);
    if (newLevel > m_level) m_level = newLevel;
}

int CookingGameDialog::starCount(int score) const {
    if (score >= 90) return 3;
    if (score >= 70) return 2;
    return 1;
}

void CookingGameDialog::updateDisplay() {
    m_levelLabel->setText(QStringLiteral("Lv.%1").arg(m_level));
    m_coinsLabel->setText(QString::number(m_coins));
    m_energyLabel->setText(QString::number(DatabaseManager::totalPoints()));
    if (m_level == 1) {
        m_xpProgress->setRange(0, 30);
        m_xpProgress->setValue(qBound(0, m_xp, 30));
        m_xpTextLabel->setText(QStringLiteral("%1 / 30").arg(m_xp));
    } else if (m_level == 2) {
        m_xpProgress->setRange(0, 40);
        m_xpProgress->setValue(qBound(0, m_xp - 30, 40));
        m_xpTextLabel->setText(QStringLiteral("%1 / 40").arg(m_xp - 30));
    } else {
        m_xpProgress->setRange(0, 1);
        m_xpProgress->setValue(1);
        m_xpTextLabel->setText(QStringLiteral("已满级"));
    }
}

void CookingGameDialog::updateIngredientChips(const QStringList &placedNames) {
    m_placedNames = placedNames;
    const QStringList &need = m_recipes.at(m_currentRecipe).ingredients;
    const int count = qMin(m_ingredientChips.size(), need.size());
    for (int i = 0; i < count; ++i) {
        const bool done = placedNames.contains(need.at(i));
        QLabel *chip = m_ingredientChips.at(i);
        chip->setText(QStringLiteral("%1 ×1").arg(need.at(i)));
        chip->setObjectName(done ? QStringLiteral("chipDone") : QStringLiteral("chip"));
        chip->style()->unpolish(chip);
        chip->style()->polish(chip);
    }
    if (m_progressLabel) m_progressLabel->setText(QStringLiteral("进度 %1 / %2 已备").arg(placedNames.size()).arg(need.size()));
}
