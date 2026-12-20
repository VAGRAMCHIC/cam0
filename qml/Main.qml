import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: window

    width: 1240
    height: 820
    minimumWidth: 900
    minimumHeight: 620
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
            Label {
                text: "V4L2 CAPABILITY DISCOVERY"
                color: "#b88a4a"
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
            Layout.preferredWidth: 370
            Layout.fillHeight: true
            color: "#191c1f"
            radius: 5
            border.color: "#2b3034"

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 14
                spacing: 12

                RowLayout {
                    Layout.fillWidth: true
                    Label {
                        text: "DEVICES"
                        color: "#aeb5ba"
                        font.pixelSize: 11
                        font.weight: Font.DemiBold
                        font.letterSpacing: 1
                    }
                    Item { Layout.fillWidth: true }
                    Label {
                        text: cameraModel.deviceCount
                        color: "#d69b45"
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                    }
                }

                Button {
                    text: "Refresh devices and capabilities"
                    Layout.fillWidth: true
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
                        font.pixelSize: 12
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: "#30363a" }

                ListView {
                    id: deviceList
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 8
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
                        height: details.implicitHeight + 22
                        radius: 4
                        color: "#22272b"
                        border.color: supportsVideoCapture ? "#46534b" : "#343b40"

                        ColumnLayout {
                            id: details
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 6

                            Label {
                                Layout.fillWidth: true
                                text: name.length > 0 ? name : "Unnamed V4L2 device"
                                color: "#e6e8e9"
                                font.pixelSize: 13
                                font.weight: Font.DemiBold
                                elide: Text.ElideRight
                            }
                            Label {
                                text: path
                                color: "#d69b45"
                                font.pixelSize: 11
                            }
                            Label {
                                Layout.fillWidth: true
                                text: driver + "  ·  " + busInfo
                                color: "#929ba1"
                                font.pixelSize: 10
                                wrapMode: Text.WrapAnywhere
                            }
                            Label {
                                Layout.fillWidth: true
                                text: capabilities.length > 0 ? capabilities : "No capture capabilities"
                                color: supportsVideoCapture ? "#aab5ac" : "#c17d70"
                                font.pixelSize: 10
                                wrapMode: Text.WordWrap
                            }
                            Label {
                                text: "V4L2 API " + version
                                color: "#727c82"
                                font.pixelSize: 9
                            }
                            Rectangle {
                                Layout.fillWidth: true
                                height: 1
                                color: "#343a3f"
                            }
                            Label {
                                Layout.fillWidth: true
                                text: "FORMATS / RESOLUTIONS / FRAME RATES"
                                color: "#b88a4a"
                                font.pixelSize: 9
                                font.weight: Font.DemiBold
                                font.letterSpacing: 0.6
                                visible: supportsVideoCapture
                            }
                            Label {
                                Layout.fillWidth: true
                                text: formatsSummary
                                color: "#aeb5ba"
                                font.pixelSize: 10
                                wrapMode: Text.WrapAnywhere
                                visible: supportsVideoCapture
                            }
                            Label {
                                Layout.fillWidth: true
                                text: "Metadata/output node — not a video preview source"
                                color: "#c17d70"
                                font.pixelSize: 10
                                wrapMode: Text.WordWrap
                                visible: !supportsVideoCapture
                            }
                        }
                    }

                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                    Label {
                        anchors.centerIn: parent
                        width: parent.width - 24
                        visible: deviceList.count === 0
                        text: "No V4L2 devices found.\nConnect a camera and refresh."
                        color: "#858d93"
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        font.pixelSize: 12
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: "#30363a" }
                Label {
                    Layout.fillWidth: true
                    text: cameraModel.status
                    color: "#858d93"
                    font.pixelSize: 10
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
                anchors.centerIn: parent
                width: Math.min(parent.width - 48, 520)
                spacing: 12

                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    width: 54
                    height: 54
                    radius: 8
                    color: "#252a2e"
                    border.color: "#3a4248"
                    Label {
                        anchors.centerIn: parent
                        text: "cam0"
                        color: "#d69b45"
                        font.pixelSize: 15
                        font.weight: Font.DemiBold
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: "V4L2 capability discovery"
                    color: "#e6e8e9"
                    font.pixelSize: 18
                    font.weight: Font.DemiBold
                    horizontalAlignment: Text.AlignHCenter
                }
                Label {
                    Layout.fillWidth: true
                    text: "The device scanner now enumerates pixel formats, frame sizes and frame intervals. Capture nodes and metadata nodes are identified separately."
                    color: "#929ba1"
                    font.pixelSize: 12
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    text: "Live capture is the next milestone. No camera stream is opened by this discovery stage."
                    color: "#d69b45"
                    font.pixelSize: 11
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
            }
        }
    }
}
