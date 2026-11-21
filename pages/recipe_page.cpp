#include "recipe_page.h"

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
#include <functional>

#include "../database/database_manager.h"
#include "../ui/feedback.h"

namespace {
class ClickableFrame : public QFrame {
public:
    using Callback = std::function<void()>;
    explicit ClickableFrame(QWidget *parent=nullptr) : QFrame(parent) { setCursor(Qt::PointingHandCursor); }
    Callback clicked;
protected:
    void mousePressEvent(QMouseEvent *event) override { if (event->button()==Qt::LeftButton && clicked) clicked(); QFrame::mousePressEvent(event); }
};

struct Need { QString name; double quantity; };

// 番茄/西红柿等别名视为同一种食材
bool sameIngredient(const QString &stockName, const QString &needName) {
    return DatabaseManager::canonicalIngredientName(stockName) == DatabaseManager::canonicalIngredientName(needName);
}
struct SimpleRecipe { QString name; QString description; QString steps; QString emoji; QString color; QString xhsUrl; QString bilibiliUrl; QList<Need> needs; QString category = QStringLiteral("家常菜"); QString difficulty = QStringLiteral("简单"); int minutes = 15; };

QList<SimpleRecipe> recipes() {
    return {{QStringLiteral("西红柿炒鸡蛋"), QStringLiteral("酸甜开胃的家常快手菜"), QStringLiteral("1. 西红柿顶部划十字，用热水浸泡后去皮切块。\n2. 鸡蛋打散，加少量盐搅匀。\n3. 热锅放油，鸡蛋炒至凝固后盛出。\n4. 放入西红柿炒出汤汁，加盐和少量糖。\n5. 鸡蛋回锅，翻炒均匀即可出锅。"), QStringLiteral("🍅"), QStringLiteral("#ffe7e1"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E8%A5%BF%E7%BA%A2%E6%9F%BF%E7%82%92%E9%B8%A1%E8%9B%8B"), QStringLiteral("https://www.bilibili.com/video/BV1pKCgB3E8m/"), {{QStringLiteral("西红柿"),2},{QStringLiteral("鸡蛋"),2}}},
            {QStringLiteral("土豆牛肉"), QStringLiteral("软糯入味，适合午餐"), QStringLiteral("1. 牛肉切块，冷水下锅焯水。\n2. 土豆去皮切块，浸泡去除多余淀粉。\n3. 炒香葱姜和牛肉，加入生抽调味。\n4. 加热水炖煮约 40 分钟。\n5. 放入土豆继续炖至软烂，收汁出锅。"), QStringLiteral("🥔"), QStringLiteral("#fffef9"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E5%9C%9F%E8%B1%86%E7%89%9B%E8%82%89"), QStringLiteral("https://www.bilibili.com/video/BV1of1aBwEYg/"), {{QStringLiteral("土豆"),2},{QStringLiteral("牛肉"),1}}},
            {QStringLiteral("蔬菜沙拉"), QStringLiteral("清爽健康的低负担搭配"), QStringLiteral("1. 生菜、黄瓜和番茄洗净。\n2. 生菜撕成小片，黄瓜和番茄切块。\n3. 加入少量橄榄油、盐和黑胡椒。\n4. 轻轻拌匀后立即食用。"), QStringLiteral("🥗"), QStringLiteral("#e3f4df"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E8%94%AC%E8%8F%9C%E6%B2%99%E6%8B%89"), QStringLiteral("https://search.bilibili.com/all?keyword=%E8%94%AC%E8%8F%9C%E6%B2%99%E6%8B%89"), {{QStringLiteral("生菜"),1},{QStringLiteral("黄瓜"),1},{QStringLiteral("番茄"),1}}},
            {QStringLiteral("青椒肉丝"), QStringLiteral("下饭家常菜，简单又美味"), QStringLiteral("1. 猪肉切丝，加入生抽和淀粉腌制。\n2. 青椒洗净切丝。\n3. 热锅滑炒肉丝，变色后盛出。\n4. 青椒下锅炒至断生。\n5. 肉丝回锅，加入调味料快速翻炒。"), QStringLiteral("🌶️"), QStringLiteral("#e9e2f8"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E9%9D%92%E6%A4%92%E8%82%89%E4%B8%9D"), QStringLiteral("https://www.bilibili.com/video/BV11Pd3ByEie/"), {{QStringLiteral("青椒"),2},{QStringLiteral("猪肉"),1}}},
            {QStringLiteral("番茄鸡蛋面"), QStringLiteral("一碗热乎乎的快手主食"), QStringLiteral("1. 番茄切块，鸡蛋打散。\n2. 番茄下锅炒出汤汁。\n3. 加水煮开，放入面条。\n4. 面条煮熟后淋入蛋液。\n5. 加盐调味，撒葱花出锅。"), QStringLiteral("🍜"), QStringLiteral("#fffef9"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E7%95%AA%E8%8C%84%E9%B8%A1%E8%9B%8B%E9%9D%A2"), QStringLiteral("https://search.bilibili.com/all?keyword=%E7%95%AA%E8%8C%84%E9%B8%A1%E8%9B%8B%E9%9D%A2"), {{QStringLiteral("番茄"),2},{QStringLiteral("鸡蛋"),1},{QStringLiteral("面条"),1}}},
            {QStringLiteral("鸡蛋羹"), QStringLiteral("软嫩细腻，适合早餐"), QStringLiteral("1. 鸡蛋打散，加入 1.5 倍温水。\n2. 加盐搅匀并过滤掉气泡。\n3. 盖上保鲜膜或盘子。\n4. 水开后小火蒸 10 分钟。\n5. 关火焖 5 分钟，淋生抽和香油。"), QStringLiteral("🥚"), QStringLiteral("#fffef9"), QStringLiteral("https://www.xiaohongshu.com/search_result?keyword=%E9%B8%A1%E8%9B%8B%E7%BE%B9"), QStringLiteral("https://www.bilibili.com/video/BV1mR4y117ak/"), {{QStringLiteral("鸡蛋"),2}}}};
}

QString categoryFor(int index) { const QStringList values = {QStringLiteral("家常菜"),QStringLiteral("家常菜"),QStringLiteral("低脂餐"),QStringLiteral("家常菜"),QStringLiteral("主食"),QStringLiteral("早餐")}; return values.value(index, QStringLiteral("家常菜")); }
QString difficultyFor(int index) { return index==1?QStringLiteral("中等"):QStringLiteral("简单"); }
int minutesFor(int index) { return index==1?45:(index==5?20:15); }
}

RecipePage::RecipePage(QWidget *parent) : BasePage(parent) {
    setStyleSheet(QStringLiteral("QLineEdit#recipeSearch{border:1px solid #eee;border-radius:18px;padding:8px 16px;color:#555;} QPushButton#biliSearchButton{background:#e7f1ff;color:#3675b5;border:1px solid #c6dcf5;border-radius:18px;padding:8px 14px;font-weight:600;} QPushButton#biliSearchButton:hover{background:#d7e9ff;} QPushButton#biliSearchButton:disabled{background:#f0f0f0;color:#aaa;border-color:#e5e5e5;} QFrame#recipeCard{background:white;border:1px solid #f0f0f0;border-radius:14px;} QLabel#recipeName{font-size:18px;font-weight:700;color:#2f302f;} QLabel#recipeDesc{color:#858585;} QLabel#recipeTag{background:#fff0f0;color:#f0445f;border-radius:10px;padding:3px 8px;font-size:11px;} QPushButton#cookButton{background:#ff2442;color:white;border:0;border-radius:15px;padding:7px 15px;font-weight:600;} QPushButton#cookButton:hover{background:#e51d39;}"));
    auto *outer = new QVBoxLayout(this); outer->setContentsMargins(0,0,0,0); outer->setSpacing(0);
    m_innerStack = new QStackedWidget(this); outer->addWidget(m_innerStack, 1);
    auto *listPage = new QWidget(m_innerStack);
    auto *root = new QVBoxLayout(listPage); root->setContentsMargins(30,26,30,26); root->setSpacing(14);
    auto *titleRow = new QHBoxLayout; auto *title = new QLabel(QStringLiteral("发现好菜"), this); title->setObjectName("pageTitle"); titleRow->addWidget(title); titleRow->addStretch(); m_searchEdit = new QLineEdit(this); m_searchEdit->setObjectName("recipeSearch"); m_searchEdit->setPlaceholderText(QStringLiteral("搜索菜谱或食材")); m_searchEdit->setMaximumWidth(230); titleRow->addWidget(m_searchEdit); auto *biliSearchButton = new QPushButton(QStringLiteral("B站搜视频"), this); biliSearchButton->setObjectName("biliSearchButton"); biliSearchButton->setToolTip(QStringLiteral("在 Bilibili 搜索当前关键词的做菜视频")); biliSearchButton->setEnabled(false); titleRow->addWidget(biliSearchButton); root->addLayout(titleRow);
    auto *subtitle = new QLabel(QStringLiteral("根据你的库存，优先推荐适合现在烹饪的菜谱"), this); subtitle->setStyleSheet(QStringLiteral("color:#888;font-size:13px;")); root->addWidget(subtitle);
    auto *filters = new QHBoxLayout; filters->addWidget(new QLabel(QStringLiteral("分类"), this)); m_categoryFilter=new QComboBox(this); m_categoryFilter->addItems({QStringLiteral("全部"),QStringLiteral("家常菜"),QStringLiteral("低脂餐"),QStringLiteral("主食"),QStringLiteral("早餐")}); filters->addWidget(m_categoryFilter); filters->addWidget(new QLabel(QStringLiteral("收藏"), this)); m_favoriteFilter=new QComboBox(this); m_favoriteFilter->addItems({QStringLiteral("全部菜谱"),QStringLiteral("只看收藏")}); filters->addWidget(m_favoriteFilter); filters->addStretch(); root->addLayout(filters);
    m_scrollArea = new QScrollArea(listPage); m_scrollArea->setWidgetResizable(true); m_scrollArea->setFrameShape(QFrame::NoFrame); auto *container = new QWidget; m_cardsLayout = new QGridLayout(container); m_cardsLayout->setContentsMargins(2,6,8,6); m_cardsLayout->setHorizontalSpacing(16); m_cardsLayout->setVerticalSpacing(16); m_scrollArea->setWidget(container); root->addWidget(m_scrollArea,1); m_innerStack->addWidget(listPage);
    connect(m_searchEdit, &QLineEdit::textChanged, this, [this, biliSearchButton](const QString &text){ refreshData(); biliSearchButton->setEnabled(!text.trimmed().isEmpty()); }); connect(biliSearchButton, &QPushButton::clicked, this, [this]{ const QString keyword = m_searchEdit->text().trimmed(); if (keyword.isEmpty()) return; const QString encoded = QString::fromUtf8(QUrl::toPercentEncoding(keyword)); QDesktopServices::openUrl(QUrl(QStringLiteral("https://search.bilibili.com/all?keyword=%1").arg(encoded))); }); connect(m_categoryFilter,&QComboBox::currentTextChanged,this,[this]{refreshData();}); connect(m_favoriteFilter,&QComboBox::currentTextChanged,this,[this]{refreshData();}); refreshData();
}

void RecipePage::refreshData() {
    if (!m_cardsLayout) return;
    while (QLayoutItem *item = m_cardsLayout->takeAt(0)) { if (item->widget()) item->widget()->deleteLater(); delete item; }
    struct Candidate { int index; SimpleRecipe recipe; int matched; int score; bool expiring; bool canCook; QStringList tags; QStringList missing; };
    const auto inventory = DatabaseManager::listIngredients(); const QDate today = QDate::currentDate(); const QString keyword = m_searchEdit ? m_searchEdit->text().trimmed() : QString(); QList<Candidate> candidates;
    for (int i=0; i<recipes().size(); ++i) {
        auto recipe = recipes().at(i); recipe.category=categoryFor(i); recipe.difficulty=difficultyFor(i); recipe.minutes=minutesFor(i); if (!keyword.isEmpty() && !recipe.name.contains(keyword, Qt::CaseInsensitive) && !recipe.description.contains(keyword, Qt::CaseInsensitive)) continue; if(m_categoryFilter&&m_categoryFilter->currentText()!=QStringLiteral("全部")&&recipe.category!=m_categoryFilter->currentText())continue; if(m_favoriteFilter&&m_favoriteFilter->currentText()==QStringLiteral("只看收藏")&&!DatabaseManager::isRecipeFavorite(i+1))continue;
        Candidate candidate{i, recipe, 0, 0, false, true, {}, {}};
        for (const auto &need : recipe.needs) { candidate.tags << QStringLiteral("%1 %2").arg(need.name).arg(need.quantity); bool matched=false; for (const auto &item : inventory) if (sameIngredient(item.name, need.name) && item.quantity>=need.quantity) { matched=true; ++candidate.matched; candidate.score += 100; const int days=today.daysTo(item.expiryDate); if(days<=3){candidate.score+=30;candidate.expiring=true;} break; } if(!matched){candidate.canCook=false;candidate.missing<<need.name;} }
        candidates.append(candidate);
    }
    std::sort(candidates.begin(), candidates.end(), [](const Candidate &a, const Candidate &b) { if (a.score != b.score) return a.score > b.score; return a.recipe.name < b.recipe.name; });
    int cardIndex = 0;
    for (const auto &candidate : candidates) {
        const auto &recipe = candidate.recipe; const int matched=candidate.matched; const int score=candidate.score; const bool hasExpiring=candidate.expiring; const QStringList &tags=candidate.tags;
        auto *card = new ClickableFrame; card->setObjectName("recipeCard"); card->setMinimumHeight(250); card->clicked=[this,candidate]{showRecipeDetail(candidate.index);}; auto *cardLayout=new QVBoxLayout(card); cardLayout->setContentsMargins(0,0,0,12); cardLayout->setSpacing(8);
        auto *cover = new QLabel(recipe.emoji, card); cover->setAlignment(Qt::AlignCenter); cover->setMinimumHeight(92); cover->setStyleSheet(QStringLiteral("background:%1;border-top-left-radius:14px;border-top-right-radius:14px;font-size:48px;").arg(recipe.color)); cardLayout->addWidget(cover);
        auto *body = new QVBoxLayout; body->setContentsMargins(14,0,14,0); auto *name = new QLabel(recipe.name,card); name->setObjectName("recipeName"); body->addWidget(name); auto *desc=new QLabel(recipe.description,card);desc->setObjectName("recipeDesc");body->addWidget(desc);
        auto *tagRow=new QHBoxLayout; for(const auto &tag:tags){auto *label=new QLabel(tag,card);label->setObjectName("recipeTag");tagRow->addWidget(label);}tagRow->addStretch();body->addLayout(tagRow);
        const QString availability = candidate.canCook ? QStringLiteral("可制作") : QStringLiteral("缺少：%1").arg(candidate.missing.join(QStringLiteral("、")));
        auto *info=new QLabel(QStringLiteral("匹配 %1/%2 · 推荐分 %3 · %4%5").arg(matched).arg(recipe.needs.size()).arg(score).arg(availability).arg(hasExpiring?QStringLiteral(" · 临期优先"):QString()),card);info->setStyleSheet(QStringLiteral("color:%1;font-size:12px;").arg(candidate.canCook ? (hasExpiring?QStringLiteral("#f0445f"):QStringLiteral("#3d8b70")) : QStringLiteral("#999")));body->addWidget(info);
        auto *bottom=new QHBoxLayout; auto *steps=new QPushButton(QStringLiteral("查看详情"),card);steps->setFlat(true);steps->setStyleSheet(QStringLiteral("color:#777;border:0;"));auto *favorite=new QPushButton(DatabaseManager::isRecipeFavorite(candidate.index+1)?QStringLiteral("♥ 已收藏"):QStringLiteral("♡ 收藏"),card);favorite->setFlat(true);favorite->setStyleSheet(QStringLiteral("color:#d94b67;border:0;"));auto *cook=new QPushButton(candidate.canCook?QStringLiteral("立即烹饪"):QStringLiteral("库存不足"),card);cook->setObjectName("cookButton");cook->setEnabled(candidate.canCook);if(!candidate.canCook)cook->setStyleSheet(QStringLiteral("background:#ddd;color:#999;border:0;border-radius:15px;padding:7px 15px;"));bottom->addWidget(steps);bottom->addWidget(favorite);bottom->addStretch();bottom->addWidget(cook);body->addLayout(bottom);cardLayout->addLayout(body);
        connect(steps,&QPushButton::clicked,this,[this,candidate]{showRecipeDetail(candidate.index);}); connect(favorite,&QPushButton::clicked,this,[this,candidate]{DatabaseManager::setRecipeFavorite(candidate.index+1,!DatabaseManager::isRecipeFavorite(candidate.index+1));refreshData();}); connect(cook,&QPushButton::clicked,this,[this,candidate]{cookRecipe(candidate.index);}); m_cardsLayout->addWidget(card,cardIndex/2,cardIndex%2); ++cardIndex;
    }
    if (cardIndex==0) { auto *empty=new QLabel(QStringLiteral("暂时没有匹配的菜谱，先去食材管理添加库存吧。"));empty->setAlignment(Qt::AlignCenter);empty->setStyleSheet(QStringLiteral("color:#999;padding:50px;"));m_cardsLayout->addWidget(empty,0,0,1,2); }
    m_cardsLayout->setColumnStretch(0,1); m_cardsLayout->setColumnStretch(1,1);
}

void RecipePage::showRecipeDetail(int index) {
    auto recipe = recipes().at(index); recipe.category=categoryFor(index); recipe.difficulty=difficultyFor(index); recipe.minutes=minutesFor(index); const auto inventory = DatabaseManager::listIngredients();
    auto *page = new QWidget(m_innerStack); page->setStyleSheet(QStringLiteral("QListWidget{background:white;border:1px solid #edf0ee;border-radius:8px;padding:4px;} QListWidget::item{padding:9px;border-bottom:1px solid #f1f3f2;} QPushButton#detailBack{background:#fffef9;color:#8a5a44;border:1px solid #ead9cb;border-radius:9px;padding:8px 18px;}"));
    auto *layout = new QVBoxLayout(page); layout->setContentsMargins(30,26,30,26); layout->setSpacing(10);
    auto *top = new QHBoxLayout; auto *back = new QPushButton(QStringLiteral("← 返回菜谱列表"), page); back->setObjectName(QStringLiteral("detailBack")); auto *pageTitle = new QLabel(QStringLiteral("菜谱详情"), page); pageTitle->setObjectName(QStringLiteral("pageTitle")); top->addWidget(pageTitle); top->addStretch(); top->addWidget(back); layout->addLayout(top);
    auto *header = new QFrame(page); header->setStyleSheet(QStringLiteral("QFrame{background:%1;border-radius:14px;}").arg(recipe.color)); auto *headerLayout=new QHBoxLayout(header); headerLayout->setContentsMargins(18,14,18,14); auto *emoji=new QLabel(recipe.emoji,page);emoji->setStyleSheet(QStringLiteral("font-size:42px;"));auto *headerText=new QVBoxLayout;auto *title=new QLabel(recipe.name,page);title->setStyleSheet(QStringLiteral("font-size:28px;font-weight:700;color:#26322e;"));auto *meta=new QLabel(QStringLiteral("%1  ·  %2  ·  约 %3 分钟").arg(recipe.category).arg(recipe.difficulty).arg(recipe.minutes),page);meta->setStyleSheet(QStringLiteral("color:#5d756d;"));headerText->addWidget(title);headerText->addWidget(meta);headerLayout->addWidget(emoji);headerLayout->addLayout(headerText);headerLayout->addStretch();layout->addWidget(header);
    auto *desc = new QLabel(recipe.description, page); desc->setWordWrap(true); desc->setStyleSheet(QStringLiteral("color:#666;padding:2px 4px;")); layout->addWidget(desc);
    auto *materialsTitle = new QLabel(QStringLiteral("用料清单"), page); materialsTitle->setStyleSheet(QStringLiteral("font-size:18px;font-weight:700;color:#795848;margin-top:4px;")); layout->addWidget(materialsTitle);
    auto *materials = new QListWidget(page); materials->setSelectionMode(QAbstractItemView::NoSelection); materials->setFocusPolicy(Qt::NoFocus); materials->setAttribute(Qt::WA_TransparentForMouseEvents); for (const auto &need : recipe.needs) { bool enough=false; QString stock; for (const auto &item:inventory) if(sameIngredient(item.name, need.name)){stock=QStringLiteral("库存 %1 %2").arg(item.quantity).arg(item.unit); enough=item.quantity>=need.quantity; break;} auto *row=new QListWidgetItem(QStringLiteral("%1     需要 %2     ·     %3").arg(need.name).arg(need.quantity).arg(stock.isEmpty()?QStringLiteral("未录入"):stock)); row->setFlags(row->flags() & ~Qt::ItemIsSelectable); row->setForeground(enough?QColor("#3d8b70"):QColor("#c65353")); materials->addItem(row); } materials->setMaximumHeight(132); layout->addWidget(materials);
    auto *stepsTitle = new QLabel(QStringLiteral("制作步骤"), page); stepsTitle->setStyleSheet(QStringLiteral("font-size:18px;font-weight:700;color:#795848;margin-top:4px;")); layout->addWidget(stepsTitle);
    auto *steps = new QLabel(recipe.steps, page); steps->setWordWrap(true); steps->setStyleSheet(QStringLiteral("background:#fff8f5;border-radius:10px;padding:14px;color:#555;")); layout->addWidget(steps, 1);
    auto *tips = new QLabel(QStringLiteral("小贴士：根据个人口味调整盐、油和调味料用量。"), page); tips->setWordWrap(true); tips->setStyleSheet(QStringLiteral("color:#8a6d52;padding:4px;")); layout->addWidget(tips);
    bool canCook = true; for (const auto &need : recipe.needs) { bool enough = false; for (const auto &item : inventory) if (sameIngredient(item.name, need.name) && item.quantity >= need.quantity) { enough = true; break; } if (!enough) { canCook = false; break; } }
    auto *buttons = new QHBoxLayout; auto *favorite = new QPushButton(DatabaseManager::isRecipeFavorite(index+1)?QStringLiteral("♥ 取消收藏"):QStringLiteral("♡ 收藏"), page); auto *xhs = new QPushButton(QStringLiteral("小红书图文"), page); auto *bili = new QPushButton(QStringLiteral("Bilibili 视频"), page); auto *cook = new QPushButton(canCook ? QStringLiteral("立即烹饪") : QStringLiteral("库存不足"), page); cook->setObjectName("cookButton"); cook->setEnabled(canCook); if (!canCook) cook->setStyleSheet(QStringLiteral("background:#d9dfdc;color:#71827c;border:0;border-radius:15px;padding:7px 15px;")); xhs->setStyleSheet(QStringLiteral("color:#d94b67;font-weight:600;padding:8px 12px;")); bili->setStyleSheet(QStringLiteral("color:#4a87c7;font-weight:600;padding:8px 12px;")); buttons->addWidget(favorite); buttons->addWidget(xhs); buttons->addWidget(bili); buttons->addStretch(); buttons->addWidget(cook); layout->addLayout(buttons);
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
    QList<QPair<int, double>> consumed;
    for(const auto &need:recipe.needs){bool enough=false;for(const auto &item:inventory)if(sameIngredient(item.name, need.name)&&item.quantity>=need.quantity){consumed.append(qMakePair(item.id,need.quantity));enough=true;break;}if(!enough){Feedback::show(this,QStringLiteral("库存不足"),QStringLiteral("缺少或库存不足：%1").arg(need.name), Feedback::Kind::Warning);return;}}
    if (!Feedback::confirm(this, QStringLiteral("确认烹饪"), QStringLiteral("确认完成“%1”吗？系统将按用料清单扣减库存。 ").arg(recipe.name))) return;
    QString error;
    if (!DatabaseManager::recordRecipeConsumption(consumed, &error, recipe.name)) { Feedback::show(this, QStringLiteral("操作失败"), error, Feedback::Kind::Warning); return; }
    Feedback::show(this,QStringLiteral("烹饪成功"),QStringLiteral("已完成“%1”，库存已扣减。 ").arg(recipe.name), Feedback::Kind::Success); refreshData();
}

