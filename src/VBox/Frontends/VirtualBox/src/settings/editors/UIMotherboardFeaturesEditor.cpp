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
#include <QLabel>
#include <QPushButton>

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

int UIMotherboardFeaturesEditor::minimumLabelHorizontalHint() const
{
    int iHint = m_pLabel ? m_pLabel->minimumSizeHint().width() : 0;
    if (m_pLabelEfiFirmware && !m_pLabelEfiFirmware->isHidden())
        iHint = qMax(iHint, m_pLabelEfiFirmware->minimumSizeHint().width());
    if (m_pLabelCustomEfiPath && !m_pLabelCustomEfiPath->isHidden())
        iHint = qMax(iHint, m_pLabelCustomEfiPath->minimumSizeHint().width());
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

        populateEfiFirmwareCombo();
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
    }
}
