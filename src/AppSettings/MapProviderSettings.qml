import QtQuick
import QtQuick.Layouts

import QGroundControl
import QGroundControl.Controls

/// Map provider and type selection.
/// Wraps a QGCGroupBox with cascading comboboxes driven by QGCMapEngineManager.
QGCGroupBox {
    Layout.fillWidth: true

    property var _mapEngineManager:     QGroundControl.mapEngineManager
    property Fact _mapProviderFact:     QGroundControl.settingsManager.flightMapSettings.mapProvider
    property Fact _mapTypeFact:         QGroundControl.settingsManager.flightMapSettings.mapType

    LabelledComboBox {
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

    LabelledComboBox {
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
        text: qsTr("AMap uses GCJ-02 coordinates while vehicle and mission data use WGS-84. Overlays may be offset by hundreds of meters. Use a WGS-84 provider for precision mapping or surveying.")
    }
}
