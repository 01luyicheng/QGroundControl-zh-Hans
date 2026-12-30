import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

import QGroundControl
import QGroundControl.Controls

/// Modal dialog showing a troubleshooting advice entry.
QGCPopupDialog {
    id:         root
    title:      qsTr("Troubleshooting Advice")
    buttons:    Dialog.Close

    property var advice: ({})

    ColumnLayout {
        width:      Math.min(mainWindow.width * 0.75, ScreenTools.defaultFontPixelWidth * 60)
        spacing:    ScreenTools.defaultFontPixelHeight / 2

        ErrorAdvicePanel {
            Layout.fillWidth:   true
            advice:             root.advice
        }
    }
}
