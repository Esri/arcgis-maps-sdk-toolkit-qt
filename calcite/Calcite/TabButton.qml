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
import QtQuick
import QtQuick.Controls.impl
import QtQuick.Templates as T

T.TabButton {
    id: control

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)

    topPadding: 8
    bottomPadding: 8
    leftPadding: 4
    rightPadding: 4
    spacing: 8
    icon.width: 16
    icon.height: 16
    readonly property color tabTextColor: !control.enabled ? Calcite.text3 :
                                          control.checked || control.hovered || control.down ? Calcite.text1 :
                                                                                              Calcite.text3
    icon.color: tabTextColor

    contentItem: IconLabel {
        spacing: control.spacing
        mirrored: control.mirrored
        display: control.display
        icon: control.icon
        text: control.text
        font: control.font
        color: control.tabTextColor
    }

    background: Item {
        implicitHeight: 40
        Rectangle {
            id: selectedIndicator
            width: parent.width
            height: control.checked && control.visualFocus ? 4 : 2
            y: control.T.TabBar.position === T.TabBar.Footer ? 0 : parent.height - height
            color: control.checked || control.down || control.visualFocus ? Calcite.brand :
                   control.hovered ? Calcite.border3 : "transparent"
            visible: control.enabled &&
                     (control.checked || control.hovered || control.down || control.visualFocus)
        }

        Rectangle {
            anchors.fill: parent
            anchors.margins: 2
            color: "transparent"
            border.color: Calcite.brandHover
            visible: control.visualFocus
        }
    }
}
