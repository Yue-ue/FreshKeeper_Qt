#include "recipe_page.h"

#include "../ui/backdrop.h"

#include <algorithm>
#include <QAbstractItemView>
#include <QDate>
#include <QDesktopServices>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFrame>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QUrl>
#include <QVBoxLayout>
#include <QMouseEvent>
#include <QPixmap>
#include <QRegularExpression>
#include <functional>

#include "../database/database_manager.h"
#include "../ui/decor.h"
#include "../ui/ornament.h"
#include "../ui/feedback.h"
#include "../ui/family_food_safety.h"
#include "../dialogs/shopping_dialog.h"

namespace {
class ClickableFrame : public QFrame {
public:
    using Callback = std::function<void()>;
    explicit ClickableFrame(QWidget *parent=nullptr) : QFrame(parent) { setCursor(Qt::PointingHandCursor); }
    Callback clicked;
protected:
    void mousePressEvent(QMouseEvent *event) override { if (event->button()==Qt::LeftButton && clicked) clicked(); QFrame::mousePressEvent(event); }
};

struct Need { QString name; double quantity; QString unit = QStringLiteral("个"); };

double unitScale(const QString &unit) {
    if (unit == QStringLiteral("克") || unit == QStringLiteral("g")) return 1.0;
    if (unit == QStringLiteral("千克") || unit == QStringLiteral("公斤") || unit == QStringLiteral("kg")) return 1000.0;
    if (unit == QStringLiteral("斤")) return 500.0;
    return 0.0;
}

double stockRequirement(const Ingredient &item, const Need &need) {
    if (item.unit == need.unit) return need.quantity;
    const double from = unitScale(need.unit), to = unitScale(item.unit);
    return from > 0 && to > 0 ? need.quantity * from / to : -1.0;
}

bool usableStock(const Ingredient &item, const Need &need) {
    const double required = stockRequirement(item, need);
    return required > 0 && item.quantity + 1e-9 >= required && item.expiryDate.isValid()
        && item.expiryDate >= QDate::currentDate() && !item.archived;
}

// 番茄/西红柿等别名视为同一种食材
bool sameIngredient(const QString &stockName, const QString &needName) {
    return DatabaseManager::canonicalIngredientName(stockName) == DatabaseManager::canonicalIngredientName(needName);
}
struct SimpleRecipe { QString name; QString description; QString steps; QString icon; QString color; QString xhsUrl; QString bilibiliUrl; QList<Need> needs; QString category = QStringLiteral("家常菜"); QString difficulty = QStringLiteral("简单"); int minutes = 15; };

QList<SimpleRecipe> recipes() {
    return {{QStringLiteral("西红柿炒鸡蛋"), QStringLiteral("酸甜开胃的家常快手菜"), QStringLiteral("1. 西红柿顶部划十字，用热水浸泡后去皮切块。\n2. 鸡蛋打散，加少量盐搅匀。\n3. 热锅放油，鸡蛋炒至凝固后盛出。\n4. 放入西红柿炒出汤汁，加盐和少量糖。\n5. 鸡蛋回锅，翻炒均匀即可出锅。"), QStringLiteral(":/images/sprites/dish_tomato_egg_v3.png"), QStringLiteral("#ffe7e1"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E8%A5%BF%E7%BA%A2%E6%9F%BF%E7%82%92%E9%B8%A1%E8%9B%8B"), QStringLiteral("https://www.bilibili.com/video/BV1pKCgB3E8m/"), {{QStringLiteral("西红柿"),2},{QStringLiteral("鸡蛋"),2}}},
            {QStringLiteral("土豆牛肉"), QStringLiteral("软糯入味，适合午餐"), QStringLiteral("1. 牛肉切块，冷水下锅焯水。\n2. 土豆去皮切块，浸泡去除多余淀粉。\n3. 炒香葱姜和牛肉，加入生抽调味。\n4. 加热水炖煮约 40 分钟。\n5. 放入土豆继续炖至软烂，收汁出锅。"), QStringLiteral(":/images/sprites/dish_braised_meat.png"), QStringLiteral("#fffef9"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E5%9C%9F%E8%B1%86%E7%89%9B%E8%82%89"), QStringLiteral("https://www.bilibili.com/video/BV1of1aBwEYg/"), {{QStringLiteral("土豆"),2},{QStringLiteral("牛肉"),300,QStringLiteral("克")}}},
            {QStringLiteral("蔬菜沙拉"), QStringLiteral("清爽健康的低负担搭配"), QStringLiteral("1. 生菜、黄瓜和番茄洗净。\n2. 生菜撕成小片，黄瓜和番茄切块。\n3. 加入少量橄榄油、盐和黑胡椒。\n4. 轻轻拌匀后立即食用。"), QStringLiteral(":/images/sprites/dish_veggie_salad_v2.png"), QStringLiteral("#e3f4df"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E8%94%AC%E8%8F%9C%E6%B2%99%E6%8B%89"), QStringLiteral("https://search.bilibili.com/all?keyword=%E8%94%AC%E8%8F%9C%E6%B2%99%E6%8B%89"), {{QStringLiteral("生菜"),150,QStringLiteral("克")},{QStringLiteral("黄瓜"),1},{QStringLiteral("番茄"),1}}},
            {QStringLiteral("青椒肉丝"), QStringLiteral("下饭家常菜，简单又美味"), QStringLiteral("1. 猪肉切丝，加入生抽和淀粉腌制。\n2. 青椒洗净切丝。\n3. 热锅滑炒肉丝，变色后盛出。\n4. 青椒下锅炒至断生。\n5. 肉丝回锅，加入调味料快速翻炒。"), QStringLiteral(":/images/sprites/dish_green_pepper_stir_v2.png"), QStringLiteral("#e9e2f8"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E9%9D%92%E6%A4%92%E8%82%89%E4%B8%9D"), QStringLiteral("https://www.bilibili.com/video/BV11Pd3ByEie/"), {{QStringLiteral("青椒"),2},{QStringLiteral("猪肉"),200,QStringLiteral("克")}}},
            {QStringLiteral("番茄鸡蛋面"), QStringLiteral("一碗热乎乎的快手主食"), QStringLiteral("1. 番茄切块，鸡蛋打散。\n2. 番茄下锅炒出汤汁。\n3. 加水煮开，放入面条。\n4. 面条煮熟后淋入蛋液。\n5. 加盐调味，撒葱花出锅。"), QStringLiteral(":/images/sprites/dish_tomato_egg_noodles_v2.png"), QStringLiteral("#fffef9"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E7%95%AA%E8%8C%84%E9%B8%A1%E8%9B%8B%E9%9D%A2"), QStringLiteral("https://search.bilibili.com/all?keyword=%E7%95%AA%E8%8C%84%E9%B8%A1%E8%9B%8B%E9%9D%A2"), {{QStringLiteral("番茄"),2},{QStringLiteral("鸡蛋"),1},{QStringLiteral("面条"),200,QStringLiteral("克")}}},
            {QStringLiteral("鸡蛋羹"), QStringLiteral("软嫩细腻，适合早餐"), QStringLiteral("1. 鸡蛋打散，加入 1.5 倍温水。\n2. 加盐搅匀并过滤掉气泡。\n3. 盖上保鲜膜或盘子。\n4. 水开后小火蒸 10 分钟。\n5. 关火焖 5 分钟，淋生抽和香油。"), QStringLiteral(":/images/sprites/dish_egg_custard.png"), QStringLiteral("#fffef9"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E9%B8%A1%E8%9B%8B%E7%BE%B9"), QStringLiteral("https://www.bilibili.com/video/BV1mR4y117ak/"), {{QStringLiteral("鸡蛋"),2}}}};
}

QString categoryFor(int index) { const QStringList values = {QStringLiteral("家常菜"),QStringLiteral("家常菜"),QStringLiteral("低脂餐"),QStringLiteral("家常菜"),QStringLiteral("主食"),QStringLiteral("早餐")}; return values.value(index, QStringLiteral("家常菜")); }
QString difficultyFor(int index) { return index==1?QStringLiteral("中等"):QStringLiteral("简单"); }
int minutesFor(int index) { return index==1?45:(index==5?20:15); }
}

RecipePage::RecipePage(QWidget *parent) : BasePage(parent) {
    auto *outer = new QVBoxLayout(this);
    // 落在底图中央羊皮纸面板内沿（与其他页一致）
    const QRect inner = Backdrop::winRect(Backdrop::panelInner());
    outer->setContentsMargins(inner.left(), inner.top(),
                              Backdrop::WIN_W - inner.right(),
                              Backdrop::WIN_H - inner.bottom()); outer->setSpacing(0);
    m_innerStack = new QStackedWidget(this); outer->addWidget(m_innerStack, 1);
    auto *listPage = new QWidget(m_innerStack);
    auto *root = new QVBoxLayout(listPage);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(10);

    // Keep search/actions and filters inside one toolbar so the controls read as
    // a single unit instead of two unrelated rows floating over the backdrop.
    auto *toolbar = new QFrame(listPage);
    toolbar->setObjectName(QStringLiteral("recipeToolbar"));
    toolbar->setStyleSheet(QStringLiteral(
        "QFrame#recipeToolbar{background:rgba(255,250,236,235);border:1px solid #d8bd95;border-radius:14px;} "
        "QLabel#recipeFilterLabel{color:#6d4a33;font-size:14px;font-weight:600;background:transparent;}"));
    auto *toolbarLayout = new QVBoxLayout(toolbar);
    toolbarLayout->setContentsMargins(12, 10, 12, 10);
    toolbarLayout->setSpacing(8);

    auto *searchRow = new QHBoxLayout;
    searchRow->setSpacing(10);
    m_searchEdit = new QLineEdit(toolbar);
    m_searchEdit->setObjectName(QStringLiteral("recipeSearch"));
    m_searchEdit->setPlaceholderText(QStringLiteral("搜索菜谱或食材"));
    m_searchEdit->setMinimumHeight(40);
    auto *biliSearchButton = new QPushButton(QStringLiteral("B站搜视频"), toolbar);
    biliSearchButton->setObjectName(QStringLiteral("biliSearchButton"));
    biliSearchButton->setToolTip(QStringLiteral("在 Bilibili 搜索当前关键词的做菜视频"));
    biliSearchButton->setFixedSize(140, 40);
    biliSearchButton->setEnabled(false);
    auto *shoppingButton = new QPushButton(QStringLiteral("采购清单"), toolbar);
    shoppingButton->setObjectName(QStringLiteral("recipeShoppingButton"));
    shoppingButton->setProperty("role", "soft");
    shoppingButton->setFixedSize(132, 40);
    searchRow->addWidget(m_searchEdit, 1);
    searchRow->addWidget(biliSearchButton);
    searchRow->addWidget(shoppingButton);
    toolbarLayout->addLayout(searchRow);

    auto *filters = new QHBoxLayout;
    filters->setSpacing(9);
    auto *subtitle = new ChipLabel(QStringLiteral("按库存优先推荐"), toolbar);
    subtitle->setObjectName(QStringLiteral("noteChip"));
    filters->addWidget(subtitle);
    filters->addSpacing(8);
    auto *categoryLabel = new QLabel(QStringLiteral("分类"), toolbar);
    categoryLabel->setObjectName(QStringLiteral("recipeFilterLabel"));
    filters->addWidget(categoryLabel);
    m_categoryFilter = new QComboBox(toolbar);
    m_categoryFilter->addItems({QStringLiteral("全部"), QStringLiteral("家常菜"), QStringLiteral("低脂餐"), QStringLiteral("主食"), QStringLiteral("早餐")});
    m_categoryFilter->setFixedSize(150, 38);
    filters->addWidget(m_categoryFilter);
    auto *favoriteLabel = new QLabel(QStringLiteral("收藏"), toolbar);
    favoriteLabel->setObjectName(QStringLiteral("recipeFilterLabel"));
    filters->addWidget(favoriteLabel);
    m_favoriteFilter = new QComboBox(toolbar);
    m_favoriteFilter->addItems({QStringLiteral("全部菜谱"), QStringLiteral("只看收藏")});
    m_favoriteFilter->setFixedSize(156, 38);
    filters->addWidget(m_favoriteFilter);
    filters->addStretch(1);
    toolbarLayout->addLayout(filters);
    root->addWidget(toolbar);

    m_scrollArea = new QScrollArea(listPage); m_scrollArea->setWidgetResizable(true); m_scrollArea->setFrameShape(QFrame::NoFrame); auto *container = new QWidget; m_cardsLayout = new QGridLayout(container); m_cardsLayout->setContentsMargins(2,6,8,6); m_cardsLayout->setHorizontalSpacing(16); m_cardsLayout->setVerticalSpacing(12); m_scrollArea->setWidget(container); root->addWidget(m_scrollArea,1); m_innerStack->addWidget(listPage);
    connect(shoppingButton, &QPushButton::clicked, this, [this] { ShoppingDialog dialog(this); dialog.exec(); refreshData(); });
    connect(m_searchEdit, &QLineEdit::textChanged, this, [this, biliSearchButton](const QString &text){ refreshData(); biliSearchButton->setEnabled(!text.trimmed().isEmpty()); }); connect(biliSearchButton, &QPushButton::clicked, this, [this]{ const QString keyword = m_searchEdit->text().trimmed(); if (keyword.isEmpty()) return; const QString encoded = QString::fromUtf8(QUrl::toPercentEncoding(keyword)); QDesktopServices::openUrl(QUrl(QStringLiteral("https://search.bilibili.com/all?keyword=%1").arg(encoded))); }); connect(m_categoryFilter,&QComboBox::currentTextChanged,this,[this]{refreshData();}); connect(m_favoriteFilter,&QComboBox::currentTextChanged,this,[this]{refreshData();}); refreshData();
}

void RecipePage::refreshData() {
    if (!m_cardsLayout) return;
    while (QLayoutItem *item = m_cardsLayout->takeAt(0)) { if (item->widget()) item->widget()->deleteLater(); delete item; }
    struct Candidate { int index; SimpleRecipe recipe; int matched; int score; bool expiring; bool canCook; QStringList tags; QStringList missing; };
    const auto inventory = DatabaseManager::listIngredients(); const QDate today = QDate::currentDate(); const QString keyword = m_searchEdit ? m_searchEdit->text().trimmed() : QString(); QList<Candidate> candidates;
    const auto family = DatabaseManager::listFamilyPreferences();
    const auto conflicts = [&family](const SimpleRecipe &recipe) {
        QStringList ingredients; for (const auto &need : recipe.needs) ingredients.append(need.name);
        return !FamilyFoodSafety::conflictForHousehold(family, recipe.name, recipe.description, recipe.steps, ingredients).isEmpty();
    };
    for (int i=0; i<recipes().size(); ++i) {
        auto recipe = recipes().at(i); recipe.category=categoryFor(i); recipe.difficulty=difficultyFor(i); recipe.minutes=minutesFor(i); if (!keyword.isEmpty() && !recipe.name.contains(keyword, Qt::CaseInsensitive) && !recipe.description.contains(keyword, Qt::CaseInsensitive)) continue; if(m_categoryFilter&&m_categoryFilter->currentText()!=QStringLiteral("全部")&&recipe.category!=m_categoryFilter->currentText())continue; if(m_favoriteFilter&&m_favoriteFilter->currentText()==QStringLiteral("只看收藏")&&!DatabaseManager::isRecipeFavorite(i+1))continue; if (conflicts(recipe)) continue;
        Candidate candidate{i, recipe, 0, 0, false, true, {}, {}};
        for (const auto &need : recipe.needs) { candidate.tags << QStringLiteral("%1 %2 %3").arg(need.name).arg(need.quantity).arg(need.unit); bool matched=false; for (const auto &item : inventory) if (sameIngredient(item.name, need.name) && usableStock(item, need)) { matched=true; ++candidate.matched; candidate.score += 100; const int days=today.daysTo(item.expiryDate); if(days>=0 && days<=3){candidate.score+=30;candidate.expiring=true;} break; } if(!matched){candidate.canCook=false;candidate.missing<<need.name;} }
        candidates.append(candidate);
    }
    std::sort(candidates.begin(), candidates.end(), [](const Candidate &a, const Candidate &b) { if (a.score != b.score) return a.score > b.score; return a.recipe.name < b.recipe.name; });
    int cardIndex = 0;
    for (const auto &candidate : candidates) {
        const auto &recipe = candidate.recipe; const int matched=candidate.matched; const bool hasExpiring=candidate.expiring; const QStringList &tags=candidate.tags;
        // v6 · 单列大卡：图左文右，给内容留足呼吸空间
        auto *card = new ClickableFrame; card->setObjectName("recipeCard"); card->clicked=[this,candidate]{showRecipeDetail(candidate.index);};
        auto *cardLayout=new QHBoxLayout(card); cardLayout->setContentsMargins(10,8,12,8); cardLayout->setSpacing(10);
        auto *cover = new QLabel(card); cover->setAlignment(Qt::AlignCenter); cover->setFixedSize(46, 46);
        const QPixmap coverPix(recipe.icon);
        if (!coverPix.isNull()) cover->setPixmap(coverPix.scaled(40, 40, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        else cover->setText(recipe.icon);
        cover->setStyleSheet(QStringLiteral("background:%1;border-radius:8px;font-size:24px;").arg(recipe.color));
        cardLayout->addWidget(cover, 0, Qt::AlignTop);

        auto *body = new QVBoxLayout; body->setContentsMargins(0,0,0,0); body->setSpacing(4);
        auto *name = new QLabel(card);
        name->setTextFormat(Qt::RichText);
        name->setText(QStringLiteral("<span style=\"font-size:14px;font-weight:700;color:#4B392C;\">%1</span> <span style=\"color:#8B7460;font-size:11px;\"> · %2 · 约 %3 分钟</span>").arg(recipe.name, recipe.description).arg(recipe.minutes));
        name->setTextInteractionFlags(Qt::NoTextInteraction);
        body->addWidget(name);
        auto *tagRow=new QHBoxLayout; tagRow->setSpacing(4); for(const auto &tag:tags){auto *label=new QLabel(tag,card);label->setObjectName("recipeTag");tagRow->addWidget(label);}tagRow->addStretch();body->addLayout(tagRow);
        const QString availability = candidate.canCook ? QStringLiteral("可制作") : QStringLiteral("缺少：%1").arg(candidate.missing.join(QStringLiteral("、")));
        auto *info=new QLabel(QStringLiteral("匹配 %1/%2 · %3%4").arg(matched).arg(recipe.needs.size()).arg(availability).arg(hasExpiring?QStringLiteral(" · 临期优先"):QString()),card);info->setStyleSheet(QStringLiteral("color:%1;font-size:12px;").arg(candidate.canCook ? (hasExpiring?QStringLiteral("#C4553B"):QStringLiteral("#5A7C44")) : QStringLiteral("#8B7460")));body->addWidget(info);
        cardLayout->addLayout(body, 1);

        auto *side=new QVBoxLayout; side->setContentsMargins(0,0,0,0); side->setSpacing(4);
        auto *favorite=new QPushButton(DatabaseManager::isRecipeFavorite(candidate.index+1)?QStringLiteral("♥ 已收藏"):QStringLiteral("♡ 收藏"),card);favorite->setFlat(true);favorite->setStyleSheet(QStringLiteral("color:#C4553B;border:0;"));
        auto *cook=new QPushButton(candidate.canCook?QStringLiteral("立即烹饪"):QStringLiteral("库存不足"),card);cook->setObjectName("cookButton");cook->setEnabled(candidate.canCook);
        side->addWidget(cook);
        if (!candidate.canCook) {
            auto *buy = new QPushButton(QStringLiteral("缺料加入采购"), card);
            side->addWidget(buy);
            connect(buy, &QPushButton::clicked, this, [this, candidate] {
                bool readOk = false;
                const auto inventory = DatabaseManager::listIngredients({}, false, &readOk);
                if (!readOk) { Feedback::show(this, QStringLiteral("读取库存失败"), DatabaseManager::lastError(), Feedback::Kind::Warning); return; }
                int added = 0;
                for (const auto &need : candidate.recipe.needs) {
                    double available = 0;
                    for (const auto &item : inventory) {
                        if (!sameIngredient(item.name, need.name) || !item.expiryDate.isValid() || item.expiryDate < QDate::currentDate()) continue;
                        const double required = stockRequirement(item, need);
                        if (required > 0) available = qMax(available, item.quantity * need.quantity / required);
                    }
                    if (available + 1e-9 >= need.quantity) continue;
                    ShoppingItem item; item.name = need.name; item.quantity = need.quantity - available; item.unit = need.unit; item.source = candidate.recipe.name;
                    QString error;
                    if (!DatabaseManager::saveShoppingItem(item, &error)) { Feedback::show(this, QStringLiteral("加入采购失败"), error + QStringLiteral("；此前已保存的条目仍保留在清单中。"), Feedback::Kind::Warning); return; }
                    ++added;
                }
                Feedback::show(this, QStringLiteral("采购清单已更新"), QStringLiteral("已加入%1项缺料，同名同单位待购项不会重复累加。可从页面上方打开采购清单。").arg(added), Feedback::Kind::Success);
            });
        }
        side->addWidget(favorite); side->addStretch();
        cardLayout->addLayout(side);
        connect(favorite,&QPushButton::clicked,this,[this,candidate]{DatabaseManager::setRecipeFavorite(candidate.index+1,!DatabaseManager::isRecipeFavorite(candidate.index+1));refreshData();}); connect(cook,&QPushButton::clicked,this,[this,candidate]{cookRecipe(candidate.index);}); m_cardsLayout->addWidget(card,cardIndex,0); ++cardIndex;
    }
    if (cardIndex==0) { auto *empty=new QLabel(QStringLiteral("暂时没有匹配的菜谱，先去食材管理添加库存吧。"));empty->setAlignment(Qt::AlignCenter);empty->setStyleSheet(QStringLiteral("color:#8B7460;padding:50px;"));m_cardsLayout->addWidget(empty,0,0); }
    m_cardsLayout->setColumnStretch(0,1);
}

void RecipePage::showRecipeDetail(int index) {
    auto recipe = recipes().at(index); recipe.category=categoryFor(index); recipe.difficulty=difficultyFor(index); recipe.minutes=minutesFor(index); const auto inventory = DatabaseManager::listIngredients();
    auto *page = new QWidget(m_innerStack);
    // v6 · 详情页整体放进滚动区：内容超高时滚动，不再互相叠压
    auto *pageOuter = new QVBoxLayout(page); pageOuter->setContentsMargins(0,0,0,0);
    auto *scroll = new QScrollArea(page); scroll->setWidgetResizable(true); scroll->setFrameShape(QFrame::NoFrame);
    scroll->setStyleSheet(QStringLiteral("QScrollArea,QScrollArea>QWidget>QWidget{background:transparent;}"));
    auto *body = new QWidget; auto *layout = new QVBoxLayout(body); layout->setContentsMargins(20,14,20,14); layout->setSpacing(8);
    scroll->setWidget(body); pageOuter->addWidget(scroll);
    auto *top = new QHBoxLayout; auto *back = new QPushButton(QStringLiteral("← 返回菜谱列表"), page); back->setObjectName(QStringLiteral("detailBack")); auto *pageTitle = new QLabel(QStringLiteral("菜谱详情"), page); pageTitle->setObjectName(QStringLiteral("pageTitle")); top->addWidget(pageTitle); top->addStretch(); top->addWidget(back); layout->addLayout(top);
    auto *header = new QFrame(page); header->setStyleSheet(QStringLiteral("QFrame{background:%1;border-radius:14px;}").arg(recipe.color)); auto *headerLayout=new QHBoxLayout(header); headerLayout->setContentsMargins(14,10,14,10); auto *emoji=new QLabel(page);emoji->setAlignment(Qt::AlignCenter);{const QPixmap headPix(recipe.icon);if(!headPix.isNull())emoji->setPixmap(headPix.scaled(46,46,Qt::KeepAspectRatio,Qt::SmoothTransformation));else emoji->setText(recipe.icon);}auto *headerText=new QVBoxLayout;auto *title=new QLabel(recipe.name,page);title->setStyleSheet(QStringLiteral("font-size:20px;font-weight:700;color:#4B392C;"));auto *meta=new QLabel(QStringLiteral("%1  ·  %2  ·  约 %3 分钟").arg(recipe.category).arg(recipe.difficulty).arg(recipe.minutes),page);meta->setStyleSheet(QStringLiteral("color:#8B7460;font-size:12px;"));headerText->addWidget(title);headerText->addWidget(meta);headerLayout->addWidget(emoji);headerLayout->addLayout(headerText);headerLayout->addStretch();layout->addWidget(header);
    QStringList ingredientNames; for (const auto &need : recipe.needs) ingredientNames.append(need.name);
    const QString conflict = FamilyFoodSafety::conflictForHousehold(DatabaseManager::listFamilyPreferences(), recipe.name, recipe.description, recipe.steps, ingredientNames);
    if (!conflict.isEmpty()) { auto *risk = new QLabel(QStringLiteral("家庭偏好冲突：%1。该菜谱已禁止烹饪，请检查家人过敏与忌口信息。\n如为误判，请先修正家庭偏好记录。 ").arg(conflict), page); risk->setWordWrap(true); risk->setStyleSheet(QStringLiteral("color:#8D2F20;background:#FFF0E9;border:1px solid #D98A70;border-radius:8px;padding:10px;font-weight:600;")); layout->addWidget(risk); }
    auto *desc = new QLabel(recipe.description, page); desc->setWordWrap(true); desc->setStyleSheet(QStringLiteral("color:#6D4A33;padding:2px 4px;")); layout->addWidget(desc);
    auto *materialsTitle = new QLabel(QStringLiteral("用料清单"), page); materialsTitle->setObjectName(QStringLiteral("sectionTitle")); layout->addWidget(materialsTitle);
    auto *materials = new QListWidget(page); materials->setSelectionMode(QAbstractItemView::NoSelection); materials->setFocusPolicy(Qt::NoFocus); materials->setAttribute(Qt::WA_TransparentForMouseEvents); for (const auto &need : recipe.needs) { bool enough=false; QString stock; for (const auto &item:inventory) if(sameIngredient(item.name, need.name)){stock=QStringLiteral("库存 %1 %2").arg(item.quantity).arg(item.unit); enough=usableStock(item, need); break;} auto *row=new QListWidgetItem(QStringLiteral("%1     需要 %2 %3     ·     %4").arg(need.name).arg(need.quantity).arg(need.unit).arg(stock.isEmpty()?QStringLiteral("未录入或单位不兼容"):stock)); row->setFlags(row->flags() & ~Qt::ItemIsSelectable); row->setForeground(enough?QColor("#5A7C44"):QColor("#C4553B")); materials->addItem(row); } {/* QSS 给 ::item 加了 10px 上下 padding + 1px 底边框，实测单行约 38px；sizeHint 会低估 */
 int listH = materials->count() * 38 + 16;
 materials->setFixedHeight(std::min(132, std::max(56, listH)));} layout->addWidget(materials);
    auto *stepsTitle = new QLabel(QStringLiteral("制作步骤"), page); stepsTitle->setObjectName(QStringLiteral("sectionTitle")); layout->addWidget(stepsTitle);
    auto *steps = new QLabel(recipe.steps, page); steps->setWordWrap(true); steps->setObjectName(QStringLiteral("recipeStepsCard")); layout->addWidget(steps);
    auto *tips = new QLabel(QStringLiteral("小贴士：根据个人口味调整盐、油和调味料用量。"), page); tips->setWordWrap(true); tips->setStyleSheet(QStringLiteral("color:#8B7460;padding:4px;")); layout->addWidget(tips);
    bool canCook = conflict.isEmpty(); for (const auto &need : recipe.needs) { bool enough = false; for (const auto &item : inventory) if (sameIngredient(item.name, need.name) && usableStock(item, need)) { enough = true; break; } if (!enough) { canCook = false; break; } }
    auto *buttons = new QHBoxLayout; auto *favorite = new QPushButton(DatabaseManager::isRecipeFavorite(index+1)?QStringLiteral("♥ 取消收藏"):QStringLiteral("♡ 收藏"), page); auto *xhs = new QPushButton(QStringLiteral("小红书图文"), page); auto *bili = new QPushButton(QStringLiteral("Bilibili 视频"), page); auto *cook = new QPushButton(canCook ? QStringLiteral("立即烹饪") : QStringLiteral("库存不足"), page); cook->setObjectName("cookButton"); cook->setEnabled(canCook); xhs->setStyleSheet(QStringLiteral("color:#C4553B;font-weight:600;padding:8px 12px;")); bili->setStyleSheet(QStringLiteral("color:#6D4A33;font-weight:600;padding:8px 12px;")); buttons->addWidget(favorite); buttons->addWidget(xhs); buttons->addWidget(bili); buttons->addStretch(); buttons->addWidget(cook); layout->addLayout(buttons);
    m_innerStack->addWidget(page); m_innerStack->setCurrentWidget(page);
    connect(back, &QPushButton::clicked, this, &RecipePage::showRecipeList);
    connect(favorite,&QPushButton::clicked,this,[favorite,index]{const bool next=!DatabaseManager::isRecipeFavorite(index+1);DatabaseManager::setRecipeFavorite(index+1,next);favorite->setText(next?QStringLiteral("♥ 取消收藏"):QStringLiteral("♡ 收藏"));}); connect(xhs,&QPushButton::clicked,this,[recipe]{QDesktopServices::openUrl(QUrl(recipe.xhsUrl));}); connect(bili,&QPushButton::clicked,this,[recipe]{QDesktopServices::openUrl(QUrl(recipe.bilibiliUrl));}); connect(cook,&QPushButton::clicked,this,[this,index]{cookRecipe(index); showRecipeList();});
}

void RecipePage::showRecipeList() {
    m_innerStack->setCurrentIndex(0);
    while (m_innerStack->count() > 1) { QWidget *page = m_innerStack->widget(1); m_innerStack->removeWidget(page); page->deleteLater(); }
    refreshData();
}

void RecipePage::cookRecipe(int index) {
    const auto recipe=recipes().at(index); const auto inventory=DatabaseManager::listIngredients();
    QStringList ingredientNames; for (const auto &need : recipe.needs) ingredientNames.append(need.name);
    const QString conflict = FamilyFoodSafety::conflictForHousehold(DatabaseManager::listFamilyPreferences(), recipe.name, recipe.description, recipe.steps, ingredientNames);
    if (!conflict.isEmpty()) { Feedback::show(this, QStringLiteral("家庭偏好冲突"), conflict + QStringLiteral("；请先检查家庭偏好。"), Feedback::Kind::Warning); return; }
    QList<QPair<int, double>> consumed;
    for(const auto &need:recipe.needs){bool enough=false;for(const auto &item:inventory)if(sameIngredient(item.name, need.name)&&usableStock(item, need)){consumed.append(qMakePair(item.id,stockRequirement(item, need)));enough=true;break;}if(!enough){Feedback::show(this,QStringLiteral("库存不足"),QStringLiteral("缺少有效库存或单位不匹配：%1").arg(need.name), Feedback::Kind::Warning);return;}}
    QStringList deductions;
    for (const auto &entry : consumed) for (const auto &item : inventory) if (item.id == entry.first)
        deductions << QStringLiteral("%1：%2 %3").arg(item.name).arg(entry.second, 0, 'g', 12).arg(item.unit);
    if (!Feedback::confirm(this, QStringLiteral("确认烹饪"), QStringLiteral("完成“%1”将扣减：\n%2\n调料请另行核实，过期库存不参与扣减。").arg(recipe.name, deductions.join(QLatin1Char('\n'))))) return;
    QString error;
    if (!DatabaseManager::recordRecipeConsumption(consumed, &error, recipe.name)) { Feedback::show(this, QStringLiteral("操作失败"), error, Feedback::Kind::Warning); return; }
    Feedback::show(this,QStringLiteral("烹饪成功"),QStringLiteral("已完成“%1”，库存已扣减。 ").arg(recipe.name), Feedback::Kind::Success); refreshData();
}

