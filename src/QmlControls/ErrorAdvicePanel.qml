import QtQuick
import QtQuick.Layouts

import QGroundControl
import QGroundControl.Controls

/// Shows the contents of a troubleshooting advice entry (title, why, numbered steps,
/// related parameters and references). Purely informational; never changes the message.
ColumnLayout {
    id:         root
    spacing:    ScreenTools.defaultFontPixelHeight / 2

    property var advice: ({})

    readonly property var _steps:         (advice && advice.steps) ? advice.steps : []
    readonly property var _links:         (advice && advice.links) ? advice.links : []
    readonly property var _relatedParams: (advice && advice.relatedParams) ? advice.relatedParams : []

    QGCLabel {
        Layout.fillWidth:   true
        visible:            text !== ""
        wrapMode:           Text.WordWrap
        font.pointSize:     ScreenTools.largeFontPointSize
        font.bold:          true
        text:               (root.advice && root.advice.title) ? root.advice.title : ""
    }

    QGCLabel {
        Layout.fillWidth:   true
        visible:            text !== ""
        wrapMode:           Text.WordWrap
        text:               (root.advice && root.advice.why) ? root.advice.why : ""
    }

    ColumnLayout {
        Layout.fillWidth:   true
        visible:            root._steps.length > 0
        spacing:            ScreenTools.defaultFontPixelHeight / 4

        Repeater {
            model: root._steps

            RowLayout {
                Layout.fillWidth:   true
                spacing:            ScreenTools.defaultFontPixelWidth

                QGCLabel {
                    Layout.alignment:   Qt.AlignTop
                    text:               (index + 1) + "."
                }

                QGCLabel {
                    Layout.fillWidth:   true
                    wrapMode:           Text.WordWrap
                    text:               modelData
                }
            }
        }
    }

    QGCLabel {
        Layout.fillWidth:   true
        visible:            root._relatedParams.length > 0
        wrapMode:           Text.WordWrap
        text:               qsTr("Related parameters: %1").arg(root._relatedParams.join(", "))
    }

    QGCLabel {
        Layout.fillWidth:   true
        visible:            root._links.length > 0
        wrapMode:           Text.WordWrap
        text:               qsTr("References: %1").arg(root._links.join(", "))
    }
}
