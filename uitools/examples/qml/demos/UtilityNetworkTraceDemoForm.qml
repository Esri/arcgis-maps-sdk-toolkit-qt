/*******************************************************************************
 *  Copyright 2012-2022 Esri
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
import QtQuick.Controls
import Esri.Examples
import Esri.ArcGISRuntime.Toolkit
import DemoApp

DemoPage {
    mapViewContents: Component {
        MapView {
            id: view
            readonly property bool compact: width < utilityNetworkTrace.implicitWidth + 128
            viewInsets.left: !compact && utilityNetworkTrace.visible ? utilityNetworkTrace.width : 0
            viewInsets.bottom: compact ? panelToggle.height : 0

            Button {
                id: panelToggle
                anchors.bottom: parent.bottom
                visible: view.compact
                width: parent.width
                height: Math.max(44, implicitHeight)
                checkable: true
                text: checked ? qsTr("Show trace") : qsTr("Show map")
            }

            Connections {
                target: utilityNetworkTrace.controller
                function onIsAddingStartingPointEnabledChanged() {
                    panelToggle.checked = utilityNetworkTrace.controller.isAddingStartingPointEnabled
                }
            }

            UtilityNetworkTrace {
                id: utilityNetworkTrace
                geoView: view
                visible: !view.compact || !panelToggle.checked
                anchors {
                    left: parent.left
                    top: parent.top
                    bottom: view.compact ? panelToggle.top : parent.bottom
                }
            }
            UtilityNetworkTraceDemo {
                id: demo
                geoView: view
            }
        }
    }
}
