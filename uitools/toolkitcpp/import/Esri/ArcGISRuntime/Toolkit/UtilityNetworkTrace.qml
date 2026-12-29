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
import Esri.ArcGISRuntime.Toolkit.Controller

import QtQuick
import QtQml
import QtQuick.Controls
import QtQuick.Effects
import QtQuick.Layouts

/*!
 \qmltype UtilityNetworkTrace
 \inqmlmodule Esri.ArcGISRuntime.Toolkit
 \ingroup ArcGISQtToolkitUiQmlViews
 \since Esri.ArcGISRuntime 200.0
 \brief The user interface for the UtilityNetworkTrace tool.

 The UI is only displayed if there is at least one Utility Network loaded in the data model.
 When there are multiple Utility Networks present in the map, the first one in the list is displayed.

 The UI includes a TabBar with one tab for configuring a new trace and another Tab for displaying results.

 The new trace Tab includes a custom UtilityNetworkTraceStartingPointsModel for displaying the different
 properties of starting points in the UI.

 The result Tab itself contains a TabBar of the results made up of custom Tabs defined in
 UtilityNetworkFunctionTraceResultsModel.
 */

Pane {
    id: utilityNetworkTrace
    implicitHeight: 600
    implicitWidth: 360
    height: parent ? parent.height : implicitHeight
    width: parent ? Math.min(parent.width, implicitWidth) : implicitWidth

    /*!
      \internal
    */
    property var controller: UtilityNetworkTraceController { }

    /*!
       \qmlproperty GeoView geoView
       \brief The \c GeoView for this tool. Currently, it can be a \c Map; but could be extended to use a \c Scene as well.
     */
    property var geoView;

    Binding {
        target: controller
        property: "geoView"
        value: geoView
    }

    wheelEnabled: true
    hoverEnabled: true

    component TraceIconButton: Button {
        icon.color: this.textColor ?? palette.buttonText
        icon.width: 16
        icon.height: 16
    }

    contentItem: ColumnLayout {

        id: root

        TabBar {
            id: bar

            Layout.fillWidth: true

            TabButton {
                text: qsTr("New Trace")
                font.pixelSize: 14
            }
            TabButton {
                text: qsTr("Trace Result")
                font.pixelSize: 14
            }
        }

        StackLayout {
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            currentIndex: bar.currentIndex
            clip: true

            ScrollView {
                id: traceScroll
                contentWidth: availableWidth
                contentHeight: gridLayoutTrace.height
                clip: true

                ColumnLayout {
                    id: gridLayoutTrace
                    spacing: 5
                    width: traceScroll.availableWidth

                    Label {
                        text: qsTr("Trace Configuration")
                    }

                    ComboBox {
                        Layout.margins: 5
                        id: traceConfigurationBox
                        model: controller.traceConfigurationNames
                        Layout.fillWidth: true
                        onCurrentIndexChanged: {
                            controller.setSelectedTraceConfigurationNameByIndex(currentIndex);
                        }
                    }

                    Label {
                        text: qsTr("Starting Points")
                    }

                    GridLayout {
                        Layout.fillWidth: true
                        uniformCellWidths: true
                        columnSpacing: 6
                        columns: removeAllButton.visible && width >= 2 * Math.ceil(Math.max(removeAllButton.implicitWidth, selectStartingPointButton.implicitWidth)) + columnSpacing ? 2 : 1

                        TraceIconButton {
                            id: removeAllButton
                            icon.source: "qrc:/Esri/ArcGISRuntime/Toolkit/trash.svg"
                            text: qsTr("Remove All")
                            flat: true
                            Layout.fillWidth: true
                            onClicked: controller.removeAllStartingPoints()
                            visible: startPointList.count > 0 && !controller.isAddingStartingPointEnabled

                            Binding {
                                target: removeAllButton
                                property: "textColor"
                                value: removeAllButton.color ?? removeAllButton.palette.buttonText
                                when: "textColor" in removeAllButton
                            }

                            Rectangle {
                                anchors.fill: parent
                                color: "transparent"
                                border.color: removeAllButton.icon.color
                            }
                        }

                        TraceIconButton {
                            id: selectStartingPointButton
                            highlighted: true
                            icon.color: this.textColor ?? palette.highlightedText
                            icon.source: controller.isAddingStartingPointEnabled ? "" : "qrc:/Esri/ArcGISRuntime/Toolkit/plus-circle.svg"
                            text: controller.isAddingStartingPointEnabled ? qsTr("Cancel") : qsTr("Add Starting Point")
                            Layout.fillWidth: true
                            onClicked: controller.isAddingStartingPointEnabled = !controller.isAddingStartingPointEnabled
                        }
                    }

                    Label {
                        visible: controller.isAddingStartingPointEnabled
                        text: qsTr("Select a starting point on the map.")
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                    }

                    BusyIndicator {
                        Layout.alignment: Qt.AlignHCenter
                        running: controller.isAddingStartingPointInProgress
                        visible: running
                    }

                    Repeater {
                        id: startPointList
                        model: controller.startingPoints
                        delegate: Pane {
                            id: pointPane
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0

                            ColumnLayout {
                                width: pointPane.availableWidth
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Image {
                                        Layout.preferredWidth: 32
                                        Layout.preferredHeight: 32
                                        Layout.rightMargin: 6
                                        source: featureSwatch
                                        visible: status === Image.Ready
                                        fillMode: Image.PreserveAspectFit
                                        mipmap: true
                                        layer.enabled: visible
                                        layer.effect: MultiEffect {
                                            brightness: 1.0
                                            colorization: 1.0
                                            colorizationColor: sourceLabel.color
                                        }
                                        Accessible.ignored: true
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true

                                        Label {
                                            id: sourceLabel
                                            Layout.fillWidth: true
                                            wrapMode: Text.Wrap
                                            text: sourceName
                                            horizontalAlignment: Text.AlignLeft
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            wrapMode: Text.Wrap
                                            text: groupName
                                            horizontalAlignment: Text.AlignLeft
                                        }
                                    }
                                    TraceIconButton {
                                        Layout.preferredWidth: 48
                                        icon.source: "qrc:/Esri/ArcGISRuntime/Toolkit/zoom-to-object.svg"
                                        Accessible.name: qsTr("Zoom to starting point")
                                        onClicked: controller.zoomToStartingPoint(index)
                                    }
                                    TraceIconButton {
                                        Layout.preferredWidth: 48
                                        icon.source: "qrc:/Esri/ArcGISRuntime/Toolkit/trash.svg"
                                        Accessible.name: qsTr("Remove starting point")
                                        onClicked: controller.removeStartingPoint(index)
                                    }
                                }
                                RowLayout {
                                    spacing: 4
                                    Layout.fillWidth: true

                                    ComboBox {
                                        id: multipleTerminalsCombo
                                        Layout.fillWidth: true
                                        padding: 0
                                        visible: hasMultipleTerminals
                                        model: multipleTerminalNames
                                        onCurrentIndexChanged: {
                                            if (selectedTerminalIndex !== currentIndex)
                                                selectedTerminalIndex = currentIndex;
                                        }
                                    }

                                    Slider {
                                        id: slider
                                        Layout.fillWidth: true
                                        padding: 0
                                        stepSize: 0.01
                                        snapMode: Slider.SnapAlways
                                        from: 0.0
                                        to: 1.0
                                        visible: hasFractionAlongEdge
                                        value: fractionAlongEdge
                                        onValueChanged: {
                                            if (fractionAlongEdge !== value) {
                                                fractionAlongEdge = value
                                            }
                                        }
                                    }
                                    Label {
                                        text: slider.value.toFixed(2)
                                        visible: hasFractionAlongEdge
                                    }
                                }
                            }
                        }
                    }

                }
            }

            ColumnLayout {
                id: gridLayoutTraceResults
                spacing: 5
                width: root.width

                BusyIndicator {
                    Layout.alignment: Qt.AlignHCenter
                    running: controller.isTraceInProgress
                    visible: running
                }

                ListView {
                    id: functionResultsList
                    anchors.margins: 4
                    width: parent.width
                    Layout.preferredHeight: 250
                    clip: true
                    ScrollBar.vertical: ScrollBar {}
                    model: controller.functionResults
                    delegate: Pane {
                        ColumnLayout {
                            width: functionResultsList.width - (functionResultsList.anchors.margins * 4)
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 1
                                ColumnLayout {
                                    Layout.fillWidth: true

                                    Label {
                                        Layout.fillWidth: true
                                        elide: Text.ElideRight
                                        text: name + ": " + value
                                        horizontalAlignment: Text.AlignLeft
                                    }
                                }
                            }
                        }
                    }
                }

                Button {
                    id: clearTraceResults
                    text: "Clear results"
                    Layout.alignment: Qt.AlignCenter | Qt.AlignBottom
                    Layout.maximumWidth: Layout.maximumHeight
                    padding: 0
                    onClicked: {
                        bar.currentIndex = 0
                        controller.resetTraceResults()
                    }
                    enabled: controller.isResetResultsEnabled
                    visible: true
                }
            }
        }

        ColumnLayout {
            visible: bar.currentIndex === 0
            Layout.fillWidth: true

            Frame {
                id: startingPointWarning
                readonly property color warningAccent: "gold"
                visible: controller.isInsufficientStartingPoints || controller.isAboveMinimumStartingPoint
                Layout.fillWidth: true
                implicitHeight: warningRow.implicitHeight + 18
                padding: 0

                Rectangle {
                    width: parent.width
                    height: 2
                    color: startingPointWarning.warningAccent
                }

                RowLayout {
                    id: warningRow
                    anchors.fill: parent
                    anchors.margins: 8
                    anchors.topMargin: 10
                    spacing: 8

                    Label {
                        text: "\u26a0\ufe0e"
                        font.pixelSize: 32
                        color: startingPointWarning.warningAccent
                        Accessible.ignored: true
                    }

                    Label {
                        Layout.fillWidth: true
                        text: controller.isInsufficientStartingPoints
                              ? qsTr("The selected trace configuration requires additional starting points.")
                              : qsTr("There are more starting points than required for the selected trace configuration.")
                        font.weight: Font.DemiBold
                        wrapMode: Text.Wrap
                    }
                }
            }

            Button {
                id: runTrace
                text: qsTr("Run trace")
                Layout.fillWidth: true
                onClicked: {
                    bar.currentIndex = 1
                    controller.runTrace("n/a")
                }
                enabled: !controller.isInsufficientStartingPoints && !controller.isTraceInProgress
            }
        }
    }
}
