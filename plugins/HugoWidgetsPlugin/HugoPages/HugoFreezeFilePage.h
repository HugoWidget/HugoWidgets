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
#ifndef HUGOFREEZEFILEPAGE_H
#define HUGOFREEZEFILEPAGE_H

#include "../HugoMain/functionpagebase.h"
#include "HugoUtils/HugoFreeze/HFreezeDef.h"

#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QString>
#include <QTableWidget>
#include <QVector>
#include <QWidget>
#include <optional>

class QCheckBox;

/**
 * @brief VolumeInfo.config（ProtectInfo）编辑器（对应 HugoProgs/HugoFreezeFile）。
 *
 * 直接读写 1024 字节的冰点配置块：可编辑全部字段、以勾选方式设置冻结卷掩码，
 * 保存时重算 MD5。只能在没有冰点保护生效时使用（文件模式下驱动不会回写）。
 */
class HugoFreezeFilePage : public FunctionPageBase {
    Q_OBJECT
public:
    explicit HugoFreezeFilePage(QWidget *parent = nullptr);
    ~HugoFreezeFilePage() override;

    QString id() const override;
    QString name() const override;
    // 配置文件位于 Program Files 下，写入需要管理员权限。
    bool adminRequired() const override { return true; }

    void init() override;

private slots:
    void onOpenFile();
    void onNewConfig();
    void onReload();
    void onSave();
    void onSaveAs();
    void onApplyFreezeMask();

private:
    /// 把表格内容解析回 m_config（含重算 MD5），失败时弹窗并返回 false。
    bool applyTableToConfig();
    /// 用 m_config 刷新表格与盘符勾选状态。
    void refreshTable();
    /// 刷新 MD5 校验与路径显示。
    void updateStatus();
    bool loadFromFile(const QString &path);
    bool writeToFile(const QString &path);
    /// 有未保存修改时确认是否放弃。
    bool confirmDiscard();

    QGridLayout *m_mainLayout = nullptr;
    QLineEdit *m_pathEdit = nullptr;
    QTableWidget *m_table = nullptr;
    QVector<QCheckBox *> m_driveChecks;
    QLabel *m_md5Label = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_openButton = nullptr;
    QPushButton *m_newButton = nullptr;
    QPushButton *m_reloadButton = nullptr;
    QPushButton *m_saveButton = nullptr;
    QPushButton *m_saveAsButton = nullptr;
    QPushButton *m_applyMaskButton = nullptr;

    // HConfigFile 的默认构造为私有，只能用 fromBuffer 桥接，故用 optional 承载。
    std::optional<HConfigFile> m_config;
    QString m_filePath;
    bool m_dirty = false;
};

#endif // HUGOFREEZEFILEPAGE_H
