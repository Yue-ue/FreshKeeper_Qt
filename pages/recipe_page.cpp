#include "recipe_page.h"

#include <algorithm>
#include <QDate>
#include <QDesktopServices>
#include <QFrame>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

#include "../database/database_manager.h"

namespace {
struct Need { QString name; double quantity; };
struct SimpleRecipe { QString name; QString description; QString steps; QString emoji; QString color; QString xhsUrl; QString bilibiliUrl; QList<Need> needs; };

QList<SimpleRecipe> recipes() {
    return {{QStringLiteral("西红柿炒鸡蛋"), QStringLiteral("酸甜开胃的家常快手菜"), QStringLiteral("西红柿切块，鸡蛋炒熟后加入西红柿翻炒。"), QStringLiteral("🍅"), QStringLiteral("#ffe7e1"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E8%A5%BF%E7%BA%A2%E6%9F%BF%E7%82%92%E9%B8%A1%E8%9B%8B"), QStringLiteral("https://www.bilibili.com/video/BV1pKCgB3E8m/"), {{QStringLiteral("西红柿"),2},{QStringLiteral("鸡蛋"),2}}},
            {QStringLiteral("土豆牛肉"), QStringLiteral("软糯入味，适合午餐"), QStringLiteral("土豆切块，牛肉焯水后一起炖煮。"), QStringLiteral("🥔"), QStringLiteral("#fff0cf"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E5%9C%9F%E8%B1%86%E7%89%9B%E8%82%89"), QStringLiteral("https://www.bilibili.com/video/BV1of1aBwEYg/"), {{QStringLiteral("土豆"),2},{QStringLiteral("牛肉"),1}}},
            {QStringLiteral("蔬菜沙拉"), QStringLiteral("清爽健康的低负担搭配"), QStringLiteral("将蔬菜洗净切块，加入调味料拌匀。"), QStringLiteral("🥗"), QStringLiteral("#e3f4df"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E8%94%AC%E8%8F%9C%E6%B2%99%E6%8B%89"), QStringLiteral("https://search.bilibili.com/all?keyword=%E8%94%AC%E8%8F%9C%E6%B2%99%E6%8B%89"), {{QStringLiteral("生菜"),1},{QStringLiteral("黄瓜"),1},{QStringLiteral("番茄"),1}}},
            {QStringLiteral("青椒肉丝"), QStringLiteral("下饭家常菜，简单又美味"), QStringLiteral("猪肉切丝，青椒切丝，依次下锅翻炒。"), QStringLiteral("🌶️"), QStringLiteral("#e9e2f8"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E9%9D%92%E6%A4%92%E8%82%89%E4%B8%9D"), QStringLiteral("https://www.bilibili.com/video/BV11Pd3ByEie/"), {{QStringLiteral("青椒"),2},{QStringLiteral("猪肉"),1}}},
            {QStringLiteral("番茄鸡蛋面"), QStringLiteral("一碗热乎乎的快手主食"), QStringLiteral("番茄炒出汤汁，加入清水和面条，最后放入鸡蛋。"), QStringLiteral("🍜"), QStringLiteral("#ffe4c4"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E7%95%AA%E8%8C%84%E9%B8%A1%E8%9B%8B%E9%9D%A2"), QStringLiteral("https://search.bilibili.com/all?keyword=%E7%95%AA%E8%8C%84%E9%B8%A1%E8%9B%8B%E9%9D%A2"), {{QStringLiteral("番茄"),2},{QStringLiteral("鸡蛋"),1},{QStringLiteral("面条"),1}}},
            {QStringLiteral("鸡蛋羹"), QStringLiteral("软嫩细腻，适合早餐"), QStringLiteral("鸡蛋加温水搅匀，过滤后蒸熟。"), QStringLiteral("🥚"), QStringLiteral("#fff4cc"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E9%B8%A1%E8%9B%8B%E7%BE%B9"), QStringLiteral("https://www.bilibili.com/video/BV1mR4y117ak/"), {{QStringLiteral("鸡蛋"),2}}}};
}
}

RecipePage::RecipePage(QWidget *parent) : BasePage(parent) {
    setStyleSheet(QStringLiteral("QLineEdit#recipeSearch{border:1px solid #eee;border-radius:18px;padding:8px 16px;color:#555;} QFrame#recipeCard{background:white;border:1px solid #f0f0f0;border-radius:14px;} QLabel#recipeName{font-size:18px;font-weight:700;color:#2f302f;} QLabel#recipeDesc{color:#858585;} QLabel#recipeTag{background:#fff0f0;color:#f0445f;border-radius:10px;padding:3px 8px;font-size:11px;} QPushButton#cookButton{background:#ff2442;color:white;border:0;border-radius:15px;padding:7px 15px;font-weight:600;} QPushButton#cookButton:hover{background:#e51d39;}"));
    auto *root = new QVBoxLayout(this); root->setContentsMargins(30,26,30,26); root->setSpacing(14);
    auto *titleRow = new QHBoxLayout; auto *title = new QLabel(QStringLiteral("发现好菜"), this); title->setObjectName("pageTitle"); titleRow->addWidget(title); titleRow->addStretch(); m_searchEdit = new QLineEdit(this); m_searchEdit->setObjectName("recipeSearch"); m_searchEdit->setPlaceholderText(QStringLiteral("搜索菜谱或食材")); m_searchEdit->setMaximumWidth(230); titleRow->addWidget(m_searchEdit); root->addLayout(titleRow);
    auto *subtitle = new QLabel(QStringLiteral("根据你的库存，优先推荐适合现在烹饪的菜谱"), this); subtitle->setStyleSheet(QStringLiteral("color:#888;font-size:13px;")); root->addWidget(subtitle);
    m_scrollArea = new QScrollArea(this); m_scrollArea->setWidgetResizable(true); m_scrollArea->setFrameShape(QFrame::NoFrame); auto *container = new QWidget; m_cardsLayout = new QGridLayout(container); m_cardsLayout->setContentsMargins(2,6,8,6); m_cardsLayout->setHorizontalSpacing(16); m_cardsLayout->setVerticalSpacing(16); m_scrollArea->setWidget(container); root->addWidget(m_scrollArea,1);
    connect(m_searchEdit, &QLineEdit::textChanged, this, [this]{ refreshData(); }); refreshData();
}

void RecipePage::refreshData() {
    if (!m_cardsLayout) return;
    while (QLayoutItem *item = m_cardsLayout->takeAt(0)) { if (item->widget()) item->widget()->deleteLater(); delete item; }
    struct Candidate { int index; SimpleRecipe recipe; int matched; int score; bool expiring; bool canCook; QStringList tags; QStringList missing; };
    const auto inventory = DatabaseManager::listIngredients(); const QDate today = QDate::currentDate(); const QString keyword = m_searchEdit ? m_searchEdit->text().trimmed() : QString(); QList<Candidate> candidates;
    for (int i=0; i<recipes().size(); ++i) {
        const auto recipe = recipes().at(i); if (!keyword.isEmpty() && !recipe.name.contains(keyword, Qt::CaseInsensitive) && !recipe.description.contains(keyword, Qt::CaseInsensitive)) continue;
        Candidate candidate{i, recipe, 0, 0, false, true, {}, {}};
        for (const auto &need : recipe.needs) { candidate.tags << QStringLiteral("%1 %2").arg(need.name).arg(need.quantity); bool matched=false; for (const auto &item : inventory) if (item.name==need.name && item.quantity>=need.quantity) { matched=true; ++candidate.matched; candidate.score += 100; const int days=today.daysTo(item.expiryDate); if(days<=3){candidate.score+=30;candidate.expiring=true;} break; } if(!matched){candidate.canCook=false;candidate.missing<<need.name;} }
        candidates.append(candidate);
    }
    std::sort(candidates.begin(), candidates.end(), [](const Candidate &a, const Candidate &b) { if (a.score != b.score) return a.score > b.score; return a.recipe.name < b.recipe.name; });
    int cardIndex = 0;
    for (const auto &candidate : candidates) {
        const auto &recipe = candidate.recipe; const int matched=candidate.matched; const int score=candidate.score; const bool hasExpiring=candidate.expiring; const QStringList &tags=candidate.tags;
        auto *card = new QFrame; card->setObjectName("recipeCard"); card->setMinimumHeight(250); auto *cardLayout=new QVBoxLayout(card); cardLayout->setContentsMargins(0,0,0,12); cardLayout->setSpacing(8);
        auto *cover = new QLabel(recipe.emoji, card); cover->setAlignment(Qt::AlignCenter); cover->setMinimumHeight(92); cover->setStyleSheet(QStringLiteral("background:%1;border-top-left-radius:14px;border-top-right-radius:14px;font-size:48px;").arg(recipe.color)); cardLayout->addWidget(cover);
        auto *body = new QVBoxLayout; body->setContentsMargins(14,0,14,0); auto *name = new QLabel(recipe.name,card); name->setObjectName("recipeName"); body->addWidget(name); auto *desc=new QLabel(recipe.description,card);desc->setObjectName("recipeDesc");body->addWidget(desc);
        auto *tagRow=new QHBoxLayout; for(const auto &tag:tags){auto *label=new QLabel(tag,card);label->setObjectName("recipeTag");tagRow->addWidget(label);}tagRow->addStretch();body->addLayout(tagRow);
        const QString availability = candidate.canCook ? QStringLiteral("可制作") : QStringLiteral("缺少：%1").arg(candidate.missing.join(QStringLiteral("、")));
        auto *info=new QLabel(QStringLiteral("匹配 %1/%2 · 推荐分 %3 · %4%5").arg(matched).arg(recipe.needs.size()).arg(score).arg(availability).arg(hasExpiring?QStringLiteral(" · 临期优先"):QString()),card);info->setStyleSheet(QStringLiteral("color:%1;font-size:12px;").arg(candidate.canCook ? (hasExpiring?QStringLiteral("#f0445f"):QStringLiteral("#3d8b70")) : QStringLiteral("#999")));body->addWidget(info);
        auto *bottom=new QHBoxLayout; auto *steps=new QPushButton(QStringLiteral("查看做法"),card);steps->setFlat(true);steps->setStyleSheet(QStringLiteral("color:#777;border:0;"));auto *xhs=new QPushButton(QStringLiteral("小红书"),card);xhs->setFlat(true);xhs->setStyleSheet(QStringLiteral("color:#d94b67;border:0;"));auto *bili=new QPushButton(QStringLiteral("B站"),card);bili->setFlat(true);bili->setStyleSheet(QStringLiteral("color:#4a87c7;border:0;"));auto *cook=new QPushButton(candidate.canCook?QStringLiteral("立即烹饪"):QStringLiteral("库存不足"),card);cook->setObjectName("cookButton");cook->setEnabled(candidate.canCook);if(!candidate.canCook)cook->setStyleSheet(QStringLiteral("background:#ddd;color:#999;border:0;border-radius:15px;padding:7px 15px;"));bottom->addWidget(steps);bottom->addWidget(xhs);bottom->addWidget(bili);bottom->addStretch();bottom->addWidget(cook);body->addLayout(bottom);cardLayout->addLayout(body);
        connect(steps,&QPushButton::clicked,this,[this,recipe]{QMessageBox::information(this,recipe.name,recipe.steps);}); connect(xhs,&QPushButton::clicked,this,[recipe]{QDesktopServices::openUrl(QUrl(recipe.xhsUrl));}); connect(bili,&QPushButton::clicked,this,[recipe]{QDesktopServices::openUrl(QUrl(recipe.bilibiliUrl));}); connect(cook,&QPushButton::clicked,this,[this,candidate]{cookRecipe(candidate.index);}); m_cardsLayout->addWidget(card,cardIndex/2,cardIndex%2); ++cardIndex;
    }
    if (cardIndex==0) { auto *empty=new QLabel(QStringLiteral("暂时没有匹配的菜谱，先去食材管理添加库存吧。"));empty->setAlignment(Qt::AlignCenter);empty->setStyleSheet(QStringLiteral("color:#999;padding:50px;"));m_cardsLayout->addWidget(empty,0,0,1,2); }
    m_cardsLayout->setColumnStretch(0,1); m_cardsLayout->setColumnStretch(1,1);
}

void RecipePage::cookRecipe(int index) {
    const auto recipe=recipes().at(index); const auto inventory=DatabaseManager::listIngredients();
    for(const auto &need:recipe.needs){bool enough=false;for(const auto &item:inventory)if(item.name==need.name&&item.quantity>=need.quantity){enough=true;break;}if(!enough){QMessageBox::warning(this,QStringLiteral("库存不足"),QStringLiteral("缺少或库存不足：%1").arg(need.name));return;}}
    for(const auto &need:recipe.needs)for(const auto &item:inventory)if(item.name==need.name){QString error;if(!DatabaseManager::recordConsumption(item.id,need.quantity,QStringLiteral("正常消耗"),&error)){QMessageBox::warning(this,QStringLiteral("操作失败"),error);return;}break;}
    QMessageBox::information(this,QStringLiteral("烹饪成功"),QStringLiteral("已完成“%1”，库存已扣减。 ").arg(recipe.name)); refreshData();
}
