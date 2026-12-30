import QtQuick
import QtQuick.Layouts

import QGroundControl
import QGroundControl.Controls

/// Map provider and type selection.
/// Wraps a QGCGroupBox with cascading comboboxes driven by QGCMapEngineManager.
QGCGroupBox { id: _root
    Layout.fillWidth: true

    property var _mapEngineManager:     QGroundControl.mapEngineManager
    property Fact _mapProviderFact:     QGroundControl.settingsManager.flightMapSettings.mapProvider
    property Fact _mapTypeFact:         QGroundControl.settingsManager.flightMapSettings.mapType

    LabelledComboBox { id: _providerCombo
        label: qsTr("Provider")
        model: _mapEngineManager.mapProviderList

        onActivated: (index) => {
            _mapProviderFact.rawValue = comboBox.textAt(index)
            _mapTypeFact.rawValue = _mapEngineManager.mapTypeList(comboBox.textAt(index))[0]
        }

        Component.onCompleted: {
            var index = comboBox.find(_mapProviderFact.rawValue)
            if (index < 0) index = 0
            comboBox.currentIndex = index
        }
    }

    LabelledComboBox { id: _typeCombo
        label: qsTr("Type")
        model: _mapEngineManager.mapTypeList(_mapProviderFact.rawValue)

        onActivated: (index) => { _mapTypeFact.rawValue = comboBox.textAt(index) }

        Component.onCompleted: {
            var index = comboBox.find(_mapTypeFact.rawValue)
            if (index < 0) index = 0
            comboBox.currentIndex = index
        }
    }

    // Appended at the end so existing qsTr locations stay stable for the i18n baseline.
    QGCLabel {
        Layout.fillWidth: true
        visible: _mapProviderFact.rawValue === "AMap"
        wrapMode: Text.WordWrap
        color: qgcPal.warningText
        text: qsTr("AMap uses GCJ-02 coordinates. Overlays, missions and map picking are aligned to the AMap basemap at the display layer; stored data, missions, parameters and logs remain WGS-84. 3D terrain/DEM and OpenStreetMap buildings are still queried in WGS-84 and may be offset by hundreds of meters on AMap. AMap tiles stop at zoom level 18. Use TianDiTu or local imagery for precision mapping.")
    }

    // AMap tiles are GCJ-02 while missions and vehicles are WGS-84; overlays are aligned
    // at the display layer, while terrain/DEM and OSM buildings remain WGS-84. Offer a
    // one-click switch to TianDiTu instead of only warning. Everything below is appended
    // after the existing qsTr() calls to keep their locations stable.
    readonly property Fact _tiandituTokenFact: QGroundControl.settingsManager.appSettings.tiandituToken
    readonly property bool _tiandituTokenConfigured: tiandituTokenConfigured()

    /// True when a TianDiTu key is stored, i.e. the one-click switch can be offered.
    function tiandituTokenConfigured() {
        const token = _tiandituTokenFact.rawValue
        return token !== undefined && token !== null && token.toString().trim() !== ""
    }

    /// Switch to TianDiTu satellite imagery, which is CGCS2000 and therefore WGS-84 aligned.
    function switchToTianDiTuSatellite() {
        _mapProviderFact.rawValue = "TianDiTu"
        _mapTypeFact.rawValue = "Satellite"
        // The comboboxes only seed themselves once, so mirror the change here as well.
        _providerCombo.currentIndex = _providerCombo.comboBox.find("TianDiTu")
        _typeCombo.currentIndex = _typeCombo.comboBox.find("Satellite")
    }

    /// Reveal the TianDiTu key field on this page and focus it for pasting.
    function openTianDiTuTokenSettings() {
        let page = _root.parent
        while (page && page.sectionFilter === undefined) {
            page = page.parent
        }
        if (!page) {
            if (typeof mainWindow !== "undefined") {
                mainWindow.showSettingsTool("Maps")
            }
            return
        }

        // Heading groups are generated with the objectName settingsGroup_<heading>, and the
        // group index matches its section index. Select that section so the field is shown.
        const tokensGroup = _findItemWithObjectName(page, "settingsGroup_Tokens")
        if (tokensGroup && tokensGroup.parent) {
            const siblings = tokensGroup.parent.children
            let sectionIndex = -1
            for (let i = 0; i < siblings.length; i++) {
                if (siblings[i] === tokensGroup) {
                    sectionIndex = i
                    break
                }
            }

            let settingsView = page.parent
            while (settingsView && typeof settingsView._navigateTo !== "function") {
                settingsView = settingsView.parent
            }

            if (sectionIndex >= 0) {
                if (settingsView && settingsView._selectedPageIndex >= 0) {
                    settingsView._navigateTo(settingsView._selectedPageIndex, sectionIndex)
                } else {
                    page.sectionFilter = sectionIndex
                }
            }
        }

        Qt.callLater(function() {
            const flickable = _findItemWithObjectName(page, "settingsPageFlickable")
            if (flickable) {
                flickable.contentY = 0
            }
            const field = _findFactTextField(page, _tiandituTokenFact)
            if (field) {
                field.textField.forceActiveFocus()
            }
        })
    }

    function _findItemWithObjectName(item, objectName) {
        if (!item) return null
        if (item.objectName === objectName) return item
        const children = item.children
        for (let i = 0; i < children.length; i++) {
            const found = _findItemWithObjectName(children[i], objectName)
            if (found) return found
        }
        return null
    }

    function _findFactTextField(item, fact) {
        if (!item) return null
        if (item.fact === fact && item.textField !== undefined) return item
        const children = item.children
        for (let i = 0; i < children.length; i++) {
            const found = _findFactTextField(children[i], fact)
            if (found) return found
        }
        return null
    }

    QGCLabel {
        Layout.fillWidth: true
        visible: _mapProviderFact.rawValue === "AMap" && !_tiandituTokenConfigured
        wrapMode: Text.WordWrap
        text: qsTr("TianDiTu imagery is aligned with WGS-84 and removes this offset. It requires a free personal key, which you can add under Maps > Tokens.")
    }

    RowLayout {
        Layout.fillWidth: true
        visible: _mapProviderFact.rawValue === "AMap"
        spacing: ScreenTools.defaultFontPixelWidth

        QGCButton {
            objectName: "amapSwitchToTianDiTuButton"
            visible: _tiandituTokenConfigured
            text: qsTr("Switch to TianDiTu (no offset)")
            onClicked: switchToTianDiTuSatellite()
        }

        QGCButton {
            objectName: "amapEnterTianDiTuTokenButton"
            visible: !_tiandituTokenConfigured
            text: qsTr("Enter TianDiTu key")
            onClicked: openTianDiTuTokenSettings()
        }
    }
}
