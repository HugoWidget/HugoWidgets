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
#ifndef HUGOINFOPAGE_H
#define HUGOINFOPAGE_H

#include "../HugoMain/functionpagebase.h"
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QWidget>

/**
 * @brief 希沃环境基本信息展示页面（对应 HugoProgs/HugoInfo）。
 *
 * 只读取注册表与已知路径，不修改任何内容，因此不需要管理员权限。
 */
class HugoInfoPage : public FunctionPageBase {
    Q_OBJECT
public:
    explicit HugoInfoPage(QWidget *parent = nullptr);
    ~HugoInfoPage() override;

    QString id() const override;
    QString name() const override;

    void init() override;

private slots:
    void refresh();

private:
    QLabel *addRow(const QString &title);

    QGridLayout *m_mainLayout = nullptr;
    QPushButton *m_refreshButton = nullptr;
    QLabel *m_versionLabel = nullptr;
    QLabel *m_folderLabel = nullptr;
    QLabel *m_driverFolderLabel = nullptr;
    QLabel *m_driverPathLabel = nullptr;
    QLabel *m_updateFolderLabel = nullptr;
    QLabel *m_machineIdLabel = nullptr;
    QLabel *m_coreIniLabel = nullptr;
    QLabel *m_lockIniLabel = nullptr;
    QLabel *m_lockBackupLabel = nullptr;
    QLabel *m_schoolIniLabel = nullptr;
};

#endif // HUGOINFOPAGE_H
