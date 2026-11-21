#pragma once

#include <QList>
#include <QStringList>
#include <QVector>
#include <QWidget>

class QLabel;
class QProgressBar;
class QPushButton;
class QFrame;
class KitchenScene;

struct GameRecipe {
    QString name;
    int unlockLevel = 1;
    QString category;
    QString cookMode;           // "fry" / "boil" / "mix"
    QStringList ingredients;      // 订单需要的食材
    QStringList ingredientEmoji;  // 需要的食材 emoji（备用）
    QStringList distractors;      // 干扰食材
    QStringList distractorEmoji;
    QStringList steps;            // 制作步骤（短句）
};

class CookingGameDialog : public QWidget {
    Q_OBJECT

public:
    explicit CookingGameDialog(QWidget *parent = nullptr);
    void resetGame();

signals:
    void backRequested();

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;

private:
    void buildRecipes();
    void shuffleRecipes();
    void applyRecipe(int index);
    void nextOrder();
    void discardOrder();
    void finishOrder(int score, bool success);
    void addXp(int amount);
    void updateDisplay();
    void updateIngredientChips(const QStringList &placedNames);
    int starCount(int score) const;

    KitchenScene *m_scene = nullptr;
    QLabel *m_dishImage = nullptr;
    QLabel *m_orderTitle = nullptr;
    QLabel *m_categoryLabel = nullptr;
    QList<QLabel *> m_ingredientChips;
    QLabel *m_progressLabel = nullptr;
    QLabel *m_stepLabel = nullptr;
    QLabel *m_stepIcon = nullptr;
    QLabel *m_timeLabel = nullptr;
    QLabel *m_scoreLabel = nullptr;
    QLabel *m_levelLabel = nullptr;
    QLabel *m_xpTextLabel = nullptr;
    QLabel *m_coinsLabel = nullptr;
    QLabel *m_energyLabel = nullptr;
    QProgressBar *m_xpProgress = nullptr;
    QPushButton *m_discardButton = nullptr;
    QPushButton *m_plateButton = nullptr;
    QFrame *m_settlementPanel = nullptr;
    QLabel *m_settleTitle = nullptr;
    QLabel *m_settleDish = nullptr;
    QLabel *m_settleStars = nullptr;
    QLabel *m_settleRewards = nullptr;
    QPushButton *m_settleNext = nullptr;
    QPushButton *m_settleBack = nullptr;

    QVector<GameRecipe> m_recipes;
    int m_currentRecipe = 0;
    int m_level = 1;
    int m_xp = 0;
    int m_coins = 0;
    int m_mood = 100;
    int m_ordersCompleted = 0;
    bool m_orderActive = false;
    QStringList m_placedNames;
};
