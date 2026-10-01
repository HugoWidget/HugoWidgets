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
#include "HugoLogsPage.h"

#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QLocale>
#include <QMessageBox>
#include <QUrl>

HugoLogsPage::HugoLogsPage(QWidget *parent)
    : FunctionPageBase(parent)
    , m_mainLayout(new QGridLayout(this))
    , m_dirEdit(new QLineEdit(this))
    , m_browseButton(new QPushButton("选择目录", this))
    , m_listWidget(new QListWidget(this))
    , m_summaryLabel(new QLabel("尚未扫描", this))
    , m_refreshButton(new QPushButton("刷新", this))
    , m_openButton(new QPushButton("用记事本打开", this))
    , m_folderButton(new QPushButton("打开所在文件夹", this))
    , m_deleteSelectedButton(new QPushButton("删除选中", this))
    , m_deleteAllButton(new QPushButton("全部删除", this)) {
    m_dirEdit->setReadOnly(true);
    m_dirEdit->setPlaceholderText("未选择目录");
    m_listWidget->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_mainLayout->setSpacing(15);
    m_mainLayout->setContentsMargins(20, 20, 20, 20);
}

HugoLogsPage::~HugoLogsPage() = default;

QString HugoLogsPage::id() const { return "Hugo.Logs"; }

QString HugoLogsPage::name() const { return "日志管理"; }

void HugoLogsPage::init() {
    m_mainLayout->addWidget(m_dirEdit, 0, 0, 1, 3);
    m_mainLayout->addWidget(m_browseButton, 0, 3);
    m_mainLayout->addWidget(m_listWidget, 1, 0, 1, 4);
    m_mainLayout->addWidget(m_summaryLabel, 2, 0, 1, 1);
    m_mainLayout->addWidget(m_refreshButton, 2, 1);
    m_mainLayout->addWidget(m_openButton, 2, 2);
    m_mainLayout->addWidget(m_folderButton, 2, 3);
    m_mainLayout->addWidget(m_deleteSelectedButton, 3, 1);
    m_mainLayout->addWidget(m_deleteAllButton, 3, 2);
    m_mainLayout->setColumnStretch(0, 1);
    m_mainLayout->setRowStretch(1, 1);

    connect(m_browseButton, &QPushButton::clicked, this, &HugoLogsPage::onChooseDir);
    connect(m_refreshButton, &QPushButton::clicked, this, &HugoLogsPage::refresh);
    connect(m_openButton, &QPushButton::clicked, this, &HugoLogsPage::openSelected);
    connect(m_folderButton, &QPushButton::clicked, this,
            &HugoLogsPage::openSelectedFolder);
    connect(m_deleteSelectedButton, &QPushButton::clicked, this,
            &HugoLogsPage::deleteSelected);
    connect(m_deleteAllButton, &QPushButton::clicked, this,
            &HugoLogsPage::deleteAll);

    refresh();
}

void HugoLogsPage::onChooseDir() {
    const QString dir = QFileDialog::getExistingDirectory(
        this, "选择要扫描日志的目录",
        m_scanDir.isEmpty() ? QDir::homePath() : m_scanDir);
    if (dir.isEmpty())
        return;

    m_scanDir = dir;
    m_dirEdit->setText(dir);
    m_dirEdit->setToolTip(dir);
    refresh();
}

QStringList HugoLogsPage::findLogFiles() const {
    QStringList files;

    // 用户选定目录下的 Hugo*.log（本程序自身不产生日志，故必须手动指定目录）。
    if (!m_scanDir.isEmpty()) {
        QDir scanDir(m_scanDir);
        const QFileInfoList entries =
            scanDir.entryInfoList(QStringList() << "Hugo*.log", QDir::Files, QDir::Name);
        for (const QFileInfo &info : entries)
            files << info.absoluteFilePath();
    }

    // 用户目录下的 HugoDbg.log
    QDir homeDir(QDir::homePath());
    const QFileInfo debugLog(homeDir.filePath("HugoDbg.log"));
    if (debugLog.exists())
        files << debugLog.absoluteFilePath();

    files.removeDuplicates();
    return files;
}

void HugoLogsPage::refresh() {
    m_listWidget->clear();

    const QStringList files = findLogFiles();
    qint64 totalSize = 0;
    for (const QString &path : files) {
        const QFileInfo info(path);
        totalSize += info.size();
        auto *item = new QListWidgetItem(
            QString("%1    (%2, %3)")
                .arg(path)
                .arg(QLocale().formattedDataSize(info.size()))
                .arg(info.lastModified().toString("yyyy-MM-dd HH:mm:ss")));
        item->setData(Qt::UserRole, path);
        m_listWidget->addItem(item);
    }

    if (m_scanDir.isEmpty())
        m_summaryLabel->setText("请先选择要扫描日志的目录");
    else
        m_summaryLabel->setText(files.isEmpty()
                                    ? QStringLiteral("未找到日志文件")
                                    : QString("共 %1 个日志文件，合计 %2")
                                          .arg(files.size())
                                          .arg(QLocale().formattedDataSize(totalSize)));
}

QString HugoLogsPage::currentFilePath() const {
    QListWidgetItem *item = m_listWidget->currentItem();
    return item ? item->data(Qt::UserRole).toString() : QString();
}

void HugoLogsPage::openSelected() {
    const QString path = currentFilePath();
    if (path.isEmpty()) {
        QMessageBox::information(this, "提示", "请先选择一个日志文件。");
        return;
    }
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path)))
        QMessageBox::warning(this, "打开失败", "无法打开：" + path);
}

void HugoLogsPage::openSelectedFolder() {
    const QString path = currentFilePath();
    if (path.isEmpty()) {
        QMessageBox::information(this, "提示", "请先选择一个日志文件。");
        return;
    }
    QDesktopServices::openUrl(
        QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
}

void HugoLogsPage::deleteSelected() {
    const QList<QListWidgetItem *> items = m_listWidget->selectedItems();
    if (items.isEmpty()) {
        QMessageBox::information(this, "提示", "请先选择要删除的日志文件。");
        return;
    }

    if (QMessageBox::question(this, "确认删除",
                              QString("确定要删除选中的 %1 个日志文件吗？")
                                  .arg(items.size()))
        != QMessageBox::Yes)
        return;

    int failed = 0;
    for (QListWidgetItem *item : items) {
        const QString path = item->data(Qt::UserRole).toString();
        if (!QFile::remove(path))
            ++failed;
    }

    if (failed > 0)
        QMessageBox::warning(this, "删除失败",
                             QString("有 %1 个文件删除失败（可能被占用）。").arg(failed));
    refresh();
}

void HugoLogsPage::deleteAll() {
    const QStringList files = findLogFiles();
    if (files.isEmpty()) {
        QMessageBox::information(this, "提示", "没有可删除的日志文件。");
        return;
    }

    if (QMessageBox::question(
            this, "确认删除",
            QString("确定要删除全部 %1 个日志文件吗？此操作不可撤销。").arg(files.size()))
        != QMessageBox::Yes)
        return;

    int failed = 0;
    for (const QString &path : files) {
        if (!QFile::remove(path))
            ++failed;
    }

    if (failed > 0)
        QMessageBox::warning(this, "删除失败",
                             QString("有 %1 个文件删除失败（可能被占用）。").arg(failed));
    refresh();
}
