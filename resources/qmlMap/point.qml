import QtQuick 2.15
import QtLocation 5.15

MapQuickItem {
    property color colorObj: "blue"
    property real sizeObj: 14

    sourceItem: Rectangle {
        width: sizeObj
        height: width
        radius: width / 2
        color: colorObj
        border {
            width: 2
            color: Qt.darker(colorObj, 1.5)
        }
        anchors.centerIn: parent
    }
}
