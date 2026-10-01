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
#ifndef FUNCTIONPAGEBASE_H
#define FUNCTIONPAGEBASE_H
#include "WinUtils/WinPch.h"
#include "WinUtils/WinUtils.h"

#include <QWidget>
#include <QString>

using namespace WinUtils;

/**
 * @brief 功能页面基类。
 *
 * 各插件页面继承本类，由宿主 HugoMainWidget 放入标签页展示。
 * 需要管理员权限的页面重写 adminRequired()，宿主会在打开时给出提示。
 */
class FunctionPageBase : public QWidget {
    Q_OBJECT
public:
    explicit FunctionPageBase(QWidget *parent = nullptr) : QWidget(parent) {}
    virtual ~FunctionPageBase() {}

    virtual void init() {}
    virtual void cleanup() {}

    virtual QString id() const = 0;
    virtual QString name() const = 0;

    /// 该页面的功能是否需要管理员权限才能正常执行。
    virtual bool adminRequired() const { return false; }

    /// 当前进程是否以管理员身份运行。
    static bool isRunningAsAdmin();

signals:
    void closeRequested();
};

inline bool FunctionPageBase::isRunningAsAdmin() {
    return IsCurrentProcessAdmin();
}

Q_DECLARE_METATYPE(FunctionPageBase*)
#endif // FUNCTIONPAGEBASE_H
