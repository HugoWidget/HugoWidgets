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
#include "hugomainwidget.h"
#include "IHugoMain.h"
#include "WECore/config/WConfig.h"
#include "WECore/config/WConfigItemWidget.h"
#include "WECore/config/WConfigTemplate.h"
#include "WECore/config/WConfigWidget.h"
#include "WECore/plugin/wplugin.h"
#include "WECore/plugin/wplugindata.h"
#include "WECore/style/wstyle.h"
#include "WECore/utils/wpath.h"

#include "WECore/metadata/wmetadocument.h"
#include "WECore/plugin/wpluginmanager.h"
#include "WECore/utils/flowlayout.h"
#include "WECore/we/we.h"
#include "WECore/widget/wwidgetmanager.h"
#include <QAction>
#include <QApplication>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPushButton>
#include <QStyle>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWidget>
using namespace we;
using namespace we::Consts;
using namespace we::config;

HugoMainWidget::HugoMainWidget(WEBase *base, QWidget *parent)
    : QWidget(parent) {

    auto createPage = [this](FunctionPageBase *funcpage) {
        m_allPagesById[funcpage->id()] = funcpage;
        funcpage->init();
    };
    auto initPlugin = [&]() {
        auto man = PClass->pluginManager();
        auto insts = man->allPluginsInst();
        foreach (auto inst, insts) {
            if (inst == PPlugin)
                continue;
            if (!man->loadPlugin(inst))
                continue;
            man->initPlugin(inst);
        }
    };
    auto wmgr = PClass->widgetManager();

    // Subscribe to extension topics
    SubscribeFunc func = [&](const WEvent &ev) {
        createPage((FunctionPageBase *)ev.msg.object);
    };
    wmgr->subscribe(HugoWidgets::Consts::Event::AddPage, this, func);
    initPlugin();
    mainWindow = new QMainWindow();
    mainWindow->setWindowTitle("HugoWidgets");
    mainWindow->resize(800, 600);
    createMenuBar();
    createCentralWidget();
    mainWindow->show();
    connect(mainWindow, &QMainWindow::close, []() {
        QMetaObject::invokeMethod(qApp, "quit", Qt::QueuedConnection);
    });
}

HugoMainWidget::~HugoMainWidget() {
    delete mainWindow;
    qDeleteAll(m_allPagesById);
}

void HugoMainWidget::initWidget() {
    PClass->widgetManager()->setAttr(this, Widget::Name, "HugoMainWidget");
}

void HugoMainWidget::createMenuBar() {
    QMenuBar *menuBar = new QMenuBar(mainWindow);
    mainWindow->setMenuBar(menuBar);

    QMenu *fileMenu = menuBar->addMenu("文件");
    QAction *exitAction = fileMenu->addAction("退出");
    connect(exitAction, &QAction::triggered, mainWindow, &QMainWindow::close);

    QMenu *helpMenu = menuBar->addMenu("帮助");
    QAction *aboutAction = helpMenu->addAction("关于");
    QAction *settingsAction = helpMenu->addAction("设置");
    connect(aboutAction, &QAction::triggered, []() {
        QMessageBox::about(nullptr, "关于",
                           "HugoWidgets\n"
                           "希沃增强与补充工具\n"
                           "源代码仓库:https://github.com/HugoWidget/HugoWidgets\n"
                           "Copyright © 2026 HugoWidget\n"
                           "All rights reserved\n"
                           "GPLv3 许可证");
    });
    connect(settingsAction, &QAction::triggered, this,
            &HugoMainWidget::openSettings);

    // 标题栏（菜单栏右上角）显示当前是否以管理员身份运行。
    const bool isAdmin = FunctionPageBase::isRunningAsAdmin();
    auto *adminLabel = new QLabel(isAdmin ? "● 管理员" : "○ 非管理员", menuBar);
    adminLabel->setContentsMargins(0, 0, 8, 0);
    adminLabel->setStyleSheet(isAdmin ? "color:#2e7d32;" : "color:#c62828;");
    adminLabel->setToolTip(isAdmin
                               ? "当前以管理员权限运行"
                               : "当前未以管理员权限运行，需要管理员权限的功能不可用");
    menuBar->setCornerWidget(adminLabel, Qt::TopRightCorner);
}

/**
 * @brief 打开应用设置对话框。
 *
 * 与参考实现（WidgetExplorer/LightWidget）保持一致的分层：
 * - 宿主模板（configTemplate）只描述本对话框在配置文件之上补充的内容，
 *   即“说明”子页与根级元数据；
 * - 应用级条目（默认主界面 / 界面语言 / 缩放 / 字体）以及 WStyle 提供的
 *   Style 小节属于 config/config.json 本身，由一份无存储后端的子配置描述，
 *   并挂载到宿主配置的根上，从而保持配置文件的扁平结构。
 */
void HugoMainWidget::openSettings() {
    static WConfig *config = new WConfig;
    if (!config) {
        qWarning() << "Failed to get WConfig instance.";
        return;
    }

    // ---- 宿主模板：本对话框额外贡献的内容 ----
    WConfigTemplate configTemplate;
    configTemplate.addAction(
        "Info", "Info",
        WConfigItemInfo()
            .displayName("说明")
            .description("HugoWidgets 希沃功能设置暂未开发，现仅有基础设置。")
            .callback([this]() {
                QMessageBox::information(
                    this, "提示",
                    "HugoWidgets 希沃功能设置暂未开发，现仅有基础设置。");
            }));
    configTemplate.setViewerMeta("", "设置", "设置根目录");
    configTemplate.setViewerMeta("Info", "更多", "更多");

    // ---- config/config.json 由子配置描述 ----
    // 子配置无存储后端，挂载到宿主根，使应用级条目与 Style 小节成为根的直接成员，
    // 配置文件保持应用启动时读取的扁平结构。模板的生命周期需长于子配置，因为文档
    // 只持有模板指针。
    static WConfig *jsonConfig = nullptr;
    static WConfigTemplate *jsonTemplate = nullptr;
    if (!jsonConfig) {
        const QString mainWidget = WE::inst()
                                       ->getWEClass()
                                       ->configManager()
                                       ->get(Config::DefaultMain)
                                       .toString();
        jsonTemplate = new WConfigTemplate;
        jsonTemplate->addString(
            "", Config::DefaultMain,
            WConfigItemInfo().defaultValue(mainWidget).displayName("默认主界面"));
        // 应用在启动时读取该项并安装对应翻译，因此重启后才生效。
        jsonTemplate->addSelect("", Config::Language,
                                WConfigItemInfo()
                                    .defaultValue("zh_CN")
                                    .displayName("界面语言")
                                    .description("重启后生效")
                                    .options(QStringList() << "zh_CN" << "en_US")
                                    .property(Property::RestartRequired));
        jsonTemplate->addDouble(
            "", Config::Scale,
            WConfigItemInfo().defaultValue(1.0).decimalPlaces(1).displayName(
                "缩放"));
        jsonTemplate->addInt(
            "", Config::Font,
            WConfigItemInfo().defaultValue(96).displayName("字体缩放"));
        // WStyle 提供 Style 小节的模板；它自身不持有配置。
        we::style::WStyle::buildTemplate(*jsonTemplate, Config::Style);
        jsonConfig = new WConfig;
        jsonConfig->applyTemplate(jsonTemplate);
    }
    if (!jsonConfig->isMounted())
        config->mountSubConfig(QString(), jsonConfig); // 必须在 initialize() 之前
    config->initialize(WPath().getModuleFolder() + Config::ConfigPath,
                       &configTemplate);

    auto *settingsWidget = new WConfigWidget(config, this);
    settingsWidget->setWindowTitle("设置");
    settingsWidget->resize(760, 560);
    // 关闭时删除：销毁该控件会释放根查看器锁，否则每次打开都会累加锁计数。
    settingsWidget->setAttribute(Qt::WA_DeleteOnClose);
    // 保存成功可能改变了外观：重新读取 Style 小节并立即应用。
    connect(settingsWidget, &QDialog::accepted, settingsWidget, []() {
        if (auto *style = we::style::WStyle::active())
            style->applyFromValues(
                config->document()->toVariant().toMap().value(Config::Style).toMap());
    });
    settingsWidget->show();
    config->setParent(this);
}

void HugoMainWidget::createCentralWidget() {
    tabWidget = new QTabWidget(mainWindow);
    tabWidget->tabBar()->setMovable(true);
    tabWidget->setTabsClosable(true);
    connect(tabWidget, &QTabWidget::tabCloseRequested, this,
            &HugoMainWidget::onTabCloseRequested);
    mainWindow->setCentralWidget(tabWidget);
    addHomePage();
}

void HugoMainWidget::addHomePage() {
    QWidget *homePage = new QWidget();
    QVBoxLayout *mainLayout = new QVBoxLayout(homePage);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);

    QLabel *titleLabel = new QLabel("HugoWidgets");
    titleLabel->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
    QFont font = titleLabel->font();
    font.setPointSize(14);
    titleLabel->setFont(font);
    mainLayout->addWidget(titleLabel);

    // 按钮容器
    QWidget *buttonContainer = new QWidget();
    FlowLayout *flowLayout = new FlowLayout(buttonContainer, 10, 15, 10);
    flowLayout->setAlignment(Qt::AlignHCenter);
    buttonContainer->setLayout(flowLayout);

    for (auto it = m_allPagesById.begin(); it != m_allPagesById.end(); ++it) {
        FunctionPageBase *page = it.value();
        QPushButton *btn = new QPushButton(page->name());
        btn->setMaximumWidth(200);
        btn->setFixedHeight(50);
        btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        connect(btn, &QPushButton::clicked,
                [this, id = page->id()]() { onButtonClicked(id); });
        flowLayout->addWidget(btn);
    }

    mainLayout->addWidget(buttonContainer);
    mainLayout->addStretch();

    tabWidget->addTab(homePage, "首页");
}

void HugoMainWidget::onButtonClicked(const QString &functionId) {
    if (m_openPages.contains(functionId)) {
        if (FunctionPageBase *page = m_allPagesById.value(functionId))
            tabWidget->setCurrentWidget(page);
        return;
    }
    openFunctionPageById(functionId);
}

void HugoMainWidget::onClosePageRequested(const QString &functionId) {
    if (!m_openPages.contains(functionId))
        return;

    FunctionPageBase *page = m_allPagesById.value(functionId);
    if (page && tabWidget) {
        int idx = tabWidget->indexOf(page);
        if (idx != -1) {
            tabWidget->removeTab(idx);
            m_openPages.remove(functionId);
            if (m_pageConnections.contains(functionId)) {
                disconnect(m_pageConnections[functionId]);
                m_pageConnections.remove(functionId);
            }
        }
    }
}

void HugoMainWidget::onTabCloseRequested(int tabIndex) {
    if (tabIndex == 0)
        return;

    QWidget *widget = tabWidget->widget(tabIndex);
    for (auto it = m_allPagesById.begin(); it != m_allPagesById.end(); ++it) {
        if (it.value() == widget) {
            onClosePageRequested(it.key());
            break;
        }
    }
}

FunctionPageBase *
HugoMainWidget::openFunctionPageById(const QString &functionId) {
    if (!m_allPagesById.contains(functionId))
        return nullptr;

    FunctionPageBase *page = m_allPagesById[functionId];
    if (!page)
        return nullptr;

    // 需要管理员权限的页面：非管理员运行时给出一次提示。
    if (page->adminRequired() && !FunctionPageBase::isRunningAsAdmin() &&
        !m_adminWarnedPages.contains(functionId)) {
        m_adminWarnedPages.insert(functionId);
        QMessageBox::warning(
            mainWindow, "需要管理员权限",
            QString("“%1”需要以管理员身份运行才能正常使用。\n"
                    "当前为非管理员权限，部分操作可能失败。")
                .arg(page->name()));
    }

    if (!m_openPages.contains(functionId)) {
        tabWidget->addTab(page, page->name());
        m_openPages.insert(functionId);
        QMetaObject::Connection conn = connect(
            page, &FunctionPageBase::closeRequested, this,
            [this, functionId]() { onClosePageRequested(functionId); });
        m_pageConnections[functionId] = conn;
        tabWidget->setCurrentWidget(page);
    } else {
        tabWidget->setCurrentWidget(page);
    }
    return page;
}
