/*
 * Copyright 2025-2026 howdy213, JYardX
 *
 * This file is part of HugoWidgets.
 *
 * HugoWidgets is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * HugoWidgets is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with HugoWidgets. If not, see <https://www.gnu.org/licenses/>.
 */
#include "HugoFreezeFilePage.h"

#include "HugoUtils/HugoFreeze/HFreezeConfig.h"
#include "HugoUtils/HugoFreeze/HFreezeDef.h"
#include "HugoUtils/HugoFreeze/HFreezeFileBackend.h"
#include "hashlib/md5.h"

#include <QByteArray>
#include <QCheckBox>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QString>
#include <cstddef>
#include <cstring>

namespace {

enum FieldKind { KindDec, KindHex, KindBool, KindStr };

struct FieldDef {
    const char *name;
    size_t offset;
    size_t size;
    FieldKind kind;
};

// 字段顺序与 HFreezeDef.h 中的 ProtectInfo 一致。
const FieldDef kFields[] = {
    {"readytoProtectVolume", offsetof(ProtectInfo, readytoProtectVolume), 4, KindHex},
    {"alreadyProtectVolume", offsetof(ProtectInfo, alreadyProtectVolume), 4, KindHex},
    {"diskNum", offsetof(ProtectInfo, diskNum), 1, KindDec},
    {"stopProtect", offsetof(ProtectInfo, stopProtect), 4, KindBool},
    {"needUpdate", offsetof(ProtectInfo, needUpdate), 4, KindBool},
    {"storageFileSize", offsetof(ProtectInfo, storageFileSize), 8, KindDec},
    {"bRunSlowly", offsetof(ProtectInfo, bRunSlowly), 4, KindBool},
    {"bsodNum", offsetof(ProtectInfo, bsodNum), 4, KindDec},
    {"bsodMaxUptime", offsetof(ProtectInfo, bsodMaxUptime), 4, KindDec},
    {"blueHistoryReport", offsetof(ProtectInfo, blueHistoryReport), 4, KindBool},
    {"lastFreezeState", offsetof(ProtectInfo, lastFreezeState), 4, KindHex},
    {"lastbsodRuntime", offsetof(ProtectInfo, lastbsodRuntime), 4, KindDec},
    {"lastsendbsodtime", offsetof(ProtectInfo, lastsendbsodtime), 8, KindHex},
    {"coreDumpZipReport", offsetof(ProtectInfo, coreDumpZipReport), 4, KindBool},
    {"isLastPagefileInFreezeVol", offsetof(ProtectInfo, isLastPagefileInFreezeVol), 4,
     KindBool},
    {"isLastVolumeCorrupt", offsetof(ProtectInfo, isLastVolumeCorrupt), 4, KindBool},
    {"iotDeviceID", offsetof(ProtectInfo, iotDeviceID), FRZ_IOT_DEVICE_ID_LEN, KindStr},
    {"iotSchoolID", offsetof(ProtectInfo, iotSchoolID), FRZ_IOT_SCHOOL_ID_LEN, KindStr},
    {"bNeedFreeze", offsetof(ProtectInfo, bNeedFreeze), 4, KindBool},
    {"bNeedUnFreeze", offsetof(ProtectInfo, bNeedUnFreeze), 4, KindBool},
    {"updateRebootCount", offsetof(ProtectInfo, updateRebootCount), 2, KindDec},
    {"startupTime", offsetof(ProtectInfo, startupTime), FRZ_STARTUP_TIME_LEN, KindStr},
    {"configVersion", offsetof(ProtectInfo, configVersion), 1, KindDec},
    {"volMaskCopy", offsetof(ProtectInfo, volMaskCopy), 4, KindHex},
    {"updatingTimeSet", offsetof(ProtectInfo, updatingTimeSet), 4, KindDec},
    {"updatingTimeNotAfter", offsetof(ProtectInfo, updatingTimeNotAfter), 4, KindDec},
};

constexpr int kFieldCount = int(sizeof(kFields) / sizeof(kFields[0]));

void *fieldPtr(ProtectInfo &info, const FieldDef &f) {
    return reinterpret_cast<unsigned char *>(&info) + f.offset;
}

const void *fieldPtr(const ProtectInfo &info, const FieldDef &f) {
    return reinterpret_cast<const unsigned char *>(&info) + f.offset;
}

// 小端读写：size < 8 时只取低字节，min(x86) 上即对应字段本身。
quint64 readUInt(const void *p, size_t size) {
    quint64 value = 0;
    std::memcpy(&value, p, size);
    return value;
}

void writeUInt(void *p, size_t size, quint64 value) {
    std::memcpy(p, &value, size);
}

QString readFixedString(const void *p, size_t size) {
    const char *s = static_cast<const char *>(p);
    size_t len = 0;
    while (len < size && s[len] != '\0')
        ++len;
    return QString::fromLocal8Bit(s, int(len));
}

void writeFixedString(void *p, size_t size, const QString &text) {
    const QByteArray bytes = text.toLocal8Bit();
    const int length = qMin(int(bytes.size()), int(size) - 1);
    std::memset(p, 0, size);
    std::memcpy(p, bytes.constData(), size_t(length));
}

QString hexText(quint64 value, size_t size) {
    return "0x"
           + QString::number(value, 16).toUpper().rightJustified(int(size) * 2,
                                                                 QChar('0'));
}

QString fieldToText(const ProtectInfo &info, const FieldDef &f) {
    const void *p = fieldPtr(info, f);
    switch (f.kind) {
    case KindHex:
        return hexText(readUInt(p, f.size), f.size);
    case KindBool:
        return readUInt(p, f.size) ? QStringLiteral("1") : QStringLiteral("0");
    case KindDec:
        return QString::number(readUInt(p, f.size));
    case KindStr:
        return readFixedString(p, f.size);
    }
    return QString();
}

bool parseUInt(const QString &text, quint64 *out) {
    const QString trimmed = text.trimmed();
    bool ok = false;
    if (trimmed.startsWith("0x", Qt::CaseInsensitive)) {
        *out = trimmed.mid(2).toULongLong(&ok, 16);
    } else {
        *out = trimmed.toULongLong(&ok, 10);
        if (!ok)
            *out = trimmed.toULongLong(&ok, 16);
    }
    return ok;
}

bool textToField(ProtectInfo &info, const FieldDef &f, const QString &text) {
    void *p = fieldPtr(info, f);
    if (f.kind == KindStr) {
        writeFixedString(p, f.size, text);
        return true;
    }

    quint64 value = 0;
    if (!parseUInt(text, &value))
        return false;
    if (f.kind == KindBool)
        value = value ? 1 : 0;
    writeUInt(p, f.size, value);
    return true;
}

// HConfigFile 的 fromBuffer 已被标记为 deprecated，这是新建空配置的唯一入口。
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#elif defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4996)
#endif
HConfigFile makeConfigFromBuffer(const unsigned char *data) {
    return HConfigFile::fromBuffer(data);
}
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#elif defined(_MSC_VER)
#pragma warning(pop)
#endif

// MD5 覆盖 MD5 字段之后的全部字节。
void computeConfigMD5(const HConfigFile &cfg,
                      unsigned char out[FRZ_CONFIG_MD5_SIZE]) {
    unsigned char buffer[FRZ_CONFIG_SIZE] = {};
    cfg.toBuffer(buffer);

    MD5 md5;
    md5.add(buffer + FRZ_CONFIG_MD5_SIZE, FRZ_CONFIG_SIZE - FRZ_CONFIG_MD5_SIZE);
    md5.getHash(out);
}

std::optional<HConfigFile> makeEmptyConfig() {
    unsigned char empty[FRZ_CONFIG_SIZE] = {};
    HConfigFile cfg = makeConfigFromBuffer(empty);

    unsigned char digest[FRZ_CONFIG_MD5_SIZE] = {};
    computeConfigMD5(cfg, digest);
    std::memcpy(cfg.md5, digest, FRZ_CONFIG_MD5_SIZE);
    return cfg;
}

QString md5ToHex(const unsigned char *data, size_t length) {
    QString hex;
    for (size_t i = 0; i < length; ++i)
        hex += QString("%1").arg(int(data[i]), 2, 16, QChar('0')).toUpper();
    return hex;
}

} // namespace

HugoFreezeFilePage::HugoFreezeFilePage(QWidget *parent)
    : FunctionPageBase(parent)
    , m_mainLayout(new QGridLayout(this))
    , m_pathEdit(new QLineEdit(this))
    , m_table(new QTableWidget(kFieldCount, 2, this))
    , m_md5Label(new QLabel(this))
    , m_statusLabel(new QLabel(this))
    , m_openButton(new QPushButton("打开", this))
    , m_newButton(new QPushButton("新建", this))
    , m_reloadButton(new QPushButton("重新载入", this))
    , m_saveButton(new QPushButton("保存", this))
    , m_saveAsButton(new QPushButton("另存为", this))
    , m_applyMaskButton(new QPushButton("应用冻结掩码", this)) {
    m_pathEdit->setReadOnly(true);

    m_table->setHorizontalHeaderLabels(QStringList() << "字段" << "值");
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setSectionResizeMode(0,
                                                      QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_table->setEditTriggers(QAbstractItemView::DoubleClicked
                             | QAbstractItemView::SelectedClicked
                             | QAbstractItemView::EditKeyPressed);

    m_mainLayout->setSpacing(12);
    m_mainLayout->setContentsMargins(20, 20, 20, 20);
}

HugoFreezeFilePage::~HugoFreezeFilePage() = default;

QString HugoFreezeFilePage::id() const { return "Hugo.FreezeFile"; }

QString HugoFreezeFilePage::name() const { return "冰点配置编辑器"; }

void HugoFreezeFilePage::init() {
    m_mainLayout->addWidget(m_pathEdit, 0, 0, 1, 4);

    auto *buttonRow = new QHBoxLayout;
    buttonRow->addWidget(m_openButton);
    buttonRow->addWidget(m_newButton);
    buttonRow->addWidget(m_reloadButton);
    buttonRow->addStretch();
    buttonRow->addWidget(m_saveButton);
    buttonRow->addWidget(m_saveAsButton);
    m_mainLayout->addLayout(buttonRow, 1, 0, 1, 4);

    m_mainLayout->addWidget(m_table, 2, 0, 1, 4);

    // 冻结卷掩码：勾选字母即置 readytoProtectVolume 对应位（C: 对应 bit 2）。
    auto *maskGroup = new QGroupBox("冻结卷掩码（勾选需要冻结的分区）", this);
    auto *maskLayout = new QGridLayout(maskGroup);
    for (int i = 0; i < 26; ++i) {
        const QChar letter = QChar::fromLatin1(static_cast<char>('A' + i));
        auto *check = new QCheckBox(letter, maskGroup);
        m_driveChecks.append(check);
        maskLayout->addWidget(check, i / 13, i % 13);
    }
    maskLayout->addWidget(m_applyMaskButton, 2, 0, 1, 13);
    m_mainLayout->addWidget(maskGroup, 3, 0, 1, 4);

    m_mainLayout->addWidget(m_md5Label, 4, 0, 1, 4);
    m_mainLayout->addWidget(m_statusLabel, 5, 0, 1, 4);
    m_mainLayout->setRowStretch(2, 1);

    connect(m_openButton, &QPushButton::clicked, this, &HugoFreezeFilePage::onOpenFile);
    connect(m_newButton, &QPushButton::clicked, this, &HugoFreezeFilePage::onNewConfig);
    connect(m_reloadButton, &QPushButton::clicked, this, &HugoFreezeFilePage::onReload);
    connect(m_saveButton, &QPushButton::clicked, this, &HugoFreezeFilePage::onSave);
    connect(m_saveAsButton, &QPushButton::clicked, this, &HugoFreezeFilePage::onSaveAs);
    connect(m_applyMaskButton, &QPushButton::clicked, this,
            &HugoFreezeFilePage::onApplyFreezeMask);

    // 启动时尝试打开系统默认配置，失败则进入未命名的空配置。
    const QString defaultPath = QString::fromWCharArray(FRZ_CONFIG_PATH);
    if (!loadFromFile(defaultPath)) {
        m_config = makeEmptyConfig();
        m_filePath.clear();
        m_dirty = false;
        refreshTable();
        updateStatus();
        m_statusLabel->setText(
            QString("无法读取 %1，已新建空配置。").arg(defaultPath));
    } else {
        m_statusLabel->setText(QString("已载入 %1").arg(defaultPath));
    }
}

bool HugoFreezeFilePage::loadFromFile(const QString &path) {
    HFreezeFileBackend file;
    file.setConfigPath(path.toStdWString());

    std::optional<HConfigFile> loaded = makeEmptyConfig();
    if (!file.getConfig(*loaded))
        return false;

    m_config = loaded;
    m_filePath = path;
    m_dirty = false;
    refreshTable();
    updateStatus();
    return true;
}

bool HugoFreezeFilePage::writeToFile(const QString &path) {
    if (!m_config)
        return false;

    // 写回前重算 MD5，保证管家/驱动读取时校验通过。
    unsigned char digest[FRZ_CONFIG_MD5_SIZE] = {};
    computeConfigMD5(*m_config, digest);
    std::memcpy(m_config->md5, digest, FRZ_CONFIG_MD5_SIZE);

    unsigned char buffer[FRZ_CONFIG_SIZE] = {};
    m_config->toBuffer(buffer);

    HFreezeFileBackend file;
    file.setConfigPath(path.toStdWString());
    return file.writeBlob(buffer, FRZ_CONFIG_SIZE);
}

bool HugoFreezeFilePage::applyTableToConfig() {
    if (!m_config)
        return false;

    ProtectInfo &info = m_config->info;
    for (int row = 0; row < kFieldCount; ++row) {
        const QTableWidgetItem *item = m_table->item(row, 1);
        if (!item)
            continue;
        if (!textToField(info, kFields[row], item->text())) {
            QMessageBox::warning(
                this, "输入无效",
                QString("字段 “%1” 的值 “%2” 无法解析。")
                    .arg(QString::fromLatin1(kFields[row].name), item->text()));
            return false;
        }
    }

    unsigned char digest[FRZ_CONFIG_MD5_SIZE] = {};
    computeConfigMD5(*m_config, digest);
    std::memcpy(m_config->md5, digest, FRZ_CONFIG_MD5_SIZE);
    return true;
}

void HugoFreezeFilePage::refreshTable() {
    if (!m_config)
        return;

    const ProtectInfo &info = m_config->info;
    for (int row = 0; row < kFieldCount; ++row) {
        if (!m_table->item(row, 0)) {
            auto *nameItem =
                new QTableWidgetItem(QString::fromLatin1(kFields[row].name));
            nameItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
            m_table->setItem(row, 0, nameItem);
        }
        if (!m_table->item(row, 1))
            m_table->setItem(row, 1, new QTableWidgetItem);
        m_table->item(row, 1)->setText(fieldToText(info, kFields[row]));
    }

    const quint32 mask = info.readytoProtectVolume;
    for (int i = 0; i < m_driveChecks.size(); ++i)
        m_driveChecks[i]->setChecked(mask & (1u << i));

    m_pathEdit->setText(m_filePath.isEmpty() ? QStringLiteral("<未命名>")
                                             : m_filePath);
}

void HugoFreezeFilePage::updateStatus() {
    if (!m_config) {
        m_md5Label->clear();
        return;
    }

    unsigned char digest[FRZ_CONFIG_MD5_SIZE] = {};
    computeConfigMD5(*m_config, digest);
    const bool valid =
        std::memcmp(digest, m_config->md5, FRZ_CONFIG_MD5_SIZE) == 0;

    m_md5Label->setText(
        QStringLiteral("MD5 存储值：%1　计算值：%2　%3%4")
            .arg(md5ToHex(m_config->md5, FRZ_CONFIG_MD5_SIZE),
                 md5ToHex(digest, FRZ_CONFIG_MD5_SIZE),
                 valid ? QStringLiteral("一致") : QStringLiteral("不一致"),
                 m_dirty ? QStringLiteral("，有未保存的修改") : QString()));
}

bool HugoFreezeFilePage::confirmDiscard() {
    if (!m_dirty)
        return true;
    return QMessageBox::question(this, "未保存的修改",
                                 "当前配置有未保存的修改，继续将丢失这些修改。是否继续？")
           == QMessageBox::Yes;
}

void HugoFreezeFilePage::onOpenFile() {
    if (!confirmDiscard())
        return;

    const QString path = QFileDialog::getOpenFileName(
        this, "打开 VolumeInfo.config", QString(),
        "VolumeInfo.config (VolumeInfo.config);;所有文件 (*.*)");
    if (path.isEmpty())
        return;

    if (!loadFromFile(path)) {
        QMessageBox::warning(
            this, "打开失败",
            QString("无法读取 %1（需要 %2 字节的配置块）。")
                .arg(path)
                .arg(FRZ_CONFIG_SIZE));
        return;
    }
    m_statusLabel->setText(QString("已载入 %1").arg(path));
}

void HugoFreezeFilePage::onNewConfig() {
    if (!confirmDiscard())
        return;

    m_config = makeEmptyConfig();
    m_filePath.clear();
    m_dirty = false;
    refreshTable();
    updateStatus();
    m_statusLabel->setText("已新建空配置。");
}

void HugoFreezeFilePage::onReload() {
    if (m_filePath.isEmpty()) {
        onNewConfig();
        return;
    }
    if (!confirmDiscard())
        return;

    if (!loadFromFile(m_filePath)) {
        QMessageBox::warning(this, "载入失败",
                             QString("无法读取 %1。").arg(m_filePath));
        return;
    }
    m_statusLabel->setText(QString("已重新载入 %1").arg(m_filePath));
}

void HugoFreezeFilePage::onSave() {
    if (!m_config)
        return;
    if (m_filePath.isEmpty()) {
        onSaveAs();
        return;
    }
    if (!applyTableToConfig())
        return;

    if (!writeToFile(m_filePath)) {
        QMessageBox::warning(this, "保存失败",
                             QString("无法写入 %1。").arg(m_filePath));
        return;
    }
    m_dirty = false;
    updateStatus();
    m_statusLabel->setText(QString("已保存到 %1").arg(m_filePath));
}

void HugoFreezeFilePage::onSaveAs() {
    if (!m_config)
        return;
    if (!applyTableToConfig())
        return;

    const QString defaultPath = m_filePath.isEmpty()
                                    ? QString::fromWCharArray(FRZ_CONFIG_PATH)
                                    : m_filePath;
    const QString path = QFileDialog::getSaveFileName(
        this, "另存为", defaultPath,
        "VolumeInfo.config (VolumeInfo.config);;所有文件 (*.*)");
    if (path.isEmpty())
        return;

    if (!writeToFile(path)) {
        QMessageBox::warning(this, "保存失败", QString("无法写入 %1。").arg(path));
        return;
    }
    m_filePath = path;
    m_dirty = false;
    refreshTable();
    updateStatus();
    m_statusLabel->setText(QString("已保存到 %1").arg(path));
}

void HugoFreezeFilePage::onApplyFreezeMask() {
    if (!m_config)
        return;
    // 先把表格里的手工修改同步进来，避免被掩码操作覆盖。
    if (!applyTableToConfig())
        return;

    quint32 mask = 0;
    for (int i = 0; i < m_driveChecks.size(); ++i) {
        if (m_driveChecks[i]->isChecked())
            mask |= (1u << i);
    }

    const bool enable = mask != 0;
    m_config = HFreezeConfig::BuildFreezeConfig(*m_config, mask, enable);
    m_dirty = true;
    refreshTable();
    updateStatus();
    m_statusLabel->setText(
        QString("冻结掩码已更新为 0x%1（%2）。")
            .arg(QString::number(mask, 16).toUpper())
            .arg(enable ? "冻结" : "解除冻结"));
}
