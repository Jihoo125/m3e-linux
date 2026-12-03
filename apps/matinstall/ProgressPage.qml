import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Materialized as M3

Item {
    id: page
    property var wizard

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 32
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            spacing: 16
            M3.M3CircularProgress {
                running: installer.installing
                visible: installer.installing
                implicitWidth: 40; implicitHeight: 40
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 4
                M3.M3Label {
                    text: installer.installing ? qsTr("Installing Materialized Linux…") : qsTr("Installation run finished")
                    scale: "headlineSmall"
                    emphasized: true
                }
                M3.M3Label {
                    Layout.fillWidth: true
                    text: qsTr("Real installer steps streamed from matinstall-core. There is no percentage estimate; the log below is the ground truth. Do not power off the machine.")
                    scale: "bodyMedium"
                    wrapMode: Text.WordWrap
                    textColor: M3.M3Theme.color("onSurfaceVariant")
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            radius: M3.M3Theme.radius("medium")
            color: M3.M3Theme.color("surfaceContainerLowest")
            ScrollView {
                anchors.fill: parent
                anchors.margins: 8
                clip: true
                TextArea {
                    id: logView
                    readOnly: true
                    text: installer.logText
                    font.family: "monospace"
                    font.pixelSize: 12
                    wrapMode: TextEdit.WrapAnywhere
                    selectByMouse: true
                    color: M3.M3Theme.color("onSurface")
                    background: null
                    Accessible.name: qsTr("Installation log")
                    onTextChanged: cursorPosition = length
                }
            }
        }
    }
}