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
#ifndef HUGOPASSWORDPAGE_H
#define HUGOPASSWORDPAGE_H

#include "../HugoMain/functionpagebase.h"
#include "HugoUtils/HPassword.h"
#include <QComboBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTextBrowser>
#include <QWidget>
#include <string>
#include <vector>

class ManualInfoAcquirer : public InfoAcquirer {
private:
    int version;
    std::string ciphertext;
    PasswordType type;

public:
    ManualInfoAcquirer(int ver, const std::string &ct,
                       PasswordType t = PasswordType::TYPE_ADMIN);
    static bool GetRegistryMachineId(std::string &machine_id);
    std::vector<CrackTask> acquire() override;
};

class HugoPasswordPage : public FunctionPageBase {
    Q_OBJECT
public:
    explicit HugoPasswordPage(QWidget *parent = nullptr);
    ~HugoPasswordPage() override;

    QString id() const override;
    QString name() const override;

    // 初始化 UI（重写基类）
    void init() override;

private slots:
    void onCrackButtonClicked();
    void onCorrButtonClicked();

private:
    std::vector<CrackResult> doCrack(int mode, int version = 0,
                                     const std::string &cipher = "");

    QPushButton *m_crackButton;
    QTextBrowser *m_resultTextBrowser;
    QGridLayout *m_mainLayout;
    QLineEdit *m_inputMing;
    QLineEdit *m_inputMi;
    QLabel *m_isCorrLabel;
    QPushButton *m_corrButton;
    QComboBox *m_pwdMode;
};

#endif // HUGOPASSWORDPAGE_H
