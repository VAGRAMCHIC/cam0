import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Cam0 1.0

ApplicationWindow {
    id: window

    width: 1280
    height: 820
    minimumWidth: 960
    minimumHeight: 640
    visible: true
    title: "cam0"
    color: "#111315"

    palette.window: "#111315"
    palette.windowText: "#e6e8e9"
    palette.base: "#191c1f"
    palette.alternateBase: "#202428"
    palette.text: "#e6e8e9"
    palette.button: "#252a2e"
    palette.buttonText: "#e6e8e9"
    palette.highlight: "#d69b45"
    palette.highlightedText: "#111315"

    Connections {
        target: captureSession
        function onFrameReady(frame) {
            preview.setFrame(frame)
        }
    }

    header: Rectangle {
        height: 54
        color: "#191c1f"
        border.color: "#2b3034"
        border.width: 1

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 20
            anchors.rightMargin: 18
            spacing: 14

            Label {
                text: "cam0"
                color: "#e6e8e9"
                font.pixelSize: 20
                font.weight: Font.DemiBold
            }
            Rectangle { width: 1; height: 22; color: "#343a3f" }
            Label {
                text: "CAMERA WORKSPACE"
                color: "#858d93"
                font.pixelSize: 10
                font.letterSpacing: 1.4
            }
            Item { Layout.fillWidth: true }
            Rectangle {
                width: 8
                height: 8
                radius: 4
                color: captureSession.running ? "#75b987" : "#697177"
            }
            Label {
                text: captureSession.running ? "LIVE PREVIEW" : "V4L2 CAPTURE ENGINE"
                color: captureSession.running ? "#8fc69c" : "#b88a4a"
                font.pixelSize: 10
                font.letterSpacing: 1
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 14

        Rectangle {
            Layout.preferredWidth: 340
            Layout.fillHeight: true
            color: "#191c1f"
            radius: 5
            border.color: "#2b3034"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 11

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "CAMERAS"
                        color: "#aeb5ba"
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1
                    }
                    Item { Layout.fillWidth: true }
                    Label {
                        text: cameraSourceModel.cameraCount
                        color: "#d69b45"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }
                }

                ComboBox {
                    id: deviceSelector
                    Layout.fillWidth: true
                    model: cameraSourceModel
                    textRole: "name"
                    valueRole: "path"
                    enabled: !captureSession.running
                    currentIndex: cameraSourceModel.cameraCount > 0 ? 0 : -1
                    delegate: ItemDelegate {
                        required property int index
                        required property string path
                        required property string name
                        width: deviceSelector.width
                        text: name + "  ·  " + path
                        highlighted: deviceSelector.highlightedIndex === index
                    }
                    contentItem: Label {
                        leftPadding: 10
                        rightPadding: 28
                        text: deviceSelector.currentIndex >= 0
                              ? deviceSelector.displayText
                              : "No camera selected"
                        color: "#e6e8e9"
                        verticalAlignment: Text.AlignVCenter
                        elide: Text.ElideRight
                        font.pixelSize: 11
                    }
                    background: Rectangle {
                        color: "#22272b"
                        radius: 4
                        border.color: "#3a4248"
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Button {
                        Layout.fillWidth: true
                        text: captureSession.running ? "Stop preview" : "Start preview"
                        enabled: captureSession.running || deviceSelector.currentIndex >= 0
                        onClicked: {
                            if (captureSession.running) {
                                captureSession.stop()
                            } else {
                                captureSession.start(deviceSelector.currentValue)
                            }
                        }
                        background: Rectangle {
                            color: parent.down ? "#9b7138" : (captureSession.running ? "#5c3734" : "#8e6837")
                            radius: 4
                        }
                        contentItem: Label {
                            text: parent.text
                            color: "#fff8ed"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.pixelSize: 12
                            font.weight: Font.DemiBold
                        }
                    }
                    Button {
                        text: "↻"
                        width: 42
                        enabled: !captureSession.running
                        onClicked: cameraModel.refresh()
                        background: Rectangle {
                            color: parent.down ? "#343a3f" : "#292f34"
                            radius: 4
                            border.color: "#3a4248"
                        }
                        contentItem: Label {
                            text: parent.text
                            color: "#e6e8e9"
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            font.pixelSize: 17
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: "#30363a" }

                Label {
                    Layout.fillWidth: true
                    text: "SESSION STATUS"
                    color: "#b88a4a"
                    font.pixelSize: 9
                    font.weight: Font.DemiBold
                    font.letterSpacing: 0.7
                }
                Label {
                    Layout.fillWidth: true
                    text: captureSession.status
                    color: "#aeb5ba"
                    font.pixelSize: 10
                    wrapMode: Text.WrapAnywhere
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: "#30363a" }

                Label {
                    Layout.fillWidth: true
                    text: "DEVICE INVENTORY"
                    color: "#aeb5ba"
                    font.pixelSize: 10
                    font.weight: Font.DemiBold
                    font.letterSpacing: 0.7
                }

                ListView {
                    id: deviceList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 7
                    model: cameraModel

                    delegate: Rectangle {
                        required property string path
                        required property string name
                        required property string driver
                        required property string busInfo
                        required property string version
                        required property string capabilities
                        required property bool supportsVideoCapture
                        required property bool supportsStreaming
                        required property string formatsSummary

                        width: ListView.view.width
                        height: details.implicitHeight + 18
                        radius: 4
                        color: "#22272b"
                        border.color: supportsVideoCapture ? "#46534b" : "#343b40"

                        ColumnLayout {
                            id: details
                            anchors.fill: parent
                            anchors.margins: 9
                            spacing: 4

                            Label {
                                Layout.fillWidth: true
                                text: name.length > 0 ? name : "Unnamed V4L2 device"
                                color: "#e6e8e9"
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                            }
                            Label {
                                text: path
                                color: "#d69b45"
                                font.pixelSize: 10
                            }
                            Label {
                                Layout.fillWidth: true
                                text: driver + " · " + busInfo
                                color: "#929ba1"
                                font.pixelSize: 9
                                wrapMode: Text.WrapAnywhere
                            }
                            Label {
                                Layout.fillWidth: true
                                text: capabilities
                                color: supportsVideoCapture ? "#aab5ac" : "#c17d70"
                                font.pixelSize: 9
                                wrapMode: Text.WordWrap
                            }
                            Label {
                                Layout.fillWidth: true
                                text: supportsVideoCapture ? formatsSummary : "Metadata/output node — not a preview source"
                                color: "#8f999f"
                                font.pixelSize: 9
                                wrapMode: Text.WrapAnywhere
                                maximumLineCount: 5
                                elide: Text.ElideRight
                            }
                        }
                    }
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                }

                Label {
                    Layout.fillWidth: true
                    text: cameraModel.status
                    color: "#737d83"
                    font.pixelSize: 9
                    wrapMode: Text.WordWrap
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            color: "#191c1f"
            radius: 5
            border.color: "#2b3034"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 12
                spacing: 10

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "LIVE VIEW"
                        color: "#aeb5ba"
                        font.pixelSize: 10
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1
                    }
                    Item { Layout.fillWidth: true }
                    Label {
                        text: captureSession.running ? captureSession.activeDevice : "NO ACTIVE STREAM"
                        color: captureSession.running ? "#8fc69c" : "#737d83"
                        font.pixelSize: 9
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    color: "#090b0c"
                    radius: 3
                    border.color: "#30363a"
                    clip: true

                    CameraPreview {
                        id: preview
                        anchors.fill: parent
                    }

                    Column {
                        anchors.centerIn: parent
                        spacing: 7
                        visible: !captureSession.running
                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "cam0"
                            color: "#b88a4a"
                            font.pixelSize: 22
                            font.weight: Font.DemiBold
                        }
                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "Select a camera and start preview"
                            color: "#778187"
                            font.pixelSize: 11
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "V4L2 MMAP · dedicated capture thread"
                        color: "#737d83"
                        font.pixelSize: 9
                    }
                    Item { Layout.fillWidth: true }
                    Label {
                        text: "MJPEG / YUYV / GREY"
                        color: "#8c969c"
                        font.pixelSize: 9
                    }
                }
            }
        }
    }
}
