#include "ingredient_page.h"
#include <QAbstractItemView>
#include <QColor>
#include <QComboBox>
#include <QCursor>
#include <QDateEdit>
#include <QDateTime>
#include <QDoubleSpinBox>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QGridLayout>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QIcon>
#include <QImage>
#include <QImageReader>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QPixmap>
#include <QStandardPaths>
#include <QSet>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextStream>
#include <QUuid>
#include <QUrl>
#include <QVBoxLayout>
#include "../database/database_manager.h"
#include "../ui/decor.h"
#include "../ui/feedback.h"

namespace {
void removeOrphanedIngredientPhotos() {
    QDir photoDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/ingredient_photos"));
    if (!photoDir.exists()) return;
    QSet<QString> referenced;
    for (const Ingredient &item : DatabaseManager::listIngredients({}, true)) {
        if (!item.photoPath.isEmpty()) referenced.insert(QDir::cleanPath(QFileInfo(item.photoPath).absoluteFilePath()));
    }
    for (const QFileInfo &file : photoDir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot)) {
        if (!referenced.contains(QDir::cleanPath(file.absoluteFilePath()))) QFile::remove(file.absoluteFilePath());
    }
}
}

IngredientPage::IngredientPage(QWidget *parent) : BasePage(parent) {
    setObjectName(QStringLiteral("ingredientPage"));  // 样式作用域锚点：v6 复古控件样式只作用于本页
    buildUi();
    refreshData();
}

void IngredientPage::buildUi() {
    auto *layout = contentLayout(); layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(7);
    auto *titleRow = new QHBoxLayout;
    auto *titleBox = new QVBoxLayout;
    auto *title = new QLabel(QStringLiteral("食材管理"), this); title->setObjectName("pageTitle"); title->hide();
    auto *subtitle = new QLabel(QStringLiteral("记录家中食材，及时处理临期库存"), this); subtitle->setObjectName("pageSubtitle");
    titleBox->addWidget(title); titleBox->addWidget(subtitle); titleRow->addLayout(titleBox); titleRow->addStretch(); layout->addLayout(titleRow);
    

    auto *editorCard = new QFrame(this); editorCard->setObjectName("editorCard");
    auto *editorLayout = new QVBoxLayout(editorCard); editorLayout->setContentsMargins(12, 8, 12, 8); editorLayout->setSpacing(5);
    m_editorTitle = new QLabel(QStringLiteral("添加食材"), editorCard); m_editorTitle->setObjectName("sectionTitle"); editorLayout->addWidget(m_editorTitle);
    auto *form = new QGridLayout; form->setContentsMargins(0, 1, 0, 1); form->setHorizontalSpacing(9); form->setVerticalSpacing(5);
    auto *nameLabel = new QLabel(QStringLiteral("食材名称"), editorCard); auto *categoryLabel = new QLabel(QStringLiteral("分类"), editorCard); auto *quantityLabel = new QLabel(QStringLiteral("数量"), editorCard); auto *unitLabel = new QLabel(QStringLiteral("单位"), editorCard); auto *expiryLabel = new QLabel(QStringLiteral("保质期至"), editorCard);
    m_nameEdit = new QLineEdit(editorCard); m_nameEdit->setPlaceholderText(QStringLiteral("例如：西红柿、鸡蛋、生菜"));
    m_categoryCombo = new QComboBox(editorCard); m_categoryCombo->addItems({QStringLiteral("蔬菜"), QStringLiteral("水果"), QStringLiteral("肉蛋奶"), QStringLiteral("主食"), QStringLiteral("调味品"), QStringLiteral("其他")}); m_categoryCombo->setEditable(true);
    m_quantitySpin = new QDoubleSpinBox(editorCard); m_quantitySpin->setRange(0.001, 99999); m_quantitySpin->setDecimals(3); m_quantitySpin->setSingleStep(0.1); m_quantitySpin->setValue(1); m_quantitySpin->setMinimumWidth(74);
    m_unitCombo = new QComboBox(editorCard); m_unitCombo->addItems({QStringLiteral("个"), QStringLiteral("斤"), QStringLiteral("克"), QStringLiteral("千克"), QStringLiteral("袋"), QStringLiteral("盒"), QStringLiteral("瓶"), QStringLiteral("其他")}); m_unitCombo->setEditable(true);
    m_expiryEdit = new QDateEdit(QDate::currentDate().addDays(7), editorCard); m_expiryEdit->setCalendarPopup(true); m_expiryEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    form->addWidget(nameLabel, 0, 0); form->addWidget(m_nameEdit, 0, 1, 1, 3);
    form->addWidget(quantityLabel, 1, 0); form->addWidget(m_quantitySpin, 1, 1);
    form->addWidget(categoryLabel, 1, 2); form->addWidget(m_categoryCombo, 1, 3);
    form->addWidget(expiryLabel, 2, 0); form->addWidget(m_expiryEdit, 2, 1);
    form->addWidget(unitLabel, 2, 2); form->addWidget(m_unitCombo, 2, 3);
    form->setColumnMinimumWidth(0, 72); form->setColumnMinimumWidth(2, 54);
    form->setColumnStretch(1, 1); form->setColumnStretch(3, 1); editorLayout->addLayout(form);
    auto *photoRow = new QHBoxLayout; photoRow->setSpacing(8); m_photoButton = new QPushButton(QStringLiteral("拍照 / 上传照片"), editorCard); m_photoButton->setObjectName("photoButton"); m_photoButton->setMinimumWidth(132); m_photoButton->setMinimumHeight(34); m_photoPreview = new QLabel(QStringLiteral("未添加照片"), editorCard); m_photoPreview->setObjectName("photoPreview"); m_photoPreview->setAlignment(Qt::AlignLeft | Qt::AlignVCenter); m_photoPreview->setMinimumHeight(34); m_photoPreview->setToolTip(QStringLiteral("可上传食材照片，保存后会与库存记录关联")); photoRow->addWidget(m_photoButton); photoRow->addWidget(m_photoPreview, 1); editorLayout->addLayout(photoRow);
    m_saveButton = new QPushButton(QStringLiteral("保存食材"), editorCard); m_saveButton->setObjectName("primaryButton"); auto *resetButton = new QPushButton(QStringLiteral("清空表单"), editorCard); resetButton->setObjectName("softButton"); auto *deleteButton = new QPushButton(QStringLiteral("删除选中"), editorCard); deleteButton->setObjectName("dangerButton");
    auto *buttons = new QHBoxLayout; buttons->setSpacing(7); buttons->addWidget(m_saveButton); buttons->addWidget(resetButton); buttons->addWidget(deleteButton); buttons->addStretch(); auto *editHint=new QLabel(QStringLiteral("点击库存行即可编辑"),editorCard);editHint->setObjectName(QStringLiteral("formHint"));buttons->addWidget(editHint); editorLayout->addLayout(buttons);
    layout->addSpacing(6);

    auto *toolbar = new QFrame(this); toolbar->setObjectName("toolbar"); auto *search = new QHBoxLayout(toolbar); search->setContentsMargins(10, 6, 10, 6); search->setSpacing(7);
    auto *searchTitle = new QLabel(QStringLiteral("库存列表"), toolbar); searchTitle->setObjectName("sectionTitle"); search->addWidget(searchTitle); m_searchEdit = new QLineEdit(toolbar); m_searchEdit->setPlaceholderText(QStringLiteral("搜索食材…")); m_searchEdit->setMinimumWidth(80); search->addWidget(m_searchEdit, 1); auto *filterCategoryLabel = new QLabel(QStringLiteral("分类"), toolbar); filterCategoryLabel->setObjectName("filterLabel"); search->addWidget(filterCategoryLabel); m_categoryFilter = new QComboBox(toolbar); m_categoryFilter->addItems({QStringLiteral("全部"),QStringLiteral("蔬菜"),QStringLiteral("水果"),QStringLiteral("肉蛋奶"),QStringLiteral("主食"),QStringLiteral("调味品"),QStringLiteral("其他")}); m_categoryFilter->setMinimumWidth(76); search->addWidget(m_categoryFilter); auto *recycleButton=new QPushButton(QStringLiteral("回收站"),toolbar);recycleButton->setObjectName("softButton");recycleButton->setMinimumWidth(68);search->addWidget(recycleButton);auto *exportButton=new QPushButton(QStringLiteral("导出库存"),toolbar); exportButton->setObjectName("softButton");exportButton->setMinimumWidth(78);search->addWidget(exportButton); layout->addWidget(toolbar);
    m_table = new QTableWidget(this); m_table->setObjectName("inventoryTable"); m_table->setColumnCount(7); m_table->setHorizontalHeaderLabels({QStringLiteral("名称"), QStringLiteral("分类"), QStringLiteral("数量"), QStringLiteral("单位"), QStringLiteral("保质期"), QStringLiteral("状态"), QStringLiteral("编号")}); m_table->setSelectionBehavior(QAbstractItemView::SelectRows); m_table->setSelectionMode(QAbstractItemView::SingleSelection); m_table->setEditTriggers(QAbstractItemView::NoEditTriggers); m_table->setAlternatingRowColors(true); m_table->setShowGrid(false); m_table->verticalHeader()->setVisible(false); m_table->verticalHeader()->setDefaultSectionSize(38); m_table->setIconSize(QSize(22, 22)); m_table->horizontalHeader()->setStretchLastSection(false); m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch); m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents); m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents); m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents); m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents); m_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents); m_table->setColumnHidden(6, true);
    m_table->setMinimumHeight(90); m_table->setMaximumHeight(130); layout->addWidget(m_table, 1);

    // 表单卡放库存列表下方，滚动可达
    layout->addWidget(editorCard);
    connect(m_saveButton, &QPushButton::clicked, this, [this] { if (m_nameEdit->text().trimmed().isEmpty()) { showError(QStringLiteral("请输入食材名称")); return; } Ingredient item; item.id=m_editingId; item.name=m_nameEdit->text(); item.category=m_categoryCombo->currentText(); item.quantity=m_quantitySpin->value(); item.unit=m_unitCombo->currentText(); item.expiryDate=m_expiryEdit->date(); QString error; if (!m_photoPath.isEmpty()) { const QString storedPhoto = storePhoto(m_photoPath, &error); if (storedPhoto.isEmpty() && !error.isEmpty()) { showError(error); return; } item.photoPath = storedPhoto; } const bool ok=m_editingId<0 ? DatabaseManager::addIngredient(item,&error) : DatabaseManager::updateIngredient(item,&error); if(!ok){showError(error);return;} removeOrphanedIngredientPhotos(); clearForm(); refreshData(); });
    connect(m_photoButton, &QPushButton::clicked, this, &IngredientPage::choosePhoto);
    connect(resetButton, &QPushButton::clicked, this, &IngredientPage::clearForm);
    deleteButton->setText(QStringLiteral("移入回收站"));
    connect(deleteButton, &QPushButton::clicked, this, [this] { const int row=m_table->currentRow(); if(row<0||!m_table->item(row,6)){showError(QStringLiteral("请先选择要归档的食材"));return;} if(!Feedback::confirm(this,QStringLiteral("移入回收站"),QStringLiteral("食材会从当前库存隐藏，消耗历史会保留，可在回收站恢复。")))return; QString error; if(!DatabaseManager::removeIngredient(m_table->item(row,6)->text().toInt(),&error)){showError(error);return;} clearForm(); refreshData(); });
    connect(m_searchEdit, &QLineEdit::textChanged, this, [this] { refreshData(); });
    connect(m_categoryFilter, &QComboBox::currentTextChanged, this, [this] { refreshData(); });
    connect(exportButton, &QPushButton::clicked, this, &IngredientPage::exportInventory);
    connect(recycleButton, &QPushButton::clicked, this, [this] { emit inventoryOverviewRequested(4); });
    connect(m_table, &QTableWidget::cellClicked, this, [this](int row, int) { if (m_table->item(row, 6)) loadSelectedRow(row); });
}

void IngredientPage::refreshData() { if(!m_table)return; const auto items=DatabaseManager::listIngredients(m_searchEdit?m_searchEdit->text():QString()); const QString category=m_categoryFilter?m_categoryFilter->currentText():QStringLiteral("全部"); m_table->setRowCount(0); const QDate today=QDate::currentDate(); for(const Ingredient &item:items){if(category!=QStringLiteral("全部")&&item.category!=category)continue;const int row=m_table->rowCount();m_table->insertRow(row);const int days=today.daysTo(item.expiryDate);const QString status=item.quantity<=0?QStringLiteral("已用完"):(days<0?QStringLiteral("已过期"):(days<=3?QStringLiteral("临期"):QStringLiteral("正常")));const QList<QString> values={item.name,item.category,QString::number(item.quantity),item.unit,item.expiryDate.toString(QStringLiteral("yyyy-MM-dd")),status,QString::number(item.id)};for(int col=0;col<values.size();++col)m_table->setItem(row,col,new QTableWidgetItem(values.at(col))); if(!item.photoPath.isEmpty() && QFileInfo::exists(item.photoPath)){ QPixmap thumb(item.photoPath); if(!thumb.isNull()){ m_table->item(row,0)->setIcon(QIcon(thumb.scaled(32,32,Qt::KeepAspectRatio,Qt::SmoothTransformation))); m_table->item(row,0)->setToolTip(QStringLiteral("已绑定照片：%1\n点击此行可编辑或更换照片").arg(QFileInfo(item.photoPath).fileName())); } } if(status!=QStringLiteral("正常")){const QColor color=status==QStringLiteral("已过期")?QColor("#C4553B"):(status==QStringLiteral("已用完")?QColor("#8B7460"):QColor("#C9822B"));m_table->item(row,5)->setForeground(color);}} if(m_table->rowCount()==0){m_table->setRowCount(1);auto *empty=new QTableWidgetItem(QStringLiteral("暂无符合条件的食材，填写下方表单后保存即可加入库存"));empty->setTextAlignment(Qt::AlignCenter);empty->setForeground(QColor("#8B7460"));m_table->setItem(0,0,empty);m_table->setSpan(0,0,1,7);m_table->setRowHeight(0,qMax(58,m_table->viewport()->height()));} }
void IngredientPage::choosePhoto() {
    QMenu menu(this);  // 菜单外观由全局主题 QMenu 规则负责（Qt 自绘弹窗）
    QAction *uploadAction = menu.addAction(QStringLiteral("从电脑选择照片"));
    QAction *cameraAction = menu.addAction(QStringLiteral("打开系统相机拍照"));
    QAction *selected = menu.exec(m_photoButton ? m_photoButton->mapToGlobal(QPoint(0, m_photoButton->height())) : QCursor::pos());
    if (selected == cameraAction) { QDesktopServices::openUrl(QUrl(QStringLiteral("ms-camera:"))); return; }
    if (selected != uploadAction) return;
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("选择食材照片"), QString(), QStringLiteral("图片文件 (*.png *.jpg *.jpeg *.bmp *.webp)"));
    if (path.isEmpty()) return;
    m_photoPath = path;
    updatePhotoPreview();
}

QString IngredientPage::storePhoto(const QString &sourcePath, QString *error) const {
    if (sourcePath.isEmpty()) return {};
    const QFileInfo sourceInfo(sourcePath);
    if (!sourceInfo.exists() || !sourceInfo.isFile()) { if (error) *error = QStringLiteral("找不到所选照片，请重新选择。"); return {}; }
    constexpr qint64 maxPhotoBytes = 10 * 1024 * 1024;
    if (sourceInfo.size() <= 0 || sourceInfo.size() > maxPhotoBytes) { if (error) *error = QStringLiteral("照片文件需大于 0 且不超过 10 MB。"); return {}; }
    QImageReader reader(sourceInfo.absoluteFilePath());
    reader.setAutoTransform(true);
    const QSize sourceSize = reader.size();
    const QByteArray format = reader.format().toLower();
    static const QSet<QByteArray> supportedFormats = {QByteArrayLiteral("png"), QByteArrayLiteral("jpg"), QByteArrayLiteral("jpeg"), QByteArrayLiteral("bmp"), QByteArrayLiteral("webp")};
    if (!reader.canRead() || !supportedFormats.contains(format) || sourceSize.isEmpty() || sourceSize.width() > 10000 || sourceSize.height() > 10000) { if (error) *error = QStringLiteral("仅支持有效的 PNG、JPG、BMP 或 WebP 图片，最大尺寸为 10000 × 10000。"); return {}; }
    reader.setScaledSize(sourceSize.scaled(QSize(2048, 2048), Qt::KeepAspectRatio));
    QImage image = reader.read();
    if (image.isNull()) { if (error) *error = QStringLiteral("照片解码失败，请重新选择有效图片。"); return {}; }
    image = image.scaled(QSize(2048, 2048), Qt::KeepAspectRatio, Qt::SmoothTransformation).convertToFormat(QImage::Format_RGB32);
    QDir targetDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/ingredient_photos"));
    if (!targetDir.mkpath(QStringLiteral("."))) { if (error) *error = QStringLiteral("无法创建食材照片目录。"); return {}; }
    const QString fileName = QStringLiteral("ingredient_%1_%2.jpg").arg(QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyyMMddhhmmsszzz")), QUuid::createUuid().toString(QUuid::WithoutBraces));
    const QString targetPath = targetDir.filePath(fileName);
    if (!image.save(targetPath, "JPEG", 85)) { if (error) *error = QStringLiteral("照片压缩保存失败，请检查磁盘空间和图片插件。"); return {}; }
    return targetPath;
}

void IngredientPage::updatePhotoPreview() {
    if (!m_photoPreview) return;
    if (m_photoPath.isEmpty()) { m_photoPreview->setPixmap(QPixmap()); m_photoPreview->setText(QStringLiteral("未添加照片")); return; }
    const QPixmap pixmap(m_photoPath);
    if (pixmap.isNull()) { m_photoPreview->setPixmap(QPixmap()); m_photoPreview->setText(QStringLiteral("照片已选择：%1").arg(QFileInfo(m_photoPath).fileName())); return; }
    m_photoPreview->setText(QString()); m_photoPreview->setPixmap(pixmap.scaled(52, 52, Qt::KeepAspectRatio, Qt::SmoothTransformation)); m_photoPreview->setToolTip(m_photoPath);
}

void IngredientPage::clearForm() {
    m_editingId = -1;
    if (m_editorTitle) m_editorTitle->setText(QStringLiteral("添加食材"));
    if (m_saveButton) m_saveButton->setText(QStringLiteral("保存食材"));
    if (m_nameEdit) { m_nameEdit->clear(); m_nameEdit->setFocus(); }
    if (m_categoryCombo) { m_categoryCombo->setCurrentIndex(0); if (m_categoryCombo->isEditable() && m_categoryCombo->lineEdit()) m_categoryCombo->lineEdit()->setText(m_categoryCombo->itemText(0)); }
    if (m_quantitySpin) m_quantitySpin->setValue(1);
    if (m_unitCombo) m_unitCombo->setCurrentIndex(0);
    if (m_expiryEdit) m_expiryEdit->setDate(QDate::currentDate().addDays(7));
    m_photoPath.clear(); updatePhotoPreview();
    if (m_table) m_table->clearSelection();
}
void IngredientPage::loadSelectedRow(int row) { if(!m_table->item(row,6))return; const auto items = DatabaseManager::listIngredients(); const int id=m_table->item(row,6)->text().toInt(); for(const auto &stored:items) if(stored.id==id){m_photoPath=stored.photoPath;break;} m_editingId=id;m_nameEdit->setText(m_table->item(row,0)->text());m_categoryCombo->setCurrentText(m_table->item(row,1)->text());m_quantitySpin->setValue(m_table->item(row,2)->text().toDouble());m_unitCombo->setCurrentText(m_table->item(row,3)->text());m_expiryEdit->setDate(QDate::fromString(m_table->item(row,4)->text(),QStringLiteral("yyyy-MM-dd")));updatePhotoPreview();if(m_editorTitle)m_editorTitle->setText(QStringLiteral("编辑食材：%1").arg(m_nameEdit->text()));if(m_saveButton)m_saveButton->setText(QStringLiteral("保存修改")); }
void IngredientPage::showError(const QString &message) { Feedback::show(this, QStringLiteral("操作失败"), message.isEmpty()?QStringLiteral("数据库操作失败"):message, Feedback::Kind::Warning); }
void IngredientPage::exportInventory() { const QString path=QFileDialog::getSaveFileName(this,QStringLiteral("导出库存"),QStringLiteral("食光里_库存.csv"),QStringLiteral("CSV 文件 (*.csv)")); if(path.isEmpty())return; QFile file(path); if(!file.open(QIODevice::WriteOnly|QIODevice::Text)){showError(QStringLiteral("无法写入文件"));return;} file.write("\xEF\xBB\xBF"); QTextStream out(&file); out<<QStringLiteral("名称,分类,数量,单位,保质期,状态\n"); const QDate today=QDate::currentDate(); for(const auto &item:DatabaseManager::listIngredients()){const int days=today.daysTo(item.expiryDate);const QString status=item.quantity<=0?QStringLiteral("已用完"):(days<0?QStringLiteral("已过期"):(days<=3?QStringLiteral("临期"):QStringLiteral("正常")));out<<item.name<<','<<item.category<<','<<item.quantity<<','<<item.unit<<','<<item.expiryDate.toString(QStringLiteral("yyyy-MM-dd"))<<','<<status<<'\n';} file.close(); Feedback::show(this, QStringLiteral("导出完成"), QStringLiteral("库存数据已成功导出。"), Feedback::Kind::Success); }


