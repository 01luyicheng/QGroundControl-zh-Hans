import QtQuick

import QGroundControl
import QGroundControl.Controls

/// Provides UI for parameter download progress. This is overlayed on top of the FlyViewToolBar.

Item {
    id: control

    property var    _activeVehicle: QGroundControl.multiVehicleManager.activeVehicle

    // Clear of the toolbar background's rounded corners
    readonly property real _inset: ScreenTools.edgeMargin + ScreenTools.defaultBorderRadius

    // Numeric progress of parameter reading: how many of the total parameters were already read
    readonly property int  _loadedParamCount:     _activeVehicle ? _activeVehicle.parameterManager.loadedParamCount : 0
    readonly property int  _totalParamCount:      _activeVehicle ? _activeVehicle.parameterManager.totalParamCount : 0
    // The text is shown while parameters are being read; hidden when the total is 0 or the load is complete
    readonly property bool _progressTextVisible: _totalParamCount > 0 && _activeVehicle &&
                                               _activeVehicle.loadProgress > 0 && _activeVehicle.loadProgress < 1

    Rectangle {
        id: progressBar
        anchors.left:           parent.left
        anchors.leftMargin:     _inset
        anchors.bottom:         parent.bottom
        anchors.bottomMargin:   ScreenTools.edgeMargin
        height:                 control.height * 0.05
        width:                  _activeVehicle ? _activeVehicle.loadProgress * (parent.width - (_inset * 2)) : 0
        color:                  QGroundControl.globalPalette.colorGreen
    }

    // Small text above the bar, showing the numeric progress without covering the toolbar controls
    QGCLabel {
        visible:              control._progressTextVisible
        anchors.bottom:       progressBar.top
        anchors.bottomMargin: ScreenTools.defaultFontPixelHeight * 0.5
        anchors.left:         parent.left
        anchors.leftMargin:   _inset
        text: {
            if (!_progressTextVisible) {
                return ""
            }
            return qsTr("Reading parameters %1 of %2 (%3%)")
                       .arg(_loadedParamCount).arg(_totalParamCount).arg(Math.round(_activeVehicle.loadProgress * 100))
        }
        font.pointSize:         ScreenTools.smallFontPointSize
        color:                QGroundControl.globalPalette.textSecondary
    }
}
