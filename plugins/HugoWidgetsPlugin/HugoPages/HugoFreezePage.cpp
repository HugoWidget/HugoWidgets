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
#include "hugofreezepage.h"
#include "HugoPages/HFreezeNone.h"
#include "HugoPages/HFreezeApiEx.h"
#include "ui_hugofreezepage.h"
#include <QMessageBox>
#include <QPushButton>

HFreezeApiEx *HugoFreezePage::m_freezeApi = nullptr;
HFreezeDriver *HugoFreezePage::m_freezeDriver = nullptr;
HFreezeNone *HugoFreezePage::m_freezeNone = nullptr;

HugoFreezePage::HugoFreezePage(QWidget *parent)
    : FunctionPageBase(parent), ui(new Ui::HugoFreezePage) {
    ui->setupUi(this);
    connect(ui->m_comboFreezeMode, &QComboBox::currentTextChanged, this,
            &HugoFreezePage::onComboFreezeModeCurrentTextChanged);
    ui->m_comboFreezeMode->addItems({"None", "Api", "Driver"});

    const auto diskList = QStorageInfo::mountedVolumes();
    int validDiskCount = 0;
    for (const QStorageInfo &si : diskList) {
        const QString rootPath = si.rootPath();
        if (rootPath.isEmpty())
            continue;
        if (::GetDriveTypeA(rootPath.toStdString().c_str()) != DRIVE_FIXED)
            continue;

        const QChar driveLetterChar = rootPath.at(0).toUpper();
        const wchar_t driveLetter = driveLetterChar.toLatin1();

        auto *btn = new QDiskButton;
        m_diskBtns.append(btn);

        const qint64 totalMB = si.bytesTotal() / 1024 / 1024;
        const qint64 freeMB = si.bytesFree() / 1024 / 1024;
        btn->setDriveInfo(QString(driveLetterChar), totalMB, freeMB);
        btn->setStatus(DriveFreezeState::Unknown);

        connect(btn, &QDiskButton::checkStateChanged, this, [this]() {
            if(ui->m_checkFreeze->isChecked())return;
            QDiskButton *btn = qobject_cast<QDiskButton *>(sender());

            if (btn->getDriveLetter() == L'C') {
                if (btn->isChecked())
                    return;
                else {
                    for (auto *btn2 : std::as_const(m_diskBtns)) {
                        if (btn2->getDriveLetter() != L'C')
                            btn2->setChecked(false);
                    }
                    return;
                }
            }
            if (!btn->isChecked())
                return;
            for (auto *btn2 : std::as_const(m_diskBtns)) {
                if (btn2->getDriveLetter() == L'C')
                    btn2->setChecked(true);
            }
        });
        ui->m_layoutDisks->addWidget(btn, validDiskCount / 3, validDiskCount % 3);
        ++validDiskCount;
    }
    const int rows = (validDiskCount + 2) / 3;
    ui->widget->setMinimumHeight(rows * 130);
}

HugoFreezePage::~HugoFreezePage() { delete ui; }

QString HugoFreezePage::id() const { return "Hugo.Freeze"; }

QString HugoFreezePage::name() const { return "希沃冰点管理"; }

void HugoFreezePage::onComboFreezeModeCurrentTextChanged(const QString &arg1) {
    if (m_freeze) {
        m_freeze->Cleanup();
        m_freeze = nullptr;
    }
    if (arg1 == "Api") {
        if (!m_freezeApi) {
            m_freezeApi = new HFreezeApiEx;
        }
        ui->m_checkFreeze->setChecked(false);
        ui->m_checkFreeze->setEnabled(false);
        m_freeze = m_freezeApi;
    } else if (arg1 == "Driver") {
        // Driver 模式需要管理员权限，非管理员运行时给出一次性提示。
        if (!m_driverAdminWarned && !isRunningAsAdmin()) {
            m_driverAdminWarned = true;
            QMessageBox::warning(
                this, "需要管理员权限",
                "Driver 模式需要以管理员身份运行本程序，"
                "否则无法加载和控制磁盘过滤驱动。");
        }
        if (!m_freezeDriver) {
            m_freezeDriver = new HFreezeDriver;
        }
        ui->m_checkFreeze->setEnabled(true);
        m_freeze = m_freezeDriver;
    } else if (arg1 == "None") {
        if (!m_freezeNone) {
            m_freezeNone = new HFreezeNone;
        }
        ui->m_checkFreeze->setEnabled(true);
        m_freeze = m_freezeNone;
    }
    if (m_freeze) {
        m_freeze->Init();
    }
}

void HugoFreezePage::refresh() {
    auto res = m_freeze->GetFreezeState();

    int i = 0;
    for (auto *btnDisk : std::as_const(m_diskBtns)) {
        wchar_t letter = btnDisk->getDriveLetter();
        if (res.diskInfos.find(letter) == res.diskInfos.end()) {
            btnDisk->hide();
            continue;
        }
        btnDisk->show();
        auto x = res.diskInfos[letter];
        btnDisk->setDriveInfo(QString(1, char(letter)), x.bytesTotal, x.bytesFree);
        btnDisk->setStatus(x.state);
        ui->m_layoutDisks->addWidget(btnDisk, i / 3, i % 3);
        i++;
    }
    ui->m_labelMessage->setText(QString::fromStdWString(res.msg));
}

void HugoFreezePage::on_m_btnRefresh_clicked() {
    ui->m_btnRefresh->setDisabled(true);
    refresh();
    ui->m_btnRefresh->setDisabled(false);
}

void HugoFreezePage::on_m_btnSet_clicked() {
    QStringList driveLetters;
    for (auto *btn : std::as_const(m_diskBtns)) {
        if (btn->isChecked())
            driveLetters.push_back(QString(1, (char)btn->getDriveLetter()));
    }
    enableAllButtons(false);
    ui->m_comboFreezeMode->setDisabled(true);
    auto res = m_freeze->SetFreezeState(driveLetters.join("").toStdWString());
    refresh();
    ui->m_labelMessage->setText(QString::fromStdWString(res.msg));
    enableAllButtons(true);
    ui->m_comboFreezeMode->setDisabled(false);
}

void HugoFreezePage::enableAllButtons(bool enable) {
    ui->m_btnRefresh->setEnabled(enable);
    ui->m_btnTry->setEnabled(enable);
    ui->m_btnSet->setEnabled(enable);
}
