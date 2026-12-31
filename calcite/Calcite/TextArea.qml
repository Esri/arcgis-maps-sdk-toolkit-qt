/*******************************************************************************
 *  Copyright 2026 Esri
 *
 *  Licensed under the Apache License, Version 2.0 (the "License");
 *  you may not use this file except in compliance with the License.
 *  You may obtain a copy of the License at
 *
 *  http://www.apache.org/licenses/LICENSE-2.0
 *
 *  Unless required by applicable law or agreed to in writing, software
 *  distributed under the License is distributed on an "AS IS" BASIS,
 *  WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *  See the License for the specific language governing permissions and
 *  limitations under the License.
 ******************************************************************************/
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Templates as T

T.TextArea {
    id: root

    readonly property var styleHints: Qt.styleHints

    implicitWidth: Math.max(contentWidth + leftPadding + rightPadding,
                            implicitBackgroundWidth + leftInset + rightInset,
                            placeholder.implicitWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(contentHeight + topPadding + bottomPadding,
                             implicitBackgroundHeight + topInset + bottomInset,
                             placeholder.implicitHeight + topPadding + bottomPadding)

    padding: 5
    wrapMode: TextEdit.Wrap

    color: root.enabled ? Calcite.text1 : Calcite.text2
    placeholderTextColor: Calcite.text3
    selectionColor: Calcite.brandHover
    selectedTextColor: Calcite.offWhite

    cursorDelegate: cursorDelegateComponent

    Component {
        id: cursorDelegateComponent

        Rectangle {
            id: cursor
            property bool blinkVisible: true
            color: Calcite.text1
            width: 1
            opacity: blinkVisible ? 1 : 0
            visible: root.cursorVisible && root.activeFocus &&
                     root.selectionStart === root.selectionEnd

            Connections {
                target: root
                function onCursorPositionChanged() {
                    cursor.blinkVisible = true
                    if (root.cursorVisible && root.activeFocus && root.styleHints.cursorFlashTime > 0)
                        timer.restart()
                }
            }

            Timer {
                id: timer
                running: root.cursorVisible && root.activeFocus && root.styleHints.cursorFlashTime > 0
                repeat: true
                interval: root.styleHints.cursorFlashTime / 2
                onTriggered: cursor.blinkVisible = !cursor.blinkVisible
                onRunningChanged: cursor.blinkVisible = true
            }
        }
    }

    Text {
        id: placeholder
        x: root.leftPadding
        y: root.topPadding
        width: root.width - root.leftPadding - root.rightPadding
        height: root.height - root.topPadding - root.bottomPadding
        text: root.placeholderText
        font: root.font
        color: root.placeholderTextColor
        horizontalAlignment: root.horizontalAlignment
        verticalAlignment: root.verticalAlignment
        wrapMode: root.wrapMode
        elide: Text.ElideRight
        visible: !root.length && !root.preeditText &&
                 (!root.activeFocus || root.horizontalAlignment !== Qt.AlignHCenter)
    }

    background: Rectangle {
        implicitWidth: 150
        implicitHeight: 80
        color: Calcite.foreground1
        opacity: root.enabled ? 1 : 0.3
        border {
            width: 1
            color: root.activeFocus ? Calcite.brand : Calcite.borderInput
        }
    }
}
