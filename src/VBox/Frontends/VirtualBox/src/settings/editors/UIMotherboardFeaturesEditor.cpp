/* $Id: UIMotherboardFeaturesEditor.cpp 113160 2026-02-25 14:16:00Z sergey.dubov@oracle.com $ */
/** @file
 * VBox Qt GUI - UIMotherboardFeaturesEditor class implementation.
 */

/*
 * Copyright (C) 2006-2026 Oracle and/or its affiliates.
 *
 * This file is part of VirtualBox base platform packages, as
 * available from https://www.virtualbox.org.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, in version 3 of the
 * License.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see <https://www.gnu.org/licenses>.
 *
 * SPDX-License-Identifier: GPL-3.0-only
 */

/* Qt includes: */
#include <QCheckBox>
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>

/* GUI includes: */
#include "UIFilePathSelector.h"
#include "UIIconPool.h"
#include "UIMotherboardFeaturesEditor.h"
#include "UINotificationQuestion.h"

/* COM includes: */
#include "KPlatformArchitecture.h"

namespace
{
    /** Built-in Custom RGB UEFI firmware identifier (HyperBox). */
    const char *s_pszEfiRomCustomRgb = "VBoxEFI-amd64-CUSTOM-RGB.fd";
    /** Built-in full Libreboot firmware identifier (HyperBox). */
    const char *s_pszFirmwareLibreboot = "HyperBox-Libreboot-amd64.rom";
    /** Sentinel combo item data for selecting an external custom UEFI/BIOS file. */
    const char *s_pszEfiRomCustomFileSentinel = "__custom_file__";

    /** Built-in Apple SMC spoofing profiles (HyperBox). */
    const char *s_apszSmcProfiles[] =
    {
        "iMacPro1,1",
        "MacPro7,1",
        "iMac20,1",
        "MacBookPro16,1",
        "MacBookPro11,3",
        "VirtualBox",
        "off"
    };
}


UIMotherboardFeaturesEditor::UIMotherboardFeaturesEditor(QWidget *pParent /* = 0 */)
    : UIEditor(pParent)
    , m_fEnableIoApic(false)
    , m_fEnableUtcTime(false)
    , m_fEnableEfi(false)
    , m_fEnableSecureBoot(false)
    , m_pLayout(0)
    , m_pLabel(0)
    , m_pCheckBoxEnableIoApic(0)
    , m_pCheckBoxEnableUtcTime(0)
    , m_pCheckBoxEnableEfi(0)
    , m_pLabelEfiFirmware(0)
    , m_pComboEfiFirmware(0)
    , m_pLabelCustomEfiPath(0)
    , m_pSelectorCustomEfiPath(0)
    , m_pCheckBoxEnableSecureBoot(0)
    , m_pPushButtonResetSecureBoot(0)
    , m_pLabelSmcProfile(0)
    , m_pComboSmcProfile(0)
    , m_pCheckBoxSmcCustomOverrides(0)
    , m_pLabelSmcRevision(0)
    , m_pEditSmcRevision(0)
    , m_pLabelSmcBranchPlatform(0)
    , m_pWidgetSmcBranchPlatform(0)
    , m_pEditSmcBranch(0)
    , m_pEditSmcPlatform(0)
    , m_pLabelSmcSensors(0)
    , m_pWidgetSmcSensors(0)
    , m_pComboSmcBattery(0)
    , m_pSpinSmcCpuTemp(0)
    , m_pLabelSmcDeviceKey(0)
    , m_pEditSmcDeviceKey(0)
{
    prepare();
}

void UIMotherboardFeaturesEditor::setEnableIoApic(bool fOn)
{
    /* Update cached value and
     * check-box if value has changed: */
    if (m_fEnableIoApic != fOn)
    {
        m_fEnableIoApic = fOn;
        if (m_pCheckBoxEnableIoApic)
            m_pCheckBoxEnableIoApic->setCheckState(m_fEnableIoApic ? Qt::Checked : Qt::Unchecked);
    }
}

bool UIMotherboardFeaturesEditor::isEnabledIoApic() const
{
    return   m_pCheckBoxEnableIoApic
           ? m_pCheckBoxEnableIoApic->checkState() == Qt::Checked
           : m_fEnableIoApic;
}

void UIMotherboardFeaturesEditor::setEnableUtcTime(bool fOn)
{
    /* Update cached value and
     * check-box if value has changed: */
    if (m_fEnableUtcTime != fOn)
    {
        m_fEnableUtcTime = fOn;
        if (m_pCheckBoxEnableUtcTime)
            m_pCheckBoxEnableUtcTime->setCheckState(m_fEnableUtcTime ? Qt::Checked : Qt::Unchecked);
    }
}

bool UIMotherboardFeaturesEditor::isEnabledUtcTime() const
{
    return   m_pCheckBoxEnableUtcTime
           ? m_pCheckBoxEnableUtcTime->checkState() == Qt::Checked
           : m_fEnableUtcTime;
}

void UIMotherboardFeaturesEditor::setEnableEfi(bool fOn)
{
    /* Update cached value and
     * check-box if value has changed: */
    if (m_fEnableEfi != fOn)
    {
        m_fEnableEfi = fOn;
        if (m_pCheckBoxEnableEfi)
            m_pCheckBoxEnableEfi->setCheckState(m_fEnableEfi ? Qt::Checked : Qt::Unchecked);
    }
}

bool UIMotherboardFeaturesEditor::isEnabledEfi() const
{
    return   m_pCheckBoxEnableEfi
           ? m_pCheckBoxEnableEfi->checkState() == Qt::Checked
           : m_fEnableEfi;
}

void UIMotherboardFeaturesEditor::setEfiRom(const QString &strEfiRom)
{
    m_strEfiRom = strEfiRom.trimmed();
    if (m_pComboEfiFirmware)
    {
        m_pComboEfiFirmware->blockSignals(true);
        if (m_strEfiRom.isEmpty())
        {
            const int iIdx = m_pComboEfiFirmware->findData(QString());
            if (iIdx != -1)
                m_pComboEfiFirmware->setCurrentIndex(iIdx);
        }
        else
        {
            const int iPresetIdx = m_pComboEfiFirmware->findData(m_strEfiRom);
            if (iPresetIdx != -1)
                m_pComboEfiFirmware->setCurrentIndex(iPresetIdx);
            else
            {
                const int iCustomIdx = m_pComboEfiFirmware->findData(QString::fromLatin1(s_pszEfiRomCustomFileSentinel));
                if (iCustomIdx != -1)
                    m_pComboEfiFirmware->setCurrentIndex(iCustomIdx);
                if (m_pSelectorCustomEfiPath)
                {
                    m_pSelectorCustomEfiPath->blockSignals(true);
                    m_pSelectorCustomEfiPath->setPath(m_strEfiRom);
                    m_pSelectorCustomEfiPath->blockSignals(false);
                }
            }
        }
        m_pComboEfiFirmware->blockSignals(false);
    }
    updateEfiFirmwareControls();
}

QString UIMotherboardFeaturesEditor::efiRom() const
{
    if (!m_pComboEfiFirmware)
        return m_strEfiRom;

    const QString strData = m_pComboEfiFirmware->currentData().toString();
    if (strData == QLatin1String(s_pszEfiRomCustomFileSentinel))
        return m_pSelectorCustomEfiPath ? m_pSelectorCustomEfiPath->path().trimmed() : m_strEfiRom;
    return strData;
}

bool UIMotherboardFeaturesEditor::isCustomEfiFileSelected() const
{
    return    m_pComboEfiFirmware
           && m_pComboEfiFirmware->currentData().toString() == QLatin1String(s_pszEfiRomCustomFileSentinel);
}

void UIMotherboardFeaturesEditor::setEnableSecureBoot(bool fOn)
{
    /* Update cached value and
     * check-box if value has changed: */
    if (m_fEnableSecureBoot != fOn)
    {
        m_fEnableSecureBoot = fOn;
        if (m_pCheckBoxEnableSecureBoot)
            m_pCheckBoxEnableSecureBoot->setCheckState(m_fEnableSecureBoot ? Qt::Checked : Qt::Unchecked);
    }
}

bool UIMotherboardFeaturesEditor::isEnabledSecureBoot() const
{
    return   m_pCheckBoxEnableSecureBoot
           ? m_pCheckBoxEnableSecureBoot->checkState() == Qt::Checked
           : m_fEnableSecureBoot;
}

bool UIMotherboardFeaturesEditor::isResetSecureBoot() const
{
    return   m_pPushButtonResetSecureBoot
           ? m_pPushButtonResetSecureBoot->property("clicked_once").toBool()
           : false;
}

void UIMotherboardFeaturesEditor::setSmcProfile(const QString &strProfile)
{
    m_strSmcProfile = strProfile.trimmed();
    if (m_pComboSmcProfile)
    {
        m_pComboSmcProfile->blockSignals(true);
        int iIdx = m_pComboSmcProfile->findData(m_strSmcProfile);
        if (iIdx == -1 && !m_strSmcProfile.isEmpty())
        {
            /* Support case-insensitive match or unknown custom profile string: */
            for (int i = 0; i < m_pComboSmcProfile->count(); ++i)
            {
                if (m_pComboSmcProfile->itemData(i).toString().compare(m_strSmcProfile, Qt::CaseInsensitive) == 0)
                {
                    iIdx = i;
                    break;
                }
            }
            if (iIdx == -1)
            {
                m_pComboSmcProfile->addItem(m_strSmcProfile, m_strSmcProfile);
                iIdx = m_pComboSmcProfile->count() - 1;
            }
        }
        if (iIdx != -1)
            m_pComboSmcProfile->setCurrentIndex(iIdx);
        m_pComboSmcProfile->blockSignals(false);
    }
    updateSmcControls();
}

QString UIMotherboardFeaturesEditor::smcProfile() const
{
    return m_pComboSmcProfile ? m_pComboSmcProfile->currentData().toString() : m_strSmcProfile;
}

void UIMotherboardFeaturesEditor::setSmcRevision(const QString &strRevision)
{
    m_strSmcRevision = strRevision.trimmed();
    if (m_pEditSmcRevision)
    {
        m_pEditSmcRevision->blockSignals(true);
        m_pEditSmcRevision->setText(m_strSmcRevision);
        m_pEditSmcRevision->blockSignals(false);
    }
    if (!m_strSmcRevision.isEmpty() && m_pCheckBoxSmcCustomOverrides)
    {
        m_pCheckBoxSmcCustomOverrides->blockSignals(true);
        m_pCheckBoxSmcCustomOverrides->setChecked(true);
        m_pCheckBoxSmcCustomOverrides->blockSignals(false);
    }
    updateSmcControls();
}

QString UIMotherboardFeaturesEditor::smcRevision() const
{
    if (m_pCheckBoxSmcCustomOverrides && !m_pCheckBoxSmcCustomOverrides->isChecked())
        return QString();
    return m_pEditSmcRevision ? m_pEditSmcRevision->text().trimmed() : m_strSmcRevision;
}

void UIMotherboardFeaturesEditor::setSmcBranch(const QString &strBranch)
{
    m_strSmcBranch = strBranch.trimmed();
    if (m_pEditSmcBranch)
    {
        m_pEditSmcBranch->blockSignals(true);
        m_pEditSmcBranch->setText(m_strSmcBranch);
        m_pEditSmcBranch->blockSignals(false);
    }
    if (!m_strSmcBranch.isEmpty() && m_pCheckBoxSmcCustomOverrides)
    {
        m_pCheckBoxSmcCustomOverrides->blockSignals(true);
        m_pCheckBoxSmcCustomOverrides->setChecked(true);
        m_pCheckBoxSmcCustomOverrides->blockSignals(false);
    }
    updateSmcControls();
}

QString UIMotherboardFeaturesEditor::smcBranch() const
{
    if (m_pCheckBoxSmcCustomOverrides && !m_pCheckBoxSmcCustomOverrides->isChecked())
        return QString();
    return m_pEditSmcBranch ? m_pEditSmcBranch->text().trimmed() : m_strSmcBranch;
}

void UIMotherboardFeaturesEditor::setSmcPlatform(const QString &strPlatform)
{
    m_strSmcPlatform = strPlatform.trimmed();
    if (m_pEditSmcPlatform)
    {
        m_pEditSmcPlatform->blockSignals(true);
        m_pEditSmcPlatform->setText(m_strSmcPlatform);
        m_pEditSmcPlatform->blockSignals(false);
    }
    if (!m_strSmcPlatform.isEmpty() && m_pCheckBoxSmcCustomOverrides)
    {
        m_pCheckBoxSmcCustomOverrides->blockSignals(true);
        m_pCheckBoxSmcCustomOverrides->setChecked(true);
        m_pCheckBoxSmcCustomOverrides->blockSignals(false);
    }
    updateSmcControls();
}

QString UIMotherboardFeaturesEditor::smcPlatform() const
{
    if (m_pCheckBoxSmcCustomOverrides && !m_pCheckBoxSmcCustomOverrides->isChecked())
        return QString();
    return m_pEditSmcPlatform ? m_pEditSmcPlatform->text().trimmed() : m_strSmcPlatform;
}

void UIMotherboardFeaturesEditor::setSmcBatteryCount(const QString &strBatteryCount)
{
    m_strSmcBatteryCount = strBatteryCount.trimmed();
    if (m_pComboSmcBattery)
    {
        m_pComboSmcBattery->blockSignals(true);
        int iIdx = m_pComboSmcBattery->findData(m_strSmcBatteryCount);
        if (iIdx == -1)
            iIdx = 0;
        m_pComboSmcBattery->setCurrentIndex(iIdx);
        m_pComboSmcBattery->blockSignals(false);
    }
    if (!m_strSmcBatteryCount.isEmpty() && m_pCheckBoxSmcCustomOverrides)
    {
        m_pCheckBoxSmcCustomOverrides->blockSignals(true);
        m_pCheckBoxSmcCustomOverrides->setChecked(true);
        m_pCheckBoxSmcCustomOverrides->blockSignals(false);
    }
    updateSmcControls();
}

QString UIMotherboardFeaturesEditor::smcBatteryCount() const
{
    if (m_pCheckBoxSmcCustomOverrides && !m_pCheckBoxSmcCustomOverrides->isChecked())
        return QString();
    return m_pComboSmcBattery ? m_pComboSmcBattery->currentData().toString() : m_strSmcBatteryCount;
}

void UIMotherboardFeaturesEditor::setSmcCpuTempC(const QString &strCpuTempC)
{
    m_strSmcCpuTempC = strCpuTempC.trimmed();
    if (m_pSpinSmcCpuTemp)
    {
        m_pSpinSmcCpuTemp->blockSignals(true);
        bool fOk = false;
        const int iTemp = m_strSmcCpuTempC.toInt(&fOk);
        m_pSpinSmcCpuTemp->setValue(fOk && iTemp > 0 ? iTemp : 0);
        m_pSpinSmcCpuTemp->blockSignals(false);
    }
    if (!m_strSmcCpuTempC.isEmpty() && m_pCheckBoxSmcCustomOverrides)
    {
        m_pCheckBoxSmcCustomOverrides->blockSignals(true);
        m_pCheckBoxSmcCustomOverrides->setChecked(true);
        m_pCheckBoxSmcCustomOverrides->blockSignals(false);
    }
    updateSmcControls();
}

QString UIMotherboardFeaturesEditor::smcCpuTempC() const
{
    if (m_pCheckBoxSmcCustomOverrides && !m_pCheckBoxSmcCustomOverrides->isChecked())
        return QString();
    if (!m_pSpinSmcCpuTemp)
        return m_strSmcCpuTempC;
    const int iVal = m_pSpinSmcCpuTemp->value();
    return iVal > 0 ? QString::number(iVal) : QString();
}

void UIMotherboardFeaturesEditor::setSmcDeviceKey(const QString &strDeviceKey)
{
    m_strSmcDeviceKey = strDeviceKey;
    if (m_pEditSmcDeviceKey)
    {
        m_pEditSmcDeviceKey->blockSignals(true);
        m_pEditSmcDeviceKey->setText(m_strSmcDeviceKey);
        m_pEditSmcDeviceKey->blockSignals(false);
    }
    if (!m_strSmcDeviceKey.isEmpty() && m_pCheckBoxSmcCustomOverrides)
    {
        m_pCheckBoxSmcCustomOverrides->blockSignals(true);
        m_pCheckBoxSmcCustomOverrides->setChecked(true);
        m_pCheckBoxSmcCustomOverrides->blockSignals(false);
    }
    updateSmcControls();
}

QString UIMotherboardFeaturesEditor::smcDeviceKey() const
{
    if (m_pCheckBoxSmcCustomOverrides && !m_pCheckBoxSmcCustomOverrides->isChecked())
        return QString();
    return m_pEditSmcDeviceKey ? m_pEditSmcDeviceKey->text() : m_strSmcDeviceKey;
}

int UIMotherboardFeaturesEditor::minimumLabelHorizontalHint() const
{
    int iHint = m_pLabel ? m_pLabel->minimumSizeHint().width() : 0;
    if (m_pLabelEfiFirmware && !m_pLabelEfiFirmware->isHidden())
        iHint = qMax(iHint, m_pLabelEfiFirmware->minimumSizeHint().width());
    if (m_pLabelCustomEfiPath && !m_pLabelCustomEfiPath->isHidden())
        iHint = qMax(iHint, m_pLabelCustomEfiPath->minimumSizeHint().width());
    if (m_pLabelSmcProfile && !m_pLabelSmcProfile->isHidden())
        iHint = qMax(iHint, m_pLabelSmcProfile->minimumSizeHint().width());
    if (m_pLabelSmcRevision && !m_pLabelSmcRevision->isHidden())
        iHint = qMax(iHint, m_pLabelSmcRevision->minimumSizeHint().width());
    if (m_pLabelSmcBranchPlatform && !m_pLabelSmcBranchPlatform->isHidden())
        iHint = qMax(iHint, m_pLabelSmcBranchPlatform->minimumSizeHint().width());
    if (m_pLabelSmcSensors && !m_pLabelSmcSensors->isHidden())
        iHint = qMax(iHint, m_pLabelSmcSensors->minimumSizeHint().width());
    if (m_pLabelSmcDeviceKey && !m_pLabelSmcDeviceKey->isHidden())
        iHint = qMax(iHint, m_pLabelSmcDeviceKey->minimumSizeHint().width());
    return iHint;
}

void UIMotherboardFeaturesEditor::setMinimumLayoutIndent(int iIndent)
{
    if (m_pLayout)
        m_pLayout->setColumnMinimumWidth(0, iIndent);
}

void UIMotherboardFeaturesEditor::handleFilterChange()
{
    /* Some options hidden for ARM machines: */
    const KPlatformArchitecture enmArch = optionalFlags().contains("arch")
                                        ? optionalFlags().value("arch").value<KPlatformArchitecture>()
                                        : KPlatformArchitecture_x86;
    const bool fARMMachine = enmArch == KPlatformArchitecture_ARM;
    if (m_pCheckBoxEnableIoApic)
        m_pCheckBoxEnableIoApic->setVisible(!fARMMachine);
    populateEfiFirmwareCombo();
    updateSmcControls();
    rebuildLayout();
}

void UIMotherboardFeaturesEditor::sltRetranslateUI()
{
    if (m_pLabel)
        m_pLabel->setText(tr("Features"));
    if (m_pCheckBoxEnableIoApic)
    {
        m_pCheckBoxEnableIoApic->setText(tr("&I/O APIC"));
        m_pCheckBoxEnableIoApic->setToolTip(tr("Use I/O APIC. Performance may be slower."));
    }
    if (m_pCheckBoxEnableUtcTime)
    {
        m_pCheckBoxEnableUtcTime->setText(tr("Hardware Clock in &UTC"));
        m_pCheckBoxEnableUtcTime->setToolTip(tr("Emulated RTC device reports time in UTC "
                                                "rather than local time on the host"));
    }
    if (m_pCheckBoxEnableEfi)
    {
        m_pCheckBoxEnableEfi->setText(tr("U&EFI"));
        m_pCheckBoxEnableEfi->setToolTip(tr("VM uses UEFI to boot OS instead of BIOS"));
    }
    if (m_pLabelEfiFirmware)
        m_pLabelEfiFirmware->setText(tr("&Firmware Image"));
    if (m_pComboEfiFirmware)
    {
        for (int i = 0; i < m_pComboEfiFirmware->count(); ++i)
        {
            const QString strData = m_pComboEfiFirmware->itemData(i).toString();
            if (strData.isEmpty())
                m_pComboEfiFirmware->setItemText(i, tr("Stock UEFI (Default)"));
            else if (strData == QLatin1String(s_pszEfiRomCustomRgb))
                m_pComboEfiFirmware->setItemText(i, tr("Custom RGB UEFI (VBoxEFI-amd64-CUSTOM-RGB.fd)"));
            else if (strData == QLatin1String(s_pszFirmwareLibreboot))
                m_pComboEfiFirmware->setItemText(i, tr("Libreboot Full (GRUB2 + SeaBIOS + U-Boot + Memtest)"));
            else if (strData == QLatin1String(s_pszEfiRomCustomFileSentinel))
                m_pComboEfiFirmware->setItemText(i, tr("Custom File..."));
        }
        m_pComboEfiFirmware->setToolTip(tr("Select the firmware image used by this virtual machine (Stock UEFI, Custom RGB UEFI, Libreboot Full, or a custom .fd/.rom file)"));
    }
    if (m_pLabelCustomEfiPath)
        m_pLabelCustomEfiPath->setText(tr("UEFI &Image"));
    if (m_pSelectorCustomEfiPath)
    {
        m_pSelectorCustomEfiPath->setFileDialogTitle(tr("Select Custom UEFI Firmware Image"));
        m_pSelectorCustomEfiPath->setFileDialogFilters(tr("UEFI Firmware Images (*.fd *.rom *.bin);;All Files (*)"));
        m_pSelectorCustomEfiPath->setToolTip(tr("Path to a custom UEFI firmware image (.fd, .rom, or .bin)"));
    }
    if (m_pCheckBoxEnableSecureBoot)
    {
        m_pCheckBoxEnableSecureBoot->setText(tr("&Secure Boot"));
        m_pCheckBoxEnableSecureBoot->setToolTip(tr("Use secure boot emulation"));
    }
    if (m_pPushButtonResetSecureBoot)
    {
        m_pPushButtonResetSecureBoot->setText(tr("&Reset Secure Boot Keys"));
        m_pPushButtonResetSecureBoot->setToolTip(tr("Reset secure boot keys to default"));
    }
    if (m_pLabelSmcProfile)
        m_pLabelSmcProfile->setText(tr("Apple &SMC Spoofing"));
    if (m_pComboSmcProfile)
    {
        for (int i = 0; i < m_pComboSmcProfile->count(); ++i)
        {
            const QString strData = m_pComboSmcProfile->itemData(i).toString();
            if (strData.isEmpty())
                m_pComboSmcProfile->setItemText(i, tr("Auto (OS Default)"));
            else if (strData == QLatin1String("iMacPro1,1"))
                m_pComboSmcProfile->setItemText(i, tr("iMacPro1,1 (SMC 2.45f0 / j137 — Desktop)"));
            else if (strData == QLatin1String("MacPro7,1"))
                m_pComboSmcProfile->setItemText(i, tr("MacPro7,1 (SMC 2.51f3 / j160 — Desktop)"));
            else if (strData == QLatin1String("iMac20,1"))
                m_pComboSmcProfile->setItemText(i, tr("iMac20,1 (SMC 2.55f1 / j185 — Desktop)"));
            else if (strData == QLatin1String("MacBookPro16,1"))
                m_pComboSmcProfile->setItemText(i, tr("MacBookPro16,1 (SMC 2.58f1 / j152f — Laptop)"));
            else if (strData == QLatin1String("MacBookPro11,3"))
                m_pComboSmcProfile->setItemText(i, tr("MacBookPro11,3 (SMC 2.19f12 / d8 — Legacy Laptop)"));
            else if (strData == QLatin1String("VirtualBox"))
                m_pComboSmcProfile->setItemText(i, tr("VirtualBox Legacy (SMC 2.03f53 / t9)"));
            else if (strData == QLatin1String("off"))
                m_pComboSmcProfile->setItemText(i, tr("Disabled"));
        }
        m_pComboSmcProfile->setToolTip(tr("Select the synchronized Apple SMC + SMBIOS spoofing profile (macOS 10.14–15 defaults to iMacPro1,1)"));
    }
    if (m_pCheckBoxSmcCustomOverrides)
    {
        m_pCheckBoxSmcCustomOverrides->setText(tr("Custom SMC &Overrides"));
        m_pCheckBoxSmcCustomOverrides->setToolTip(tr("Override individual Apple SMC keys (REV, RBr, RPlt, BNum, TC0P, OSK) on top of the selected profile"));
    }
    if (m_pLabelSmcRevision)
        m_pLabelSmcRevision->setText(tr("SMC Re&vision"));
    if (m_pEditSmcRevision)
    {
        m_pEditSmcRevision->setPlaceholderText(tr("Profile default (e.g. 2.45f0)"));
        m_pEditSmcRevision->setToolTip(tr("Override Apple SMC REV/RVBF/RVUF revision string (e.g. 2.51f3). Leave blank for profile default."));
    }
    if (m_pLabelSmcBranchPlatform)
        m_pLabelSmcBranchPlatform->setText(tr("SMC &Branch / Platform"));
    if (m_pEditSmcBranch)
    {
        m_pEditSmcBranch->setPlaceholderText(tr("Branch (e.g. j137)"));
        m_pEditSmcBranch->setToolTip(tr("Override Apple SMC RBr key (up to 8 chars, e.g. j137). Leave blank for profile default."));
    }
    if (m_pEditSmcPlatform)
    {
        m_pEditSmcPlatform->setPlaceholderText(tr("Platform (e.g. j137)"));
        m_pEditSmcPlatform->setToolTip(tr("Override Apple SMC RPlt key (up to 8 chars, e.g. j137). Leave blank for profile default."));
    }
    if (m_pLabelSmcSensors)
        m_pLabelSmcSensors->setText(tr("SMC Ba&ttery / Temp"));
    if (m_pComboSmcBattery)
    {
        for (int i = 0; i < m_pComboSmcBattery->count(); ++i)
        {
            const QString strData = m_pComboSmcBattery->itemData(i).toString();
            if (strData.isEmpty())
                m_pComboSmcBattery->setItemText(i, tr("Battery: Profile Default"));
            else if (strData == QLatin1String("0"))
                m_pComboSmcBattery->setItemText(i, tr("0 (Desktop)"));
            else if (strData == QLatin1String("1"))
                m_pComboSmcBattery->setItemText(i, tr("1 (Laptop)"));
        }
        m_pComboSmcBattery->setToolTip(tr("Override SMC BNum/BATP/BEMB battery presence keys"));
    }
    if (m_pSpinSmcCpuTemp)
    {
        m_pSpinSmcCpuTemp->setSpecialValueText(tr("Temp: Auto"));
        m_pSpinSmcCpuTemp->setSuffix(tr(" \xC2\xB0" "C"));
        m_pSpinSmcCpuTemp->setToolTip(tr("Override SMC TC0P CPU proximity temperature in Celsius (0 = profile default 40 C)"));
    }
    if (m_pLabelSmcDeviceKey)
        m_pLabelSmcDeviceKey->setText(tr("SMC OS&K Key"));
    if (m_pEditSmcDeviceKey)
    {
        m_pEditSmcDeviceKey->setPlaceholderText(tr("Optional 64-byte OSK (or HYPERBOX_MACOS_OSK env var)"));
        m_pEditSmcDeviceKey->setToolTip(tr("Optional 64-character Apple SMC OSK0+OSK1 key (VBoxInternal2/SmcDeviceKey). Leave blank to use HYPERBOX_MACOS_OSK or host Apple SMC."));
    }
}

void UIMotherboardFeaturesEditor::sltHandleEnableEfiToggling()
{
    /* Acquire actual feature state: */
    const bool fOn = m_pCheckBoxEnableEfi
                   ? m_pCheckBoxEnableEfi->isChecked()
                   : false;

    /* Update corresponding controls: */
    if (m_pCheckBoxEnableSecureBoot)
        m_pCheckBoxEnableSecureBoot->setEnabled(fOn);
    updateEfiFirmwareControls();

    /* Notify listeners: */
    emit sigChangedEfi();
    sltHandleEnableSecureBootToggling();
}

void UIMotherboardFeaturesEditor::sltHandleEfiFirmwareChange()
{
    updateEfiFirmwareControls();
    sltHandleEnableSecureBootToggling();
    emit sigChangedEfiRom();
}

void UIMotherboardFeaturesEditor::sltHandleCustomEfiPathChange(const QString &strPath)
{
    m_strEfiRom = strPath.trimmed();
    emit sigChangedEfiRom();
}

void UIMotherboardFeaturesEditor::sltHandleEnableSecureBootToggling()
{
    /* Acquire actual feature state: */
    const bool fLibreboot =    m_pComboEfiFirmware
                            && m_pComboEfiFirmware->currentData().toString() == QLatin1String(s_pszFirmwareLibreboot);
    const bool fOn =    m_pCheckBoxEnableEfi
                     && m_pCheckBoxEnableSecureBoot
                     && m_pPushButtonResetSecureBoot
                   ?    m_pCheckBoxEnableEfi->isChecked()
                     && !fLibreboot
                     && m_pCheckBoxEnableSecureBoot->isChecked()
                     && !m_pPushButtonResetSecureBoot->property("clicked_once").toBool()
                   : false;

    /* Update corresponding controls: */
    if (m_pPushButtonResetSecureBoot)
        m_pPushButtonResetSecureBoot->setEnabled(fOn);

    /* Notify listeners: */
    emit sigChangedSecureBoot();
}

void UIMotherboardFeaturesEditor::sltResetSecureBoot()
{
    if (!m_pPushButtonResetSecureBoot->property("clicked_once").toBool())
    {
        if (UINotificationQuestion::confirmRestoringDefaultKeys(window()))
        {
            m_pPushButtonResetSecureBoot->setProperty("clicked_once", true);
            sltHandleEnableSecureBootToggling();
        }
    }
}

void UIMotherboardFeaturesEditor::sltHandleSmcProfileChange()
{
    m_strSmcProfile = smcProfile();
    updateSmcControls();
    emit sigChangedSmc();
}

void UIMotherboardFeaturesEditor::sltHandleSmcOverridesToggling()
{
    updateSmcControls();
    emit sigChangedSmc();
}

void UIMotherboardFeaturesEditor::sltHandleSmcOverrideValueChange()
{
    emit sigChangedSmc();
}

void UIMotherboardFeaturesEditor::prepare()
{
    /* Prepare main layout: */
    m_pLayout = new QGridLayout(this);
    if (m_pLayout)
    {
        m_pLayout->setContentsMargins(0, 0, 0, 0);
        m_pLayout->setColumnStretch(1, 1);

        /* Prepare label: */
        m_pLabel = new QLabel(this);
        if (m_pLabel)
            m_pLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        /* Prepare 'enable IO APIC' check-box: */
        m_pCheckBoxEnableIoApic = new QCheckBox(this);
        if (m_pCheckBoxEnableIoApic)
            connect(m_pCheckBoxEnableIoApic, &QCheckBox::stateChanged,
                    this, &UIMotherboardFeaturesEditor::sigChangedIoApic);
        /* Prepare 'enable UTC time' check-box: */
        m_pCheckBoxEnableUtcTime = new QCheckBox(this);
        if (m_pCheckBoxEnableUtcTime)
            connect(m_pCheckBoxEnableUtcTime, &QCheckBox::stateChanged,
                    this, &UIMotherboardFeaturesEditor::sigChangedUtcTime);
        /* Prepare 'enable EFI' check-box: */
        m_pCheckBoxEnableEfi = new QCheckBox(this);
        if (m_pCheckBoxEnableEfi)
            connect(m_pCheckBoxEnableEfi, &QCheckBox::stateChanged,
                    this, &UIMotherboardFeaturesEditor::sltHandleEnableEfiToggling);
        /* Prepare UEFI firmware label and combo-box: */
        m_pLabelEfiFirmware = new QLabel(this);
        if (m_pLabelEfiFirmware)
            m_pLabelEfiFirmware->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_pComboEfiFirmware = new QComboBox(this);
        if (m_pComboEfiFirmware)
        {
            m_pComboEfiFirmware->setSizeAdjustPolicy(QComboBox::AdjustToContents);
            if (m_pLabelEfiFirmware)
                m_pLabelEfiFirmware->setBuddy(m_pComboEfiFirmware);
            connect(m_pComboEfiFirmware, &QComboBox::currentIndexChanged,
                    this, &UIMotherboardFeaturesEditor::sltHandleEfiFirmwareChange);
        }
        /* Prepare custom UEFI image label and file-path selector: */
        m_pLabelCustomEfiPath = new QLabel(this);
        if (m_pLabelCustomEfiPath)
            m_pLabelCustomEfiPath->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_pSelectorCustomEfiPath = new UIFilePathSelector(this);
        if (m_pSelectorCustomEfiPath)
        {
            if (m_pLabelCustomEfiPath)
                m_pLabelCustomEfiPath->setBuddy(m_pSelectorCustomEfiPath);
            m_pSelectorCustomEfiPath->setMode(UIFilePathSelector::Mode_File_Open);
            m_pSelectorCustomEfiPath->setEditable(true);
            m_pSelectorCustomEfiPath->setResetEnabled(false);
            m_pSelectorCustomEfiPath->setSizePolicy(QSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Fixed));
            connect(m_pSelectorCustomEfiPath, &UIFilePathSelector::pathChanged,
                    this, &UIMotherboardFeaturesEditor::sltHandleCustomEfiPathChange);
        }
        /* Prepare 'enable secure boot' check-box: */
        m_pCheckBoxEnableSecureBoot = new QCheckBox(this);
        if (m_pCheckBoxEnableSecureBoot)
            connect(m_pCheckBoxEnableSecureBoot, &QCheckBox::stateChanged,
                    this, &UIMotherboardFeaturesEditor::sltHandleEnableSecureBootToggling);
        /* Prepare 'reset secure boot' tool-button: */
        m_pPushButtonResetSecureBoot = new QPushButton(this);
        if (m_pPushButtonResetSecureBoot)
        {
            m_pPushButtonResetSecureBoot->setIcon(UIIconPool::iconSet(":/refresh_16px.png"));
            connect(m_pPushButtonResetSecureBoot, &QPushButton::clicked,
                    this, &UIMotherboardFeaturesEditor::sltResetSecureBoot);
        }

        /* Prepare Apple SMC spoofing controls (HyperBox): */
        m_pLabelSmcProfile = new QLabel(this);
        if (m_pLabelSmcProfile)
            m_pLabelSmcProfile->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_pComboSmcProfile = new QComboBox(this);
        if (m_pComboSmcProfile)
        {
            m_pComboSmcProfile->setSizeAdjustPolicy(QComboBox::AdjustToContents);
            if (m_pLabelSmcProfile)
                m_pLabelSmcProfile->setBuddy(m_pComboSmcProfile);
            connect(m_pComboSmcProfile, &QComboBox::currentIndexChanged,
                    this, &UIMotherboardFeaturesEditor::sltHandleSmcProfileChange);
        }
        m_pCheckBoxSmcCustomOverrides = new QCheckBox(this);
        if (m_pCheckBoxSmcCustomOverrides)
            connect(m_pCheckBoxSmcCustomOverrides, &QCheckBox::stateChanged,
                    this, &UIMotherboardFeaturesEditor::sltHandleSmcOverridesToggling);

        m_pLabelSmcRevision = new QLabel(this);
        if (m_pLabelSmcRevision)
            m_pLabelSmcRevision->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_pEditSmcRevision = new QLineEdit(this);
        if (m_pEditSmcRevision)
        {
            m_pEditSmcRevision->setMaxLength(16);
            if (m_pLabelSmcRevision)
                m_pLabelSmcRevision->setBuddy(m_pEditSmcRevision);
            connect(m_pEditSmcRevision, &QLineEdit::textChanged,
                    this, &UIMotherboardFeaturesEditor::sltHandleSmcOverrideValueChange);
        }

        m_pLabelSmcBranchPlatform = new QLabel(this);
        if (m_pLabelSmcBranchPlatform)
            m_pLabelSmcBranchPlatform->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_pWidgetSmcBranchPlatform = new QWidget(this);
        if (m_pWidgetSmcBranchPlatform)
        {
            QHBoxLayout *pLayoutBP = new QHBoxLayout(m_pWidgetSmcBranchPlatform);
            pLayoutBP->setContentsMargins(0, 0, 0, 0);
            m_pEditSmcBranch = new QLineEdit(m_pWidgetSmcBranchPlatform);
            m_pEditSmcBranch->setMaxLength(8);
            m_pEditSmcPlatform = new QLineEdit(m_pWidgetSmcBranchPlatform);
            m_pEditSmcPlatform->setMaxLength(8);
            if (m_pLabelSmcBranchPlatform)
                m_pLabelSmcBranchPlatform->setBuddy(m_pEditSmcBranch);
            pLayoutBP->addWidget(m_pEditSmcBranch);
            pLayoutBP->addWidget(m_pEditSmcPlatform);
            connect(m_pEditSmcBranch, &QLineEdit::textChanged,
                    this, &UIMotherboardFeaturesEditor::sltHandleSmcOverrideValueChange);
            connect(m_pEditSmcPlatform, &QLineEdit::textChanged,
                    this, &UIMotherboardFeaturesEditor::sltHandleSmcOverrideValueChange);
        }

        m_pLabelSmcSensors = new QLabel(this);
        if (m_pLabelSmcSensors)
            m_pLabelSmcSensors->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_pWidgetSmcSensors = new QWidget(this);
        if (m_pWidgetSmcSensors)
        {
            QHBoxLayout *pLayoutSensors = new QHBoxLayout(m_pWidgetSmcSensors);
            pLayoutSensors->setContentsMargins(0, 0, 0, 0);
            m_pComboSmcBattery = new QComboBox(m_pWidgetSmcSensors);
            m_pSpinSmcCpuTemp = new QSpinBox(m_pWidgetSmcSensors);
            m_pSpinSmcCpuTemp->setRange(0, 100);
            m_pSpinSmcCpuTemp->setValue(0);
            if (m_pLabelSmcSensors)
                m_pLabelSmcSensors->setBuddy(m_pComboSmcBattery);
            pLayoutSensors->addWidget(m_pComboSmcBattery, 1);
            pLayoutSensors->addWidget(m_pSpinSmcCpuTemp);
            connect(m_pComboSmcBattery, &QComboBox::currentIndexChanged,
                    this, &UIMotherboardFeaturesEditor::sltHandleSmcOverrideValueChange);
            connect(m_pSpinSmcCpuTemp, QOverload<int>::of(&QSpinBox::valueChanged),
                    this, &UIMotherboardFeaturesEditor::sltHandleSmcOverrideValueChange);
        }

        m_pLabelSmcDeviceKey = new QLabel(this);
        if (m_pLabelSmcDeviceKey)
            m_pLabelSmcDeviceKey->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_pEditSmcDeviceKey = new QLineEdit(this);
        if (m_pEditSmcDeviceKey)
        {
            m_pEditSmcDeviceKey->setMaxLength(128);
            if (m_pLabelSmcDeviceKey)
                m_pLabelSmcDeviceKey->setBuddy(m_pEditSmcDeviceKey);
            connect(m_pEditSmcDeviceKey, &QLineEdit::textChanged,
                    this, &UIMotherboardFeaturesEditor::sltHandleSmcOverrideValueChange);
        }

        populateEfiFirmwareCombo();
        populateSmcCombos();
        updateSmcControls();
        rebuildLayout();
    }

    /* Fetch states: */
    sltHandleEnableEfiToggling();
    sltHandleEnableSecureBootToggling();

    /* Apply language settings: */
    sltRetranslateUI();
}

void UIMotherboardFeaturesEditor::populateEfiFirmwareCombo()
{
    if (!m_pComboEfiFirmware)
        return;

    const QString strCurrentEfiRom = efiRom();
    const KPlatformArchitecture enmArch = optionalFlags().contains("arch")
                                        ? optionalFlags().value("arch").value<KPlatformArchitecture>()
                                        : KPlatformArchitecture_x86;
    const bool fARMMachine = enmArch == KPlatformArchitecture_ARM;

    m_pComboEfiFirmware->blockSignals(true);
    m_pComboEfiFirmware->clear();
    m_pComboEfiFirmware->addItem(QString(), QString());
    if (!fARMMachine)
    {
        m_pComboEfiFirmware->addItem(QString(), QString::fromLatin1(s_pszEfiRomCustomRgb));
        m_pComboEfiFirmware->addItem(QString(), QString::fromLatin1(s_pszFirmwareLibreboot));
    }
    m_pComboEfiFirmware->addItem(QString(), QString::fromLatin1(s_pszEfiRomCustomFileSentinel));
    m_pComboEfiFirmware->blockSignals(false);

    sltRetranslateUI();
    setEfiRom(strCurrentEfiRom);
}

void UIMotherboardFeaturesEditor::populateSmcCombos()
{
    if (m_pComboSmcProfile)
    {
        m_pComboSmcProfile->blockSignals(true);
        m_pComboSmcProfile->clear();
        m_pComboSmcProfile->addItem(QString(), QString());
        for (size_t i = 0; i < RT_ELEMENTS(s_apszSmcProfiles); ++i)
            m_pComboSmcProfile->addItem(QString(), QString::fromLatin1(s_apszSmcProfiles[i]));
        m_pComboSmcProfile->blockSignals(false);
    }
    if (m_pComboSmcBattery)
    {
        m_pComboSmcBattery->blockSignals(true);
        m_pComboSmcBattery->clear();
        m_pComboSmcBattery->addItem(QString(), QString());
        m_pComboSmcBattery->addItem(QString(), QStringLiteral("0"));
        m_pComboSmcBattery->addItem(QString(), QStringLiteral("1"));
        m_pComboSmcBattery->blockSignals(false);
    }
    sltRetranslateUI();
}

void UIMotherboardFeaturesEditor::updateSmcControls()
{
    const KPlatformArchitecture enmArch = optionalFlags().contains("arch")
                                        ? optionalFlags().value("arch").value<KPlatformArchitecture>()
                                        : KPlatformArchitecture_x86;
    const bool fShowSmc = (enmArch != KPlatformArchitecture_ARM);
    const QString strProf = smcProfile();
    const bool fDisabled = strProf.compare(QLatin1String("off"), Qt::CaseInsensitive) == 0;
    const bool fShowOverrides =    fShowSmc
                                && !fDisabled
                                && m_pCheckBoxSmcCustomOverrides
                                && m_pCheckBoxSmcCustomOverrides->isChecked();

    if (m_pLabelSmcProfile)
        m_pLabelSmcProfile->setVisible(fShowSmc);
    if (m_pComboSmcProfile)
        m_pComboSmcProfile->setVisible(fShowSmc);
    if (m_pCheckBoxSmcCustomOverrides)
    {
        m_pCheckBoxSmcCustomOverrides->setVisible(fShowSmc);
        m_pCheckBoxSmcCustomOverrides->setEnabled(!fDisabled);
    }
    if (m_pLabelSmcRevision)
        m_pLabelSmcRevision->setVisible(fShowOverrides);
    if (m_pEditSmcRevision)
        m_pEditSmcRevision->setVisible(fShowOverrides);
    if (m_pLabelSmcBranchPlatform)
        m_pLabelSmcBranchPlatform->setVisible(fShowOverrides);
    if (m_pWidgetSmcBranchPlatform)
        m_pWidgetSmcBranchPlatform->setVisible(fShowOverrides);
    if (m_pLabelSmcSensors)
        m_pLabelSmcSensors->setVisible(fShowOverrides);
    if (m_pWidgetSmcSensors)
        m_pWidgetSmcSensors->setVisible(fShowOverrides);
    if (m_pLabelSmcDeviceKey)
        m_pLabelSmcDeviceKey->setVisible(fShowOverrides);
    if (m_pEditSmcDeviceKey)
        m_pEditSmcDeviceKey->setVisible(fShowOverrides);

    rebuildLayout();
}

void UIMotherboardFeaturesEditor::updateEfiFirmwareControls()
{
    const bool fEfiOn = m_pCheckBoxEnableEfi ? m_pCheckBoxEnableEfi->isChecked() : m_fEnableEfi;
    const bool fCustomFile = isCustomEfiFileSelected();
    const bool fLibreboot =    m_pComboEfiFirmware
                            && m_pComboEfiFirmware->currentData().toString() == QLatin1String(s_pszFirmwareLibreboot);

    if (m_pLabelEfiFirmware)
        m_pLabelEfiFirmware->setEnabled(fEfiOn);
    if (m_pComboEfiFirmware)
        m_pComboEfiFirmware->setEnabled(fEfiOn);
    if (m_pLabelCustomEfiPath)
    {
        m_pLabelCustomEfiPath->setVisible(fCustomFile);
        m_pLabelCustomEfiPath->setEnabled(fEfiOn);
    }
    if (m_pSelectorCustomEfiPath)
    {
        m_pSelectorCustomEfiPath->setVisible(fCustomFile);
        m_pSelectorCustomEfiPath->setEnabled(fEfiOn);
    }
    if (m_pCheckBoxEnableSecureBoot)
    {
        if (fLibreboot && m_pCheckBoxEnableSecureBoot->isChecked())
        {
            m_fEnableSecureBoot = false;
            m_pCheckBoxEnableSecureBoot->setChecked(false);
        }
        m_pCheckBoxEnableSecureBoot->setEnabled(fEfiOn && !fLibreboot);
        m_pCheckBoxEnableSecureBoot->setToolTip(fLibreboot
            ? tr("Secure Boot is not supported by Libreboot (coreboot + SeaBIOS/U-Boot)")
            : tr("Use secure boot emulation"));
    }
    rebuildLayout();
}

void UIMotherboardFeaturesEditor::rebuildLayout()
{
    if (m_pLayout)
    {
        /* Remove all the widgets from the layout if any: */
        m_pLayout->removeWidget(m_pLabel);
        m_pLayout->removeWidget(m_pCheckBoxEnableIoApic);
        m_pLayout->removeWidget(m_pCheckBoxEnableUtcTime);
        m_pLayout->removeWidget(m_pCheckBoxEnableEfi);
        m_pLayout->removeWidget(m_pLabelEfiFirmware);
        m_pLayout->removeWidget(m_pComboEfiFirmware);
        m_pLayout->removeWidget(m_pLabelCustomEfiPath);
        m_pLayout->removeWidget(m_pSelectorCustomEfiPath);
        m_pLayout->removeWidget(m_pCheckBoxEnableSecureBoot);
        m_pLayout->removeWidget(m_pPushButtonResetSecureBoot);
        m_pLayout->removeWidget(m_pLabelSmcProfile);
        m_pLayout->removeWidget(m_pComboSmcProfile);
        m_pLayout->removeWidget(m_pCheckBoxSmcCustomOverrides);
        m_pLayout->removeWidget(m_pLabelSmcRevision);
        m_pLayout->removeWidget(m_pEditSmcRevision);
        m_pLayout->removeWidget(m_pLabelSmcBranchPlatform);
        m_pLayout->removeWidget(m_pWidgetSmcBranchPlatform);
        m_pLayout->removeWidget(m_pLabelSmcSensors);
        m_pLayout->removeWidget(m_pWidgetSmcSensors);
        m_pLayout->removeWidget(m_pLabelSmcDeviceKey);
        m_pLayout->removeWidget(m_pEditSmcDeviceKey);

        /* Put them back only if they are visible: */
        int i = 0;
        if (m_pLabel)
            m_pLayout->addWidget(m_pLabel, i, 0);
        if (m_pCheckBoxEnableIoApic && !m_pCheckBoxEnableIoApic->isHidden())
            m_pLayout->addWidget(m_pCheckBoxEnableIoApic, i++, 1);
        if (m_pCheckBoxEnableUtcTime && !m_pCheckBoxEnableUtcTime->isHidden())
            m_pLayout->addWidget(m_pCheckBoxEnableUtcTime, i++, 1);
        if (m_pCheckBoxEnableEfi && !m_pCheckBoxEnableEfi->isHidden())
            m_pLayout->addWidget(m_pCheckBoxEnableEfi, i++, 1);
        if (m_pComboEfiFirmware && !m_pComboEfiFirmware->isHidden())
        {
            if (m_pLabelEfiFirmware && !m_pLabelEfiFirmware->isHidden())
                m_pLayout->addWidget(m_pLabelEfiFirmware, i, 0);
            m_pLayout->addWidget(m_pComboEfiFirmware, i++, 1);
        }
        if (m_pSelectorCustomEfiPath && !m_pSelectorCustomEfiPath->isHidden())
        {
            if (m_pLabelCustomEfiPath && !m_pLabelCustomEfiPath->isHidden())
                m_pLayout->addWidget(m_pLabelCustomEfiPath, i, 0);
            m_pLayout->addWidget(m_pSelectorCustomEfiPath, i++, 1);
        }
        if (m_pCheckBoxEnableSecureBoot && !m_pCheckBoxEnableSecureBoot->isHidden())
            m_pLayout->addWidget(m_pCheckBoxEnableSecureBoot, i++, 1);
        if (m_pPushButtonResetSecureBoot && !m_pPushButtonResetSecureBoot->isHidden())
            m_pLayout->addWidget(m_pPushButtonResetSecureBoot, i++, 1);
        if (m_pComboSmcProfile && !m_pComboSmcProfile->isHidden())
        {
            if (m_pLabelSmcProfile && !m_pLabelSmcProfile->isHidden())
                m_pLayout->addWidget(m_pLabelSmcProfile, i, 0);
            m_pLayout->addWidget(m_pComboSmcProfile, i++, 1);
        }
        if (m_pCheckBoxSmcCustomOverrides && !m_pCheckBoxSmcCustomOverrides->isHidden())
            m_pLayout->addWidget(m_pCheckBoxSmcCustomOverrides, i++, 1);
        if (m_pEditSmcRevision && !m_pEditSmcRevision->isHidden())
        {
            if (m_pLabelSmcRevision && !m_pLabelSmcRevision->isHidden())
                m_pLayout->addWidget(m_pLabelSmcRevision, i, 0);
            m_pLayout->addWidget(m_pEditSmcRevision, i++, 1);
        }
        if (m_pWidgetSmcBranchPlatform && !m_pWidgetSmcBranchPlatform->isHidden())
        {
            if (m_pLabelSmcBranchPlatform && !m_pLabelSmcBranchPlatform->isHidden())
                m_pLayout->addWidget(m_pLabelSmcBranchPlatform, i, 0);
            m_pLayout->addWidget(m_pWidgetSmcBranchPlatform, i++, 1);
        }
        if (m_pWidgetSmcSensors && !m_pWidgetSmcSensors->isHidden())
        {
            if (m_pLabelSmcSensors && !m_pLabelSmcSensors->isHidden())
                m_pLayout->addWidget(m_pLabelSmcSensors, i, 0);
            m_pLayout->addWidget(m_pWidgetSmcSensors, i++, 1);
        }
        if (m_pEditSmcDeviceKey && !m_pEditSmcDeviceKey->isHidden())
        {
            if (m_pLabelSmcDeviceKey && !m_pLabelSmcDeviceKey->isHidden())
                m_pLayout->addWidget(m_pLabelSmcDeviceKey, i, 0);
            m_pLayout->addWidget(m_pEditSmcDeviceKey, i++, 1);
        }
    }
}
