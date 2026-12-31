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
    id: root

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)

    topPadding: 8
    bottomPadding: 8
    leftPadding: 4
    rightPadding: 4
    spacing: 8
    icon {
        width: 16
        height: 16
        color: root.tabTextColor
    }
    readonly property color tabTextColor: !root.enabled ? Calcite.text3 :
                                          root.checked || root.hovered || root.down ? Calcite.text1 :
                                                                                      Calcite.text3

    contentItem: IconLabel {
        spacing: root.spacing
        mirrored: root.mirrored
        display: root.display
        icon: root.icon
        text: root.text
        font: root.font
        color: root.tabTextColor
    }

    background: Item {
        implicitHeight: 40
        Rectangle {
            width: parent.width
            height: root.checked && root.visualFocus ? 4 : 2
            y: root.T.TabBar.position === T.TabBar.Footer ? 0 : parent.height - height
            color: root.checked || root.down || root.visualFocus ? Calcite.brand : Calcite.border3
            visible: root.enabled &&
                     (root.checked || root.hovered || root.down || root.visualFocus)
        }

        Item {
            anchors.fill: parent
            anchors.margins: 2
            visible: root.visualFocus

            Rectangle {
                width: parent.width
                height: 1
                color: Calcite.brandHover
            }
            Rectangle {
                width: parent.width
                height: 1
                y: parent.height - height
                color: Calcite.brandHover
            }
            Rectangle {
                width: 1
                height: parent.height
                color: Calcite.brandHover
            }
            Rectangle {
                width: 1
                height: parent.height
                x: parent.width - width
                color: Calcite.brandHover
            }
        }
    }
}
