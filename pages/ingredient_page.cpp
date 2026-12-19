#include "ingredient_page.h"
#include <QAbstractItemView>
#include <QColor>
#include <QComboBox>
#include <QCursor>
#include <QDateEdit>
#include <QDateTime>
#include <QCalendarWidget>
#include <QDoubleSpinBox>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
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
#include <QSqlQuery>
#include <QSqlError>
#include <QTableWidget>
#include <QTableWidgetItem>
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
    QSqlQuery references(DatabaseManager::database());
    if (!references.exec(QStringLiteral("SELECT photo_path FROM ingredients WHERE photo_path IS NOT NULL"))) return;
    while (references.next()) {
        const QString photoPath = references.value(0).toString();
        if (!photoPath.isEmpty()) referenced.insert(QDir::cleanPath(QFileInfo(photoPath).absoluteFilePath()));
    }
    if (references.lastError().isValid()) return;
    for (const QFileInfo &file : photoDir.entryInfoList(QDir::Files | QDir::NoDotAndDotDot)) {
        if (!file.isSymLink() && file.fileName().startsWith(QStringLiteral("ingredient_")) && !referenced.contains(QDir::cleanPath(file.absoluteFilePath()))) QFile::remove(file.absoluteFilePath());
    }
}
}

IngredientPage::IngredientPage(QWidget *parent) : BasePage(parent) {
    setObjectName(QStringLiteral("ingredientPage"));  // 样式作用域锚点：v6 复古控件样式只作用于本页
    buildUi();
    refreshData();
}

void IngredientPage::buildUi() {
    auto *layout = contentLayout(false); layout->setSpacing(5);
    auto *editorCard = new QFrame(this); editorCard->setObjectName("editorCard");
    auto *editorLayout = new QVBoxLayout(editorCard); editorLayout->setContentsMargins(10, 5, 10, 5); editorLayout->setSpacing(3);
    auto *editorHeader = new QHBoxLayout;
    m_editorTitle = new QLabel(QStringLiteral("添加食材"), editorCard); m_editorTitle->setObjectName("sectionTitle"); editorHeader->addWidget(m_editorTitle); editorHeader->addStretch();
    m_saveButton = new QPushButton(QStringLiteral("保存食材"), editorCard); m_saveButton->setObjectName("primaryButton"); editorHeader->addWidget(m_saveButton); editorLayout->addLayout(editorHeader);
    auto *form = new QGridLayout; form->setContentsMargins(0, 0, 0, 0); form->setHorizontalSpacing(8); form->setVerticalSpacing(3);
    auto *nameLabel = new QLabel(QStringLiteral("食材名称"), editorCard); auto *categoryLabel = new QLabel(QStringLiteral("分类"), editorCard); auto *quantityLabel = new QLabel(QStringLiteral("数量"), editorCard); auto *unitLabel = new QLabel(QStringLiteral("单位"), editorCard); auto *expiryLabel = new QLabel(QStringLiteral("保质期至"), editorCard);
    m_nameEdit = new QLineEdit(editorCard); m_nameEdit->setPlaceholderText(QStringLiteral("例如：西红柿、鸡蛋、生菜"));
    m_categoryCombo = new QComboBox(editorCard); m_categoryCombo->addItems({QStringLiteral("蔬菜"), QStringLiteral("水果"), QStringLiteral("肉蛋奶"), QStringLiteral("主食"), QStringLiteral("调味品"), QStringLiteral("其他")}); m_categoryCombo->setEditable(true);
    m_quantitySpin = new QDoubleSpinBox(editorCard); m_quantitySpin->setRange(0.001, 99999); m_quantitySpin->setDecimals(3); m_quantitySpin->setSingleStep(0.1); m_quantitySpin->setValue(1); m_quantitySpin->setMinimumWidth(74);
    m_unitCombo = new QComboBox(editorCard); m_unitCombo->addItems({QStringLiteral("个"), QStringLiteral("斤"), QStringLiteral("克"), QStringLiteral("千克"), QStringLiteral("毫升"), QStringLiteral("升"), QStringLiteral("袋"), QStringLiteral("盒"), QStringLiteral("瓶"), QStringLiteral("包")}); m_unitCombo->setEditable(false); m_unitCombo->setInsertPolicy(QComboBox::NoInsert);
    m_expiryEdit = new QDateEdit(QDate::currentDate().addDays(7), editorCard); m_expiryEdit->setCalendarPopup(true); m_expiryEdit->setDisplayFormat(QStringLiteral("yyyy-MM-dd"));
    if (auto *calendar = m_expiryEdit->calendarWidget()) {
        calendar->setObjectName(QStringLiteral("ingredientExpiryCalendar"));
        calendar->setMinimumSize(320, 250);
        calendar->setGridVisible(true);
        calendar->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
        calendar->setHorizontalHeaderFormat(QCalendarWidget::ShortDayNames);
    }
    form->addWidget(nameLabel, 0, 0); form->addWidget(m_nameEdit, 0, 1, 1, 3);
    form->addWidget(quantityLabel, 1, 0); form->addWidget(m_quantitySpin, 1, 1);
    form->addWidget(categoryLabel, 1, 2); form->addWidget(m_categoryCombo, 1, 3);
    form->addWidget(expiryLabel, 2, 0); form->addWidget(m_expiryEdit, 2, 1);
    form->addWidget(unitLabel, 2, 2); form->addWidget(m_unitCombo, 2, 3);
    form->setColumnMinimumWidth(0, 72); form->setColumnMinimumWidth(2, 54);
    form->setColumnStretch(1, 1); form->setColumnStretch(3, 1); editorLayout->addLayout(form);
    auto *photoRow = new QHBoxLayout; photoRow->setSpacing(8); m_photoButton = new QPushButton(QStringLiteral("拍照 / 上传照片"), editorCard); m_photoButton->setObjectName("photoButton"); m_photoButton->setMinimumWidth(132); m_photoButton->setMinimumHeight(34); m_photoPreview = new QLabel(QStringLiteral("未添加照片"), editorCard); m_photoPreview->setObjectName("photoPreview"); m_photoPreview->setAlignment(Qt::AlignLeft | Qt::AlignVCenter); m_photoPreview->setMinimumHeight(34); m_photoPreview->setToolTip(QStringLiteral("可上传食材照片，保存后会与库存记录关联")); photoRow->addWidget(m_photoButton); photoRow->addWidget(m_photoPreview, 1); editorLayout->addLayout(photoRow);
    layout->addSpacing(6);

    auto *toolbar = new QFrame(this); toolbar->setObjectName("toolbar"); auto *listHeading = new QHBoxLayout(toolbar); listHeading->setContentsMargins(10, 4, 10, 4); auto *searchTitle = new QLabel(QStringLiteral("库存列表"), toolbar); searchTitle->setObjectName("sectionTitle"); listHeading->addWidget(searchTitle); auto *listHint = new QLabel(QStringLiteral("选中后可编辑或登记损耗"), toolbar); listHint->setObjectName("formHint"); listHeading->addWidget(listHint); listHeading->addStretch(); auto *newButton = new QPushButton(QStringLiteral("新增食材"), toolbar); newButton->setObjectName("softButton"); listHeading->addWidget(newButton); auto *deleteButton = new QPushButton(QStringLiteral("删除选中"), toolbar); deleteButton->setObjectName("dangerButton"); listHeading->addWidget(deleteButton); layout->addWidget(toolbar);
    m_table = new QTableWidget(this); m_table->setObjectName("inventoryTable"); m_table->setColumnCount(7); m_table->setHorizontalHeaderLabels({QStringLiteral("名称"), QStringLiteral("分类"), QStringLiteral("数量"), QStringLiteral("单位"), QStringLiteral("保质期"), QStringLiteral("状态"), QStringLiteral("编号")}); m_table->setSelectionBehavior(QAbstractItemView::SelectRows); m_table->setSelectionMode(QAbstractItemView::SingleSelection); m_table->setEditTriggers(QAbstractItemView::NoEditTriggers); m_table->setAlternatingRowColors(true); m_table->setShowGrid(false); m_table->verticalHeader()->setVisible(false); m_table->verticalHeader()->setDefaultSectionSize(38); m_table->setIconSize(QSize(22, 22)); m_table->horizontalHeader()->setStretchLastSection(false); m_table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch); m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents); m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents); m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents); m_table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::ResizeToContents); m_table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::ResizeToContents); m_table->setColumnHidden(6, true);
    m_table->verticalHeader()->setDefaultSectionSize(31); m_table->setMinimumHeight(94); layout->addWidget(m_table, 1);

    m_recordBar = new QFrame(this);
    m_recordBar->setObjectName("toolbar");
    auto *recordLayout = new QHBoxLayout(m_recordBar);
    recordLayout->setContentsMargins(10, 4, 10, 4);
    recordLayout->setSpacing(8);
    auto *recordLabel = new QLabel(QStringLiteral("记录本次数量"), m_recordBar);
    recordLabel->setObjectName("sectionTitle");
    recordLayout->addWidget(recordLabel);
    m_recordQuantitySpin = new QDoubleSpinBox(m_recordBar);
    m_recordQuantitySpin->setRange(0.001, 99999);
    m_recordQuantitySpin->setDecimals(3);
    m_recordQuantitySpin->setSingleStep(0.1);
    m_recordQuantitySpin->setFixedWidth(105);
    m_recordQuantitySpin->setAccessibleName(QStringLiteral("本次损耗或丢弃数量"));
    recordLayout->addWidget(m_recordQuantitySpin);
    m_recordUnitLabel = new QLabel(m_recordBar);
    m_recordUnitLabel->setObjectName("formHint");
    recordLayout->addWidget(m_recordUnitLabel);
    recordLayout->addStretch();
    m_lossButton = new QPushButton(QStringLiteral("记录损耗"), m_recordBar);
    m_lossButton->setObjectName("recordUseButton");
    m_discardButton = new QPushButton(QStringLiteral("记录丢弃"), m_recordBar);
    m_discardButton->setObjectName("recordDiscardButton");
    for (QPushButton *button : {m_lossButton, m_discardButton}) {
        button->setMinimumHeight(30);
        recordLayout->addWidget(button);
    }
    m_recordBar->hide();
    layout->addWidget(m_recordBar);

    // 页面只保留库存选择与添加、编辑、删除操作。
    layout->addWidget(editorCard);
    connect(m_saveButton, &QPushButton::clicked, this, [this] { if (m_nameEdit->text().trimmed().isEmpty()) { showError(QStringLiteral("请输入食材名称")); return; } Ingredient item; item.id=m_editingId; item.name=m_nameEdit->text(); item.category=m_categoryCombo->currentText(); item.quantity=m_quantitySpin->value(); item.unit=m_unitCombo->currentText(); item.expiryDate=m_expiryEdit->date(); QString error; if (!m_photoPath.isEmpty()) { const QString storedPhoto = storePhoto(m_photoPath, &error); if (storedPhoto.isEmpty() && !error.isEmpty()) { showError(error); return; } item.photoPath = storedPhoto; } const bool ok=m_editingId<0 ? DatabaseManager::addIngredient(item,&error) : DatabaseManager::updateIngredient(item,&error); if(!ok){showError(error);return;} removeOrphanedIngredientPhotos(); clearForm(); refreshData(); });
    connect(m_photoButton, &QPushButton::clicked, this, &IngredientPage::choosePhoto);
    connect(m_lossButton, &QPushButton::clicked, this, [this] { recordSelectedQuantity(QStringLiteral("正常消耗")); });
    connect(m_discardButton, &QPushButton::clicked, this, [this] { recordSelectedQuantity(QStringLiteral("丢弃")); });
    connect(newButton, &QPushButton::clicked, this, &IngredientPage::clearForm);
    connect(deleteButton, &QPushButton::clicked, this, [this] { const int row=m_table->currentRow(); if(row<0||!m_table->item(row,6)){showError(QStringLiteral("请先选择要删除的食材"));return;} if(!Feedback::confirm(this,QStringLiteral("删除食材"),QStringLiteral("该食材将从当前库存移除，已有消耗记录会保留。")))return; QString error; if(!DatabaseManager::removeIngredient(m_table->item(row,6)->text().toInt(),&error)){showError(error);return;} clearForm(); refreshData(); });
    connect(m_table, &QTableWidget::cellClicked, this, [this](int row, int) {
        if (!m_table->item(row, 6)) return;
        const int clickedId = m_table->item(row, 6)->text().toInt();
        if (clickedId == m_editingId) clearForm();
        else loadSelectedRow(row);
    });
}

void IngredientPage::refreshData() { if(!m_table)return; const auto items=DatabaseManager::listIngredients(); m_table->clearSpans(); m_table->setRowCount(0); const QDate today=QDate::currentDate(); for(const Ingredient &item:items){const int row=m_table->rowCount();m_table->insertRow(row);const int days=today.daysTo(item.expiryDate);const QString status=item.quantity<=0?QStringLiteral("已用完"):(days<0?QStringLiteral("已过期"):(days<=3?QStringLiteral("临期"):QStringLiteral("正常")));const QList<QString> values={item.name,item.category,QString::number(item.quantity),item.unit,item.expiryDate.toString(QStringLiteral("yyyy-MM-dd")),status,QString::number(item.id)};for(int col=0;col<values.size();++col)m_table->setItem(row,col,new QTableWidgetItem(values.at(col))); if(!item.photoPath.isEmpty() && QFileInfo::exists(item.photoPath)){ QPixmap thumb(item.photoPath); if(!thumb.isNull()){ m_table->item(row,0)->setIcon(QIcon(thumb.scaled(32,32,Qt::KeepAspectRatio,Qt::SmoothTransformation))); m_table->item(row,0)->setToolTip(QStringLiteral("已绑定照片：%1\n点击此行可编辑或更换照片").arg(QFileInfo(item.photoPath).fileName())); } } if(status!=QStringLiteral("正常")){const QColor color=status==QStringLiteral("已过期")?QColor("#C4553B"):(status==QStringLiteral("已用完")?QColor("#8B7460"):QColor("#C9822B"));m_table->item(row,5)->setForeground(color);}} if(m_table->rowCount()==0){m_table->setRowCount(1);auto *empty=new QTableWidgetItem(QStringLiteral("还没有食材，填写下方表单即可添加"));empty->setTextAlignment(Qt::AlignCenter);empty->setForeground(QColor("#8B7460"));m_table->setItem(0,0,empty);m_table->setSpan(0,0,1,7);m_table->setRowHeight(0,qMax(58,m_table->viewport()->height()));} }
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
    QImageReader reader(m_photoPath);
    reader.setAutoTransform(true);
    const QSize size = reader.size();
    if (!reader.canRead() || size.isEmpty() || size.width() > 10000 || size.height() > 10000 || QFileInfo(m_photoPath).size() > 10 * 1024 * 1024) { m_photoPreview->setText(QStringLiteral("图片无效或超过大小限制")); m_photoPreview->setPixmap(QPixmap()); return; }
    reader.setScaledSize(size.scaled(QSize(104, 104), Qt::KeepAspectRatio));
    const QPixmap pixmap = QPixmap::fromImage(reader.read());
    if (pixmap.isNull()) { m_photoPreview->setPixmap(QPixmap()); m_photoPreview->setText(QStringLiteral("照片已选择：%1").arg(QFileInfo(m_photoPath).fileName())); return; }
    m_photoPreview->setText(QString()); m_photoPreview->setPixmap(pixmap.scaled(52, 52, Qt::KeepAspectRatio, Qt::SmoothTransformation)); m_photoPreview->setToolTip(m_photoPath);
}

void IngredientPage::clearForm() {
    m_editingId = -1;
    if (m_recordBar) m_recordBar->hide();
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
void IngredientPage::loadSelectedRow(int row) { if(!m_table->item(row,6))return; const auto items = DatabaseManager::listIngredients(); const int id=m_table->item(row,6)->text().toInt(); for(const auto &stored:items) if(stored.id==id){m_photoPath=stored.photoPath;break;} m_editingId=id;m_nameEdit->setText(m_table->item(row,0)->text());m_categoryCombo->setCurrentText(m_table->item(row,1)->text());m_quantitySpin->setValue(m_table->item(row,2)->text().toDouble());m_unitCombo->setCurrentText(m_table->item(row,3)->text());m_expiryEdit->setDate(QDate::fromString(m_table->item(row,4)->text(),QStringLiteral("yyyy-MM-dd")));updatePhotoPreview();if(m_editorTitle)m_editorTitle->setText(QStringLiteral("编辑食材：%1").arg(m_nameEdit->text()));if(m_saveButton)m_saveButton->setText(QStringLiteral("保存修改")); if(m_recordQuantitySpin){const double stock=m_table->item(row,2)->text().toDouble();m_recordQuantitySpin->setRange(0.001,qMax(0.001,stock));m_recordQuantitySpin->setValue(stock>0?qMin(1.0,stock):0.001);} if(m_recordUnitLabel)m_recordUnitLabel->setText(m_table->item(row,3)->text()); if(m_recordBar)m_recordBar->setVisible(true); if(m_lossButton)m_lossButton->setEnabled(m_table->item(row,2)->text().toDouble()>0); if(m_discardButton)m_discardButton->setEnabled(m_table->item(row,2)->text().toDouble()>0); }
void IngredientPage::showError(const QString &message) { Feedback::show(this, QStringLiteral("操作失败"), message.isEmpty()?QStringLiteral("数据库操作失败"):message, Feedback::Kind::Warning); }
void IngredientPage::recordSelectedQuantity(const QString &type) {
    if (m_editingId < 0 || !m_recordQuantitySpin) {
        showError(QStringLiteral("请先选择库存中的食材"));
        return;
    }
    const QString action = type == QStringLiteral("丢弃") ? QStringLiteral("丢弃") : QStringLiteral("记录损耗");
    const QString message = QStringLiteral("将从“%1”库存中扣减 %2 %3，并保存为%4记录。")
        .arg(m_nameEdit->text(), QString::number(m_recordQuantitySpin->value(), 'g', 12), m_recordUnitLabel->text(), action);
    if (!Feedback::confirm(this, QStringLiteral("确认%1").arg(action), message)) return;

    QString error;
    if (!DatabaseManager::recordConsumption(m_editingId, m_recordQuantitySpin->value(), type, &error)) {
        showError(error);
        return;
    }

    const int ingredientId = m_editingId;
    refreshData();
    for (int row = 0; row < m_table->rowCount(); ++row) {
        if (m_table->item(row, 6) && m_table->item(row, 6)->text().toInt() == ingredientId) {
            m_table->setCurrentCell(row, 0);
            m_table->selectRow(row);
            loadSelectedRow(row);
            break;
        }
    }
    Feedback::show(this, QStringLiteral("已记录"), message, Feedback::Kind::Success);
}
