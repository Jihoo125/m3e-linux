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
        spacing: 20

        Item { Layout.fillHeight: true }

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            width: 72; height: 72; radius: 36
            color: installer.resultSuccess ? M3.M3Theme.color("primaryContainer") : M3.M3Theme.color("errorContainer")
            M3.M3Label {
                anchors.centerIn: parent
                text: installer.resultSuccess ? "✓" : "✕"
                scale: "headlineMedium"
                textColor: installer.resultSuccess ? M3.M3Theme.color("onPrimaryContainer") : M3.M3Theme.color("onErrorContainer")
            }
        }
        M3.M3Label {
            Layout.alignment: Qt.AlignHCenter
            text: installer.resultSuccess ? qsTr("Installation complete") : qsTr("Installation failed")
            scale: "headlineMedium"
            emphasized: true
        }
        M3.M3Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: installer.resultMessage
            scale: "bodyLarge"
            wrapMode: Text.WordWrap
            textColor: M3.M3Theme.color("onSurfaceVariant")
        }
        M3.M3Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            visible: installer.resultSuccess
            text: qsTr("Remove the installation media when prompted, then reboot into your new system.")
            scale: "bodyMedium"
            wrapMode: Text.WordWrap
            textColor: M3.M3Theme.color("onSurfaceVariant")
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            spacing: 12
            M3.M3Button {
                text: qsTr("Reboot")
                visible: installer.resultSuccess
                Accessible.name: qsTr("Reboot the machine now")
                onClicked: installer.reboot()
            }
            M3.M3OutlinedButton {
                text: qsTr("Try again")
                visible: !installer.resultSuccess
                onClicked: wizard.step = 4
            }
            M3.M3TextButton {
                text: qsTr("Close")
                onClicked: Qt.quit()
            }
        }

        Item { Layout.fillHeight: true }
    }
}