import QtQuick
import QtQuick.Controls

ApplicationWindow {
    visible: true
    width: 900
    height: 600
    title: "TPC Headless Dashboard"

    Column {
        anchors.fill: parent
        spacing: 8
        padding: 12
        Label { text: "Alternative QML UI layer (interface-driven)" }
        ProgressBar { id: netProgress; from: 0; to: 100; value: 0 }
        ProgressBar { id: extractProgress; from: 0; to: 100; value: 0 }
        TextArea { id: logs; readOnly: true; wrapMode: TextArea.Wrap }
    }
}
