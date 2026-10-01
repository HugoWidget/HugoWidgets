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
#ifndef IHUGOMMAIN_H
#define IHUGOMMAIN_H

/**
 * @brief 主界面插件（HugoMain）对外共享的事件常量。
 *
 * 功能页插件通过这些常量与主界面通信，避免在两端硬编码字符串。
 */
namespace HugoWidgets {
namespace Consts {
namespace Event {
/// 功能页插件向主界面发布功能页的主题，消息对象为 FunctionPageBase*。
constexpr auto AddPage = "hugo.hugowidget.hugowidgets.addpage";
} // namespace Event
} // namespace Consts
} // namespace HugoWidgets

#endif // IHUGOMMAIN_H
