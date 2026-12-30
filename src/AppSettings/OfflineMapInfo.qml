import QtQuick
import QtQuick.Layouts

import QGroundControl
import QGroundControl.Controls

RowLayout {
    id:                 control
    objectName:         "offlineMaps_setRow_" + (tileSet ? tileSet.name : "")
    Layout.fillWidth:   true
    spacing:            ScreenTools.defaultFontPixelWidth * 2

    property var tileSet: null

    signal clicked

    property int _tileCount: tileSet.totalTileCount

    QGCLabel {
        objectName:         "offlineMapInfo_name"
        Layout.fillWidth:   true
        text:               tileSet.name
    }

    QGCLabel {
        id:         sizeLabel
        objectName: "offlineMapInfo_status"
        text: {
            if (_tileCount <= 0) {
                return tileSet.downloadStatus
            }
            const status = qsTr("%1 (%n tile(s))", "", _tileCount).arg(tileSet.downloadStatus)
            if (tileSet.totalTileCount <= 0) {
                return status
            }
            return status + " · " + qsTr("%1%").arg(Math.round(100 * tileSet.savedTileCount / tileSet.totalTileCount))
        }
    }

    Rectangle {
        width:   sizeLabel.height * 0.5
        height:  sizeLabel.height * 0.5
        radius:  width / 2
        color:   tileSet.complete ? "#31f55b" : "#fc5656"
        opacity: sizeLabel.text.length > 0 ? 1 : 0
    }

    QGCButton {
        objectName: "offlineMapInfo_editButton"
        text:       qsTr("Edit")
        onClicked:  control.clicked()
    }
}
