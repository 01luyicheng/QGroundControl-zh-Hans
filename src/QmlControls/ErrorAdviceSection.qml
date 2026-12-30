import QtQuick
import QtQuick.Layouts

import QGroundControl
import QGroundControl.Controls

/// Collapsible troubleshooting advice block for message dialogs and popups.
ColumnLayout {
    id:         root
    spacing:    ScreenTools.defaultFontPixelHeight / 2
    visible:    hasAdvice

    property var  advice:   ({})
    property bool expanded: false
    readonly property bool hasAdvice: advice !== undefined && advice !== null && advice.title !== undefined && advice.title !== ""

    QGCButton {
        objectName:         "errorAdvice_toggleButton"
        Layout.fillWidth:   true
        small:              true
        text:               root.expanded ? qsTr("Hide Troubleshooting Advice") : qsTr("Show Troubleshooting Advice")
        onClicked:          root.expanded = !root.expanded
    }

    ErrorAdvicePanel {
        Layout.fillWidth:   true
        visible:            root.expanded
        advice:             root.advice
    }
}
