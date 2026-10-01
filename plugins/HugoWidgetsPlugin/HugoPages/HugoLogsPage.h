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
#ifndef HUGOLOGSPAGE_H
#define HUGOLOGSPAGE_H

#include "../HugoMain/functionpagebase.h"
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QString>
#include <QStringList>
#include <QWidget>

/**
 * @brief Hugo 系列日志查看与清理页面（对应 HugoProgs/HugoLogs）。
 *
 * 本程序自身不产生日志，因此需要手动选择要扫描的目录（通常是各 Hugo 工具的
 * 安装目录），页面会列出其中的 Hugo*.log；另外始终包含用户目录下的 HugoDbg.log。
 * 仅涉及日志文件，不需要管理员权限。
 */
class HugoLogsPage : public FunctionPageBase {
    Q_OBJECT
public:
    explicit HugoLogsPage(QWidget *parent = nullptr);
    ~HugoLogsPage() override;

    QString id() const override;
    QString name() const override;

    void init() override;

private slots:
    void onChooseDir();
    void refresh();
    void openSelected();
    void openSelectedFolder();
    void deleteSelected();
    void deleteAll();

private:
    /// 返回所有匹配的日志文件绝对路径。
    QStringList findLogFiles() const;
    /// 当前选中项对应的文件路径，未选中返回空串。
    QString currentFilePath() const;

    QGridLayout *m_mainLayout = nullptr;
    QLineEdit *m_dirEdit = nullptr;
    QPushButton *m_browseButton = nullptr;
    QListWidget *m_listWidget = nullptr;
    QLabel *m_summaryLabel = nullptr;
    QPushButton *m_refreshButton = nullptr;
    QPushButton *m_openButton = nullptr;
    QPushButton *m_folderButton = nullptr;
    QPushButton *m_deleteSelectedButton = nullptr;
    QPushButton *m_deleteAllButton = nullptr;

    // 用户选择要扫描的目录，为空表示未选择。
    QString m_scanDir;
};

#endif // HUGOLOGSPAGE_H
