/*******************************************************************************
 *  Copyright 2012-2024 Esri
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

import Esri.ArcGISRuntime.Toolkit.Controller

import QtQuick
import QtQuick.Controls

ListView {
    id: fieldsPopupElementView

    /*!
      \internal
    This class is an internal implementation detail and is subject to change.
    */
    property var controller: null

    height: count > 0 ? contentHeight : 0
    interactive: false
    model: controller ? controller.labelsAndValues.filter(field => String(field.label ?? "").trim().length > 0
                                                                || String(field.formattedValue ?? "").trim().length > 0) : null
    clip: true
    focus: true

    header: count > 0 && controller && controller.title.trim().length > 0 ? fieldHeader : null

    Component {
        id: fieldHeader
        Label {
            text: fieldsPopupElementView.controller?.title ?? ""
            wrapMode: Text.WordWrap
            width: fieldsPopupElementView.width
            font.pixelSize: 20
            rightPadding: 10
            leftPadding: 10
        }
    }

    delegate: Rectangle {
        width: parent.width
        height: Math.max(fieldLabel.implicitHeight, fieldValue.implicitHeight) + 12
        color: index % 2 === 1 ? Qt.rgba(palette.text.r, palette.text.g, palette.text.b, 0.06) : "transparent"

        Row {
            width: parent.width
            Label {
                id: fieldLabel
                y: 6
                text: model.modelData["label"] ?? ""
                wrapMode: Text.Wrap
                width: Math.max(0, (parent.width - divider.width) * 0.4)
                font.weight: Font.Bold
                rightPadding: 10
                leftPadding: 10
            }

            Rectangle {
                id: divider
                width: 2
                height: parent.parent.height
                color: palette.text
                opacity: 0.15
            }

            Label {
                id: fieldValue
                y: 6
                width: Math.max(0, parent.width - fieldLabel.width - divider.width)
                readonly property string formattedValue: model.modelData["formattedValue"] ?? ""
                readonly property bool isLink: formattedValue.toLowerCase().startsWith("http")
                textFormat: isLink ? Text.RichText : Text.PlainText
                text: {
                    if (!isLink)
                        return formattedValue
                    const href = formattedValue.replace(/&/g, "&amp;").replace(/"/g, "&quot;")
                                               .replace(/</g, "&lt;").replace(/>/g, "&gt;")
                    return popupView.changeHyperlinkColor(`<a href="${href}">${qsTr("View")}</a>`)
                }
                wrapMode: Text.Wrap
                rightPadding: 10
                leftPadding: 10
                onLinkActivated: link => {
                    // emit signal to bubble up link to PopupViewController
                    controller.clickedUrl(link);
                    if (link !== "" && link !== undefined && popupView.openUrlsWithSystemDefaultApplication) {
                        Qt.openUrlExternally(link);
                    }
                }

                HoverHandler {
                    enabled: parent.hoveredLink
                    cursorShape: Qt.PointingHandCursor
                }
            }
        }
    }
}
