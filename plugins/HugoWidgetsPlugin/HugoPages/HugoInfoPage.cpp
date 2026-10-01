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
#include "HugoInfoPage.h"

#include "HugoUtils/HInfo.h"

#include <QLabel>
#include <QString>
#include <QStringList>
#include <filesystem>

namespace {

/// 把 optional<filesystem::path> 转成显示文本。
QString pathToText(const std::optional<std::filesystem::path> &path) {
    if (!path.has_value())
        return QStringLiteral("[未找到]");
    return QString::fromStdWString(path->wstring());
}

/// 把 optional<wstring> 转成显示文本。
QString textToText(const std::optional<std::wstring> &text) {
    if (!text.has_value())
        return QStringLiteral("[未找到]");
    return QString::fromStdWString(*text);
}

} // namespace

HugoInfoPage::HugoInfoPage(QWidget *parent)
    : FunctionPageBase(parent)
    , m_mainLayout(new QGridLayout(this))
    , m_refreshButton(new QPushButton("刷新", this)) {
    m_mainLayout->setSpacing(10);
    m_mainLayout->setContentsMargins(20, 20, 20, 20);
    m_mainLayout->setColumnStretch(1, 1);
}

HugoInfoPage::~HugoInfoPage() = default;

QString HugoInfoPage::id() const { return "Hugo.Info"; }

QString HugoInfoPage::name() const { return "希沃信息"; }

QLabel *HugoInfoPage::addRow(const QString &title) {
    const int row = m_mainLayout->rowCount();

    auto *titleLabel = new QLabel(title + "：", this);
    titleLabel->setAlignment(Qt::AlignRight | Qt::AlignTop);

    auto *valueLabel = new QLabel(QStringLiteral("[未找到]"), this);
    valueLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);
    valueLabel->setWordWrap(true);

    m_mainLayout->addWidget(titleLabel, row, 0);
    m_mainLayout->addWidget(valueLabel, row, 1);
    return valueLabel;
}

void HugoInfoPage::init() {
    m_versionLabel = addRow("SeewoService 版本");
    m_folderLabel = addRow("SeewoService 目录");
    m_driverFolderLabel = addRow("SeewoDriverService 目录");
    m_driverPathLabel = addRow("DriverService.exe 路径");
    m_updateFolderLabel = addRow("Easiupdate3 目录");
    m_machineIdLabel = addRow("MachineId");
    m_coreIniLabel = addRow("SeewoCore.ini 路径");
    m_lockIniLabel = addRow("SeewoLockConfig.ini 路径");
    m_lockBackupLabel = addRow(".lock_backup 路径");
    m_schoolIniLabel = addRow("school.ini 路径");

    const int row = m_mainLayout->rowCount();
    m_mainLayout->addWidget(m_refreshButton, row, 1, Qt::AlignLeft);
    m_mainLayout->setRowStretch(row + 1, 1);

    connect(m_refreshButton, &QPushButton::clicked, this, &HugoInfoPage::refresh);
    refresh();
}

void HugoInfoPage::refresh() {
    m_versionLabel->setText(textToText(HInfo::getHugoVersion()));
    m_folderLabel->setText(pathToText(HInfo::getHugoFolder()));
    m_driverFolderLabel->setText(pathToText(HInfo::getHugoProtectDriverFolder()));
    m_driverPathLabel->setText(pathToText(HInfo::getHugoProtectDriverPath()));

    const auto updateDirs = HInfo::getHugoUpdateFolder();
    if (updateDirs.empty()) {
        m_updateFolderLabel->setText(QStringLiteral("[未找到]"));
    } else {
        QStringList lines;
        for (const auto &dir : updateDirs)
            lines << QString::fromStdWString(dir.wstring());
        m_updateFolderLabel->setText(QString("%1 个：\n%2")
                                         .arg(updateDirs.size())
                                         .arg(lines.join("\n")));
    }

    const auto machineId = HInfo::GetMachineId();
    m_machineIdLabel->setText(
        machineId.has_value()
            ? QString::fromStdString(*machineId)
            : QStringLiteral("[未找到]"));

    m_coreIniLabel->setText(pathToText(HInfo::GetSeewoCoreIniPath()));
    m_lockIniLabel->setText(pathToText(HInfo::GetLockConfigIniPath()));
    m_lockBackupLabel->setText(pathToText(HInfo::GetLockConfigIniPath2()));
    m_schoolIniLabel->setText(pathToText(HInfo::GetSeewoSchoolFilePath()));
}
