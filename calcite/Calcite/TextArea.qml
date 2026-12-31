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
    id: control

    implicitWidth: Math.max(contentWidth + leftPadding + rightPadding,
                            implicitBackgroundWidth + leftInset + rightInset,
                            placeholder.implicitWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(contentHeight + topPadding + bottomPadding,
                             implicitBackgroundHeight + topInset + bottomInset,
                             placeholder.implicitHeight + topPadding + bottomPadding)

    padding: 5
    wrapMode: TextEdit.Wrap

    color: control.enabled ? Calcite.text1 : Calcite.text2
    placeholderTextColor: Calcite.text3
    selectionColor: Calcite.brandHover
    selectedTextColor: Calcite.offWhite

    cursorDelegate: Rectangle {
        id: cursor
        color: Calcite.text1
        width: 1
        visible: control.activeFocus && control.selectionStart === control.selectionEnd

        Connections {
            target: control
            function onCursorPositionChanged() {
                cursor.opacity = 1
                if (control.activeFocus && Qt.styleHints.cursorFlashTime > 0)
                    timer.restart()
            }
        }

        Timer {
            id: timer
            running: control.activeFocus && Qt.styleHints.cursorFlashTime > 0
            repeat: true
            interval: Qt.styleHints.cursorFlashTime / 2
            onTriggered: cursor.opacity = !cursor.opacity ? 1 : 0
            onRunningChanged: cursor.opacity = 1
        }
    }

    Text {
        id: placeholder
        x: control.leftPadding
        y: control.topPadding
        width: control.width - control.leftPadding - control.rightPadding
        height: control.height - control.topPadding - control.bottomPadding
        text: control.placeholderText
        font: control.font
        color: control.placeholderTextColor
        horizontalAlignment: control.horizontalAlignment
        verticalAlignment: control.verticalAlignment
        wrapMode: control.wrapMode
        visible: !control.length && !control.preeditText &&
                 (!control.activeFocus || control.horizontalAlignment !== Qt.AlignHCenter)
    }

    background: Rectangle {
        implicitWidth: 150
        implicitHeight: 80
        color: Calcite.foreground1
        opacity: control.enabled ? 1 : 0.3
        border {
            width: 1
            color: control.activeFocus ? Calcite.brand : Calcite.borderInput
        }
    }
}
