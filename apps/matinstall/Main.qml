import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Materialized as M3

ApplicationWindow {
    id: root
    width: 1024; height: 760
    minimumWidth: 800; minimumHeight: 600
    visible: true
    title: qsTr("Install Materialized Linux")
    color: M3.M3Theme.color("background")

    // Wizard state. Options live here so every page shares one source of truth.
    property int step: 0
    property string selectedDisk: ""
    property var selectedDiskInfo: null
    property string optHostname: "materialized"
    property string optUsername: ""
    property string optPassword: ""
    property string optPassword2: ""
    property string optFs: "ext4"

    readonly property var stepTitles: [
        qsTr("Welcome"), qsTr("Disk"), qsTr("Options"), qsTr("Summary"),
        qsTr("Confirm"), qsTr("Progress"), qsTr("Done")
    ]
    readonly property bool hostnameValid:
        optHostname.length > 0 && optHostname.length <= 253 &&
        /^[A-Za-z0-9]([A-Za-z0-9-]{0,61}[A-Za-z0-9])?(\.[A-Za-z0-9]([A-Za-z0-9-]{0,61}[A-Za-z0-9])?)*$/.test(optHostname)
    readonly property bool usernameValid: /^[a-z_][a-z0-9_-]{0,31}$/.test(optUsername)
    readonly property bool passwordsValid:
        optPassword.length >= 8 && optPassword.length <= 1024 && optPassword === optPassword2
    readonly property bool optionsValid: hostnameValid && usernameValid && passwordsValid
    readonly property bool canAdvance: {
        if (step === 0) return true
        if (step === 1) return selectedDisk !== ""
        if (step === 2) return optionsValid
        if (step === 3) return installer.hasPlan
        return false
    }

    function runPlan() {
        installer.plan(optHostname, optUsername, optPassword, selectedDisk, optFs)
    }

    onStepChanged: {
        if (step === 3) runPlan()
        // Leaving the Confirm page always revokes the erase confirmation.
        if (step !== 4) installer.confirmed = false
    }

    Component.onCompleted: installer.enumerateDisks()

    Connections {
        target: installer
        function onFinished(success, message) { root.step = 6 }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        M3.M3TopAppBar {
            Layout.fillWidth: true
            headline: qsTr("Install Materialized Linux")
            subtitle: qsTr("Step %1 of 7 · %2").arg(root.step + 1).arg(root.stepTitles[root.step])
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: root.step
            WelcomePage { wizard: root }
            DiskPage { wizard: root }
            OptionsPage { wizard: root }
            SummaryPage { wizard: root }
            ConfirmPage { wizard: root }
            ProgressPage { wizard: root }
            DonePage { wizard: root }
        }

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 72
            color: M3.M3Theme.color("surfaceContainerLow")
            visible: root.step < 5
            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 24; anchors.rightMargin: 24
                spacing: 16
                M3.M3TextButton {
                    text: qsTr("Back")
                    visible: root.step > 0
                    enabled: !installer.installing
                    onClicked: root.step = root.step - 1
                }
                Item { Layout.fillWidth: true }
                Row {
                    spacing: 8
                    Layout.alignment: Qt.AlignVCenter
                    Repeater {
                        model: 7
                        delegate: Rectangle {
                            width: index === root.step ? 24 : 8
                            height: 8
                            radius: 4
                            anchors.verticalCenter: parent.verticalCenter
                            color: index === root.step ? M3.M3Theme.color("primary")
                                 : index < root.step ? M3.M3Theme.color("primaryContainer")
                                 : M3.M3Theme.color("surfaceVariant")
                            Behavior on width { NumberAnimation { duration: M3.M3Theme.duration("short3") } }
                        }
                    }
                }
                Item { Layout.fillWidth: true }
                M3.M3Button {
                    text: qsTr("Next")
                    visible: root.step < 4
                    enabled: root.canAdvance
                    onClicked: root.step = root.step + 1
                }
            }
        }
    }
}