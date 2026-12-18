/* $Id: UIMotherboardFeaturesEditor.h 112403 2026-01-11 19:29:08Z knut.osmundsen@oracle.com $ */
/** @file
 * VBox Qt GUI - UIMotherboardFeaturesEditor class declaration.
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

#ifndef FEQT_INCLUDED_SRC_settings_editors_UIMotherboardFeaturesEditor_h
#define FEQT_INCLUDED_SRC_settings_editors_UIMotherboardFeaturesEditor_h
#ifndef RT_WITHOUT_PRAGMA_ONCE
# pragma once
#endif

/* GUI includes: */
#include "UIEditor.h"

/* Forward declarations: */
class QCheckBox;
class QComboBox;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QWidget;
class UIFilePathSelector;

/** UIEditor sub-class used as motherboard features editor. */
class SHARED_LIBRARY_STUFF UIMotherboardFeaturesEditor : public UIEditor
{
    Q_OBJECT;

signals:

    /** Notifies listeners about IO APIC change. */
    void sigChangedIoApic();
    /** Notifies listeners about UTC time change. */
    void sigChangedUtcTime();
    /** Notifies listeners about EFI change. */
    void sigChangedEfi();
    /** Notifies listeners about EFI firmware selection or custom path change. */
    void sigChangedEfiRom();
    /** Notifies listeners about secure boot change. */
    void sigChangedSecureBoot();
    /** Notifies listeners about Apple SMC spoofing settings change. */
    void sigChangedSmc();

public:

    /** Constructs editor passing @a pParent to the base-class. */
    UIMotherboardFeaturesEditor(QWidget *pParent = 0);

    /** Defines whether 'enable IO APIC' feature in @a fOn. */
    void setEnableIoApic(bool fOn);
    /** Returns 'enable IO APIC' feature value. */
    bool isEnabledIoApic() const;

    /** Defines whether 'enable UTC time' feature in @a fOn. */
    void setEnableUtcTime(bool fOn);
    /** Returns 'enable UTC time' feature value. */
    bool isEnabledUtcTime() const;

    /** Defines whether 'enable EFI' feature in @a fOn. */
    void setEnableEfi(bool fOn);
    /** Returns 'enable EFI' feature value. */
    bool isEnabledEfi() const;

    /** Defines the EFI firmware selection or custom image path (@a strEfiRom). */
    void setEfiRom(const QString &strEfiRom);
    /** Returns the selected EFI firmware identifier or custom image path (empty for stock). */
    QString efiRom() const;
    /** Returns whether the custom external UEFI file option is selected. */
    bool isCustomEfiFileSelected() const;

    /** Defines whether 'enable secure boot' feature in @a fOn. */
    void setEnableSecureBoot(bool fOn);
    /** Returns 'enable secure boot' feature value. */
    bool isEnabledSecureBoot() const;

    /** Returns 'reset to default secure boot keys' feature value. */
    bool isResetSecureBoot() const;

    /** Defines Apple SMC spoofing profile (@a strProfile; empty = Auto, "off" = Disabled). */
    void setSmcProfile(const QString &strProfile);
    /** Returns Apple SMC spoofing profile. */
    QString smcProfile() const;

    /** Defines optional SMC revision override (@a strRevision). */
    void setSmcRevision(const QString &strRevision);
    /** Returns optional SMC revision override. */
    QString smcRevision() const;

    /** Defines optional SMC branch override (@a strBranch). */
    void setSmcBranch(const QString &strBranch);
    /** Returns optional SMC branch override. */
    QString smcBranch() const;

    /** Defines optional SMC platform override (@a strPlatform). */
    void setSmcPlatform(const QString &strPlatform);
    /** Returns optional SMC platform override. */
    QString smcPlatform() const;

    /** Defines optional SMC battery count override (@a strBatteryCount; empty = Auto). */
    void setSmcBatteryCount(const QString &strBatteryCount);
    /** Returns optional SMC battery count override. */
    QString smcBatteryCount() const;

    /** Defines optional SMC CPU temperature override in C (@a strCpuTempC; empty = Auto). */
    void setSmcCpuTempC(const QString &strCpuTempC);
    /** Returns optional SMC CPU temperature override in C. */
    QString smcCpuTempC() const;

    /** Defines optional SMC OSK device key override (@a strDeviceKey). */
    void setSmcDeviceKey(const QString &strDeviceKey);
    /** Returns optional SMC OSK device key override. */
    QString smcDeviceKey() const;

    /** Returns minimum layout hint. */
    int minimumLabelHorizontalHint() const;
    /** Defines minimum layout @a iIndent. */
    void setMinimumLayoutIndent(int iIndent);

protected:

    /** Handles filter change. */
    virtual void handleFilterChange() RT_OVERRIDE;

private slots:

    /** Handles translation event. */
    virtual void sltRetranslateUI() RT_OVERRIDE RT_FINAL;

    /** Handles 'enable EFI' feature being toggled. */
    void sltHandleEnableEfiToggling();
    /** Handles UEFI firmware combo selection change. */
    void sltHandleEfiFirmwareChange();
    /** Handles custom UEFI firmware path change. */
    void sltHandleCustomEfiPathChange(const QString &strPath);
    /** Handles 'enable secure boot' feature being toggled. */
    void sltHandleEnableSecureBootToggling();

    /** Marks corresponding push button activated. */
    void sltResetSecureBoot();

    /** Handles Apple SMC profile or override changes. */
    void sltHandleSmcProfileChange();
    /** Handles Apple SMC custom overrides toggle. */
    void sltHandleSmcOverridesToggling();
    /** Handles Apple SMC override value edits. */
    void sltHandleSmcOverrideValueChange();

private:

    /** Prepares all. */
    void prepare();
    /** Populates UEFI firmware combo. */
    void populateEfiFirmwareCombo();
    /** Populates Apple SMC profile and battery combos. */
    void populateSmcCombos();
    /** Updates UEFI firmware control states and visibility. */
    void updateEfiFirmwareControls();
    /** Updates Apple SMC spoofing control states and visibility. */
    void updateSmcControls();
    /** Rebuilds layout. */
    void rebuildLayout();

    /** @name Values
     * @{ */
        /** Holds the 'enable IO APIC' feature value. */
        bool     m_fEnableIoApic;
        /** Holds the 'enable UTC time' feature value. */
        bool     m_fEnableUtcTime;
        /** Holds the 'enable EFI' feature value. */
        bool     m_fEnableEfi;
        /** Holds the selected UEFI firmware identifier or custom path. */
        QString  m_strEfiRom;
        /** Holds the 'enable secure boot' feature value. */
        bool     m_fEnableSecureBoot;
        /** Holds the Apple SMC spoofing profile. */
        QString  m_strSmcProfile;
        /** Holds the optional SMC revision override. */
        QString  m_strSmcRevision;
        /** Holds the optional SMC branch override. */
        QString  m_strSmcBranch;
        /** Holds the optional SMC platform override. */
        QString  m_strSmcPlatform;
        /** Holds the optional SMC battery count override. */
        QString  m_strSmcBatteryCount;
        /** Holds the optional SMC CPU temperature override (C). */
        QString  m_strSmcCpuTempC;
        /** Holds the optional SMC OSK device key override. */
        QString  m_strSmcDeviceKey;
    /** @} */

    /** @name Widgets
     * @{ */
        /** Holds the main layout instance. */
        QGridLayout         *m_pLayout;
        /** Holds the label instance. */
        QLabel              *m_pLabel;
        /** Holds the 'enable IO APIC' check-box instance. */
        QCheckBox           *m_pCheckBoxEnableIoApic;
        /** Holds the 'enable UTC time' check-box instance. */
        QCheckBox           *m_pCheckBoxEnableUtcTime;
        /** Holds the 'enable EFI' check-box instance. */
        QCheckBox           *m_pCheckBoxEnableEfi;
        /** Holds the UEFI firmware label instance. */
        QLabel              *m_pLabelEfiFirmware;
        /** Holds the UEFI firmware combo-box instance. */
        QComboBox           *m_pComboEfiFirmware;
        /** Holds the custom UEFI image label instance. */
        QLabel              *m_pLabelCustomEfiPath;
        /** Holds the custom UEFI image file-path selector instance. */
        UIFilePathSelector  *m_pSelectorCustomEfiPath;
        /** Holds the 'secure boot' check-box instance. */
        QCheckBox           *m_pCheckBoxEnableSecureBoot;
        /** Holds the 'secure boot' tool-button instance. */
        QPushButton         *m_pPushButtonResetSecureBoot;
        /** Holds the Apple SMC profile label instance. */
        QLabel              *m_pLabelSmcProfile;
        /** Holds the Apple SMC profile combo-box instance. */
        QComboBox           *m_pComboSmcProfile;
        /** Holds the 'custom SMC overrides' check-box instance. */
        QCheckBox           *m_pCheckBoxSmcCustomOverrides;
        /** Holds the SMC revision label instance. */
        QLabel              *m_pLabelSmcRevision;
        /** Holds the SMC revision line-edit instance. */
        QLineEdit           *m_pEditSmcRevision;
        /** Holds the SMC branch/platform label instance. */
        QLabel              *m_pLabelSmcBranchPlatform;
        /** Holds the SMC branch/platform container widget. */
        QWidget             *m_pWidgetSmcBranchPlatform;
        /** Holds the SMC branch line-edit instance. */
        QLineEdit           *m_pEditSmcBranch;
        /** Holds the SMC platform line-edit instance. */
        QLineEdit           *m_pEditSmcPlatform;
        /** Holds the SMC battery/temp label instance. */
        QLabel              *m_pLabelSmcSensors;
        /** Holds the SMC battery/temp container widget. */
        QWidget             *m_pWidgetSmcSensors;
        /** Holds the SMC battery count combo-box instance. */
        QComboBox           *m_pComboSmcBattery;
        /** Holds the SMC CPU temperature spin-box instance. */
        QSpinBox            *m_pSpinSmcCpuTemp;
        /** Holds the SMC OSK device key label instance. */
        QLabel              *m_pLabelSmcDeviceKey;
        /** Holds the SMC OSK device key line-edit instance. */
        QLineEdit           *m_pEditSmcDeviceKey;
    /** @} */
};

#endif /* !FEQT_INCLUDED_SRC_settings_editors_UIMotherboardFeaturesEditor_h */
