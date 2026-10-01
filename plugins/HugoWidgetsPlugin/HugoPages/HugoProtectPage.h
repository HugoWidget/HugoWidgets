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
#ifndef HUGOPROTECTPAGE_H
#define HUGOPROTECTPAGE_H

#include "../HugoMain/functionpagebase.h"
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QWidget>

/**
 * @brief 希沃文件保护开关页面。
 *
 * 通过 DriverService 安装/卸载文件保护驱动，该操作需要管理员权限，
 * 因此 adminRequired() 返回 true，由宿主在打开页面时提示。
 */
class HugoProtectPage : public FunctionPageBase {
    Q_OBJECT
public:
    explicit HugoProtectPage(QWidget *parent = nullptr);
    ~HugoProtectPage() override;

    QString id() const override;
    QString name() const override;
    bool adminRequired() const override { return true; }

    void init() override;

private slots:
    void onEnableProtect();
    void onDisableProtect();
    void checkProtectStatus();

private:
    bool executeProtectOperation(int operation);

    QTimer *m_checkTimer = nullptr;
    QPushButton *m_btnEnable = nullptr;
    QPushButton *m_btnDisable = nullptr;
    QLabel *m_resultLabel = nullptr;
    QGridLayout *m_mainLayout = nullptr;
    QLabel *m_isEnableLabel = nullptr;
};

#endif // HUGOPROTECTPAGE_H
