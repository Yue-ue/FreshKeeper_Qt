#include "home_page.h"

#include <algorithm>
#include <QDate>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QRegularExpression>
#include <QStyle>
#include <functional>

#include "../database/database_manager.h"
#include "../ui/backdrop.h"
#include "../ui/ornament.h"
#include "../ui/family_food_safety.h"

namespace {

struct QuickRecipe {
    QString name;
    QString description;
    QString steps;
    QStringList ingredients;
};

QList<QuickRecipe> quickRecipes() {
    return {{QStringLiteral("西红柿炒鸡蛋"), QStringLiteral("酸甜开胃的家常快手菜"), QStringLiteral("西红柿去皮切块；鸡蛋炒至凝固；合炒调味。"), {QStringLiteral("西红柿"), QStringLiteral("鸡蛋")} },
            {QStringLiteral("土豆牛肉"), QStringLiteral("软糯入味，适合午餐"), QStringLiteral("牛肉焯水；加入土豆和调味料炖煮。"), {QStringLiteral("土豆"), QStringLiteral("牛肉")} },
            {QStringLiteral("蔬菜沙拉"), QStringLiteral("清爽健康的低负担搭配"), QStringLiteral("生菜、黄瓜和番茄洗净切块，加入橄榄油、盐和黑胡椒拌匀。"), {QStringLiteral("生菜"), QStringLiteral("黄瓜"), QStringLiteral("番茄")} },
            {QStringLiteral("青椒肉丝"), QStringLiteral("下饭家常菜，简单又美味"), QStringLiteral("猪肉加入生抽和淀粉腌制；青椒切丝后与肉丝翻炒。"), {QStringLiteral("青椒"), QStringLiteral("猪肉")} },
            {QStringLiteral("番茄鸡蛋面"), QStringLiteral("一碗热乎乎的快手主食"), QStringLiteral("番茄炒出汤汁，加水煮开后放面条和蛋液。"), {QStringLiteral("番茄"), QStringLiteral("鸡蛋"), QStringLiteral("面条")} },
            {QStringLiteral("鸡蛋羹"), QStringLiteral("软嫩细腻，适合早餐"), QStringLiteral("鸡蛋打散加温水，过滤后蒸熟，淋生抽和香油。"), {QStringLiteral("鸡蛋")} }};
}

bool ingredientMatches(const QString &stockName, const QString &needName) {
    if (stockName.contains(needName) || needName.contains(stockName)) return true;
    const bool tomato = (stockName.contains(QStringLiteral("西红柿")) || stockName.contains(QStringLiteral("番茄"))) && (needName.contains(QStringLiteral("西红柿")) || needName.contains(QStringLiteral("番茄")));
    return tomato;
}

}  // namespace

// 首页：直接落在华丽底图的羊皮纸面板上。
// 三条横条 = 优先清单（壹/贰/叁），底部三块木牌 = 操作按钮。
HomePage::HomePage(QWidget *parent) : BasePage(parent) {

    auto *section = new OrnamentTitle(QStringLiteral("今天先吃掉"), this);
    section->setObjectName(QStringLiteral("homeSection"));
    section->setProperty("goldOutline", true);
    section->setGeometry(Backdrop::winRect(Backdrop::baseRect(500, 236, 228, 46)));
    section->setAttribute(Qt::WA_TransparentForMouseEvents);

    auto *sortHint = new ChipLabel(QStringLiteral("按新鲜度排序"), this);
    sortHint->setObjectName(QStringLiteral("homeSortHint"));
    sortHint->setProperty("goldOutline", true);
    sortHint->anchorRightIn(Backdrop::winRect(Backdrop::baseRect(708, 250, 336, 31)));
    sortHint->setAttribute(Qt::WA_TransparentForMouseEvents);

    // 面板下缘、木牌按钮上方的每日推荐（上移避免压到雕花框）
    m_dailyRecommendation = new LedgerBand(QStringLiteral("正在读取库存…"), this);
    m_dailyRecommendation->setObjectName(QStringLiteral("homeDailyValue"));
    m_dailyRecommendation->setProperty("goldOutline", true);
    m_dailyRecommendation->anchorCenterIn(Backdrop::winRect(Backdrop::baseRect(427, 703, 683, 40)));
    m_dailyRecommendation->setAlignment(Qt::AlignCenter);
    m_dailyRecommendation->setAttribute(Qt::WA_TransparentForMouseEvents);

    // 三条清单横条：整条可点
    // 清单条在底图基准坐标下的垂直中心
    static const int stripMids[3] = {348, 500, 650};
    for (int i = 0; i < 3; ++i) {
        const QRectF stripBase = Backdrop::strip(i);
        const QRect stripRect = Backdrop::winRect(stripBase);
        auto *button = new QPushButton(this);
        button->setObjectName(QStringLiteral("homeStrip"));
        button->setCursor(Qt::PointingHandCursor);
        button->setGeometry(stripRect);
        connect(button, &QPushButton::clicked, this, [this] { emit inventoryOverviewRequested(0); });
        m_stripButtons[i] = button;

        const int mid = stripMids[i];
        auto *left = new GoldOutlineLabel(QString(), this);
        left->setObjectName(QStringLiteral("homeStripLeft"));
        left->setProperty("goldOutline", true);
        left->setGeometry(Backdrop::winRect(QRectF(stripBase.x() + 40, mid - 22, 341, 43)));
        left->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_stripLeft[i] = left;

        auto *right = new GoldOutlineLabel(QString(), this);
        right->setObjectName(QStringLiteral("homeStripRight"));
        right->setProperty("goldOutline", true);
        right->setGeometry(Backdrop::winRect(QRectF(stripBase.right() - 239, mid - 17, 199, 37)));
        right->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        right->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_stripRight[i] = right;
    }

    // 底部三块木牌按钮
    const QStringList woodLabels = {QStringLiteral("AI 安排今晚"), QStringLiteral("换一批推荐"), QStringLiteral("去点菜台")};
    for (int i = 0; i < 3; ++i) {
        auto *button = new WoodButton(woodLabels.at(i), this);
        button->setGeometry(Backdrop::winRect(Backdrop::woodButton(i)));
        if (i == 0) {
            connect(button, &QPushButton::clicked, this, &HomePage::aiAssistantRequested);
        } else if (i == 1) {
            // 真轮换：候选池按当前库存实时计算，点一下向后翻一组，库存变了池子跟着变
            button->setToolTip(QStringLiteral("多按几次可以在当前库存能做的菜里轮着看"));
            connect(button, &QPushButton::clicked, this, [this] {
                m_recommendationOffset += 2;
                updateDailyRecommendation(DatabaseManager::listIngredients());
            });
        } else {
            connect(button, &QPushButton::clicked, this, [this] { emit navigateRequested(3); });
        }
    }
}

void HomePage::setStrip(int index, const QString &left, const QString &right, const QString &tone) {
    if (m_stripLeft[index]) m_stripLeft[index]->setText(left);
    if (m_stripRight[index]) {
        m_stripRight[index]->setText(right);
        m_stripRight[index]->setProperty("tone", tone);
        m_stripRight[index]->style()->unpolish(m_stripRight[index]);
        m_stripRight[index]->style()->polish(m_stripRight[index]);
    }
}

void HomePage::refreshData() {
    DatabaseManager::settleDailyBonus();
    const auto items = DatabaseManager::listIngredients();
    const QDate today = QDate::currentDate();

    struct PriorityItem { QString name; QString quantityText; int days; };
    QList<PriorityItem> priority;
    int expired = 0;
    for (const Ingredient &item : items) {
        if (item.quantity <= 0) continue;
        const int days = today.daysTo(item.expiryDate);
        if (days < 0) ++expired;
        priority.append({item.name, QStringLiteral("%1 %2").arg(item.quantity).arg(item.unit), days});
    }
    std::sort(priority.begin(), priority.end(), [today](const PriorityItem &a, const PriorityItem &b) { return a.days < b.days; });

    if (priority.isEmpty()) {
        setStrip(0, QStringLiteral("暂无库存 · 先去添几样"), QStringLiteral("去添加"), QStringLiteral("brown"));
        setStrip(1, QStringLiteral("健康度"), expired > 0 ? QStringLiteral("%1 种已过期").arg(expired) : QStringLiteral("良好"), QStringLiteral("brown"));
        setStrip(2, QStringLiteral("智能规划"), QStringLiteral("交给 AI 安排"), QStringLiteral("brown"));
    } else {
        const auto stateText = [](int days) {
            if (days < 0) return QStringLiteral("已过期");
            if (days <= 3) return QStringLiteral("还剩 %1 天").arg(days);
            return QStringLiteral("还剩 %1 天").arg(days);
        };
        const auto toneOf = [](int days) { return days <= 3 ? QStringLiteral("red") : QStringLiteral("brown"); };
        const QString marks[3] = {QStringLiteral("壹"), QStringLiteral("贰"), QStringLiteral("叁")};
        for (int i = 0; i < 3; ++i) {
            if (i < priority.size()) {
                const auto &item = priority.at(i);
                setStrip(i, QStringLiteral("%1  %2 · %3").arg(marks[i], item.name, item.quantityText),
                         stateText(item.days), toneOf(item.days));
            } else {
                setStrip(i, QStringLiteral("%1  —").arg(marks[i]), QStringLiteral(), QStringLiteral("brown"));
            }
        }
    }

    updateDailyRecommendation(items);
}

void HomePage::updateDailyRecommendation(const QList<Ingredient> &items) {
    if (!m_dailyRecommendation) return;
    const QDate today = QDate::currentDate();
    const auto family = DatabaseManager::listFamilyPreferences();
    if (items.isEmpty()) { m_dailyRecommendation->setBandText(QStringLiteral("今晚推荐 · 还没有库存，先添加几样食材吧")); return; }

    // 候选打分完全由当前库存决定：每命中一样库存 +100，命中临期库存再 +25
    struct Candidate { QString name; int score = 0; int matched = 0; bool safe = true; };
    QList<Candidate> candidates;
    for (const auto &recipe : quickRecipes()) {
        Candidate candidate{recipe.name, 0, 0};
        const QString conflict = FamilyFoodSafety::conflictForHousehold(family, recipe.name, recipe.description, recipe.steps, recipe.ingredients);
        if (!conflict.isEmpty()) { candidate.safe = false; candidates.append(candidate); continue; }
        for (const auto &need : recipe.ingredients) {
            for (const auto &item : items) {
                if (item.quantity > 0 && item.expiryDate >= today && ingredientMatches(item.name, need)) {
                    ++candidate.matched;
                    candidate.score += 100;
                    if (today.daysTo(item.expiryDate) <= 3) candidate.score += 25;
                    break;
                }
            }
        }
        candidates.append(candidate);
    }

    // 候选池：优先「至少能用上一样库存」的菜；库存全对不上时退回未被忌口排除的菜
    QList<Candidate> pool;
    for (const auto &candidate : candidates)
        if (candidate.safe && candidate.matched > 0) pool.append(candidate);
    if (pool.isEmpty())
        for (const auto &candidate : candidates)
            if (candidate.safe) pool.append(candidate);
    if (pool.isEmpty()) {
        m_dailyRecommendation->setBandText(QStringLiteral("今晚推荐 · 现有食材都碰到了家人的忌口，换个食材再试试"));
        return;
    }
    std::sort(pool.begin(), pool.end(), [](const Candidate &a, const Candidate &b) {
        if (a.score != b.score) return a.score > b.score;
        return a.name < b.name;
    });

    // 同一天基准稳定（按日序数取起点，库存变化会自然改变池内排序），
    // 点「换一批推荐」在同一池内向后翻一组；跨天后自动换新起点
    if (m_recommendationDay != today) {
        m_recommendationDay = today;
        m_recommendationOffset = int(today.toJulianDay() % pool.size());
    }
    if (m_recommendationOffset < 0) m_recommendationOffset = 0;
    const int showCount = qMin(2, int(pool.size()));
    QStringList names;
    for (int i = 0; i < showCount; ++i)
        names.append(pool.at((m_recommendationOffset + i) % pool.size()).name);

    QString text = QStringLiteral("今晚推荐 · ") + names.join(QStringLiteral("  ·  "));
    if (pool.size() == 1) text += QStringLiteral("  （库存能做的菜有限）");
    m_dailyRecommendation->setBandText(text);
}
