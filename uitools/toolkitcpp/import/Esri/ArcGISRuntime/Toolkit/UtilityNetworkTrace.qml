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

    property bool autoZoomToTraceResults: true

    Connections {
        target: controller
        function onTraceExtentChanged() {
            if (utilityNetworkTrace.autoZoomToTraceResults && controller.hasTraceExtent)
                controller.zoomToResults()
        }
    }

    Binding {
        target: controller
        property: "geoView"
        value: geoView
    }

    wheelEnabled: true
    hoverEnabled: true

    component StartingPointPane: Pane {
        property var detailsPopup: null
    }

    component PointActionButton: TraceIconButton {
        Layout.preferredWidth: 40
        Layout.preferredHeight: 40
        leftPadding: 6
        rightPadding: 6
        topPadding: 6
        bottomPadding: 6
        icon.width: 22
        icon.height: 22
        ToolTip.text: Accessible.name
        ToolTip.visible: hovered || visualFocus
    }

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
            enabled: !controller.isTraceInProgress && !controller.isAddingStartingPointEnabled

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

            ColumnLayout {
                id: tracePage
                spacing: 0

                ScrollView {
                    id: traceScroll
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 0
                    Layout.maximumHeight: gridLayoutTrace.inspectedIndex < 0 ? Infinity : Math.min(contentHeight, tracePage.height * 2 / 3)
                    Layout.preferredHeight: contentHeight
                    readonly property real scrollbarOverlap: Math.max(0, effectiveScrollBarWidth - rightPadding)
                    contentWidth: availableWidth
                    contentHeight: gridLayoutTrace.implicitHeight
                    clip: true

                    ColumnLayout {
                        id: gridLayoutTrace
                        property int inspectedIndex: -1
                        property real listPosition: 0
                        onInspectedIndexChanged: {
                            if (inspectedIndex >= 0)
                                traceScroll.contentItem.contentY = 0
                            else
                                Qt.callLater(restoreListPosition)
                        }

                        function restoreListPosition() {
                            gridLayoutTrace.ensurePolished()
                            if (inspectedIndex < 0)
                                traceScroll.contentItem.contentY = Math.min(listPosition, Math.max(0, traceScroll.contentHeight - traceScroll.availableHeight))
                        }

                        spacing: 5
                        width: traceScroll.availableWidth - traceScroll.scrollbarOverlap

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

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                wrapMode: Text.Wrap
                                text: gridLayoutTrace.inspectedIndex < 0 ? qsTr("Starting Points") : qsTr("Asset Details")
                            }
                            RowLayout {
                                visible: gridLayoutTrace.inspectedIndex >= 0 && startPointList.count > 1
                                PointActionButton {
                                    icon.source: "qrc:/Esri/ArcGISRuntime/Toolkit/chevron-left.svg"
                                    Accessible.name: qsTr("Previous asset")
                                    onClicked: gridLayoutTrace.inspectedIndex = (gridLayoutTrace.inspectedIndex + startPointList.count - 1) % startPointList.count
                                }
                                Label {
                                    text: qsTr("%1/%2").arg(gridLayoutTrace.inspectedIndex + 1).arg(startPointList.count)
                                    Accessible.name: qsTr("Starting point %1 of %2").arg(gridLayoutTrace.inspectedIndex + 1).arg(startPointList.count)
                                }
                                PointActionButton {
                                    icon.source: "qrc:/Esri/ArcGISRuntime/Toolkit/chevron-left.svg"
                                    contentItem.rotation: 180
                                    Accessible.name: qsTr("Next asset")
                                    onClicked: gridLayoutTrace.inspectedIndex = (gridLayoutTrace.inspectedIndex + 1) % startPointList.count
                                }
                            }
                            PointActionButton {
                                id: closeDetailsButton
                                property Item focusReturnTarget: null
                                visible: gridLayoutTrace.inspectedIndex >= 0
                                icon.source: "qrc:/Esri/ArcGISRuntime/Toolkit/x.svg"
                                Accessible.name: qsTr("Close asset details")
                                onClicked: {
                                    gridLayoutTrace.inspectedIndex = -1
                                    if (focusReturnTarget)
                                        focusReturnTarget.forceActiveFocus(Qt.ShortcutFocusReason)
                                    focusReturnTarget = null
                                }
                                Shortcut {
                                    sequence: "Esc"
                                    enabled: closeDetailsButton.visible && closeDetailsButton.enabled
                                    onActivated: closeDetailsButton.clicked()
                                }
                            }
                        }

                        GridLayout {
                            visible: gridLayoutTrace.inspectedIndex < 0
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

                        BusyIndicator {
                            Layout.alignment: Qt.AlignHCenter
                            Layout.minimumWidth: implicitWidth
                            Layout.minimumHeight: implicitHeight
                            running: controller.isAddingStartingPointInProgress
                            visible: running
                            Accessible.name: qsTr("Identifying starting points\u2026")
                        }

                        RowLayout {
                            visible: controller.isAddingStartingPointEnabled && !controller.isAddingStartingPointInProgress
                            Layout.fillWidth: true

                            Label {
                                visible: controller.startingPointWarning.length > 0
                                text: "\u26a0\ufe0e"
                                font.pixelSize: 24
                                Accessible.ignored: true
                            }

                            Label {
                                Layout.fillWidth: true
                                wrapMode: Text.Wrap
                                  text: controller.startingPointWarning || qsTr("Select a starting point on the map.")
                            }
                        }

                        Repeater {
                            id: startPointList
                            model: controller.startingPoints
                            onItemRemoved: index => {
                                if (gridLayoutTrace.inspectedIndex === index)
                                    gridLayoutTrace.inspectedIndex = -1
                                else if (gridLayoutTrace.inspectedIndex > index)
                                    --gridLayoutTrace.inspectedIndex
                            }
                            delegate: StartingPointPane {
                                id: pointPane
                                enabled: !controller.isAddingStartingPointEnabled
                                detailsPopup: assetPopup
                                readonly property bool inspecting: gridLayoutTrace.inspectedIndex === index
                                bottomPadding: inspecting ? 0 : padding
                                visible: gridLayoutTrace.inspectedIndex < 0 || inspecting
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
                                        PointActionButton {
                                            visible: !pointPane.inspecting
                                            icon.source: "qrc:/Esri/ArcGISRuntime/Toolkit/zoom-to-object.svg"
                                            Accessible.name: qsTr("Zoom to starting point")
                                            onClicked: controller.zoomToStartingPoint(index)
                                        }
                                        PointActionButton {
                                            id: detailsButton
                                            visible: !pointPane.inspecting
                                            icon.source: "qrc:/Esri/ArcGISRuntime/Toolkit/information.svg"
                                            Accessible.name: qsTr("View asset details")
                                            enabled: !!assetPopup
                                            onClicked: {
                                                closeDetailsButton.focusReturnTarget = visualFocus ? detailsButton : null
                                                gridLayoutTrace.listPosition = traceScroll.contentItem.contentY
                                                gridLayoutTrace.inspectedIndex = index
                                                if (closeDetailsButton.focusReturnTarget)
                                                    closeDetailsButton.forceActiveFocus(Qt.TabFocusReason)
                                            }
                                        }
                                        PointActionButton {
                                            visible: !pointPane.inspecting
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

                PopupView {
                    visible: gridLayoutTrace.inspectedIndex >= 0
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    Layout.fillHeight: true
                    Layout.minimumHeight: 0
                    Layout.preferredHeight: 0
                    popup: visible ? (startPointList.itemAt(gridLayoutTrace.inspectedIndex) as StartingPointPane)?.detailsPopup ?? null : null
                    closeCallback: null
                }
            }

            ColumnLayout {
                id: gridLayoutTraceResults
                spacing: 5
                width: root.width

                ProgressBar {
                    Layout.fillWidth: true
                    visible: controller.isTraceInProgress
                    indeterminate: visible
                    Accessible.name: traceStatus.text
                }

                Label {
                    id: traceStatus
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: controller.isTraceInProgress
                    text: qsTr("Running trace\u2026")
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    wrapMode: Text.Wrap
                }

                ListView {
                    id: functionResultsList
                    visible: !controller.isTraceInProgress
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    ScrollBar.vertical: ScrollBar { id: resultsBar }
                    readonly property real rowWidth: Math.max(0, width - resultsBar.width - 8)
                    onVisibleChanged: if (visible) positionViewAtBeginning()
                    model: controller.functionResults

                    component ResultHeading: AbstractButton {
                        id: heading
                        Layout.fillWidth: true
                        Layout.topMargin: 4
                        implicitHeight: Math.max(40, implicitContentHeight + 12)
                        checkable: true
                        checked: true
                        Accessible.description: checked ? qsTr("Expanded") : qsTr("Collapsed")

                        Connections {
                            target: controller
                            function onIsTraceInProgressChanged() {
                                if (controller.isTraceInProgress)
                                    heading.checked = true
                            }
                        }

                        contentItem: RowLayout {
                            spacing: 8
                            Label {
                                Layout.fillWidth: true
                                font.bold: true
                                text: heading.text
                                wrapMode: Text.Wrap
                            }
                            Label {
                                Accessible.ignored: true
                                font.pixelSize: Math.round(heading.font.pixelSize * 1.25)
                                text: heading.checked ? "\u25be" : "\u25b8"
                            }
                        }

                        background: Rectangle {
                            color: heading.down ? heading.palette.midlight : "transparent"
                            border.width: heading.visualFocus ? 2 : 0
                            border.color: heading.palette.highlight
                            Rectangle {
                                width: parent.width
                                height: 1
                                color: heading.palette.mid
                            }
                        }
                    }

                    header: ColumnLayout {
                        readonly property bool functionsExpanded: functionHeading.checked
                        width: functionResultsList.rowWidth
                        spacing: 8
                        onHeightChanged: if (visible && !functionResultsList.moving && elementHeading.checked && geometryHeading.checked) Qt.callLater(functionResultsList.positionViewAtBeginning)

                        Label {
                            Layout.fillWidth: true
                            Layout.topMargin: 12 - root.spacing
                            font.bold: true
                            wrapMode: Text.Wrap
                            text: {
                                if (!controller.isResetResultsEnabled)
                                    return qsTr("No trace has been run.")
                                if (controller.traceError.length > 0)
                                    return controller.traceElementCount > 0 ? qsTr("Could not load features") : qsTr("Trace failed")
                                if (controller.traceElementCount > 0 || controller.hasTraceGeometry || functionResultsList.count > 0)
                                    return qsTr("Trace completed")
                                return qsTr("No results found.")
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            visible: controller.traceError.length > 0 || controller.traceWarnings.length > 0
                            spacing: 8

                            Label {
                                Layout.fillWidth: true
                                visible: text.length > 0
                                text: controller.traceError
                                textFormat: Text.PlainText
                                wrapMode: Text.Wrap
                            }

                            ResultHeading {
                                id: warningHeading
                                visible: controller.traceWarnings.length > 0
                                text: qsTr("Warnings (%L1)").arg(controller.traceWarnings.length)
                            }

                            Repeater {
                                model: controller.traceWarnings

                                delegate: Label {
                                    required property string modelData
                                    Layout.fillWidth: true
                                    visible: warningHeading.checked
                                    text: modelData
                                    textFormat: Text.PlainText
                                    wrapMode: Text.Wrap
                                }
                            }
                        }

                        ResultHeading {
                            id: elementHeading
                            visible: controller.traceElementCount > 0
                            text: qsTr("Element results (%L1)").arg(controller.traceElementCount)
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            visible: elementHeading.visible && elementHeading.checked
                            spacing: 8

                            Repeater {
                                model: controller.traceElementGroups

                                delegate: RowLayout {
                                    id: groupRow
                                    required property var modelData
                                    Layout.fillWidth: true
                                    spacing: 12

                                    Label {
                                        Layout.fillWidth: true
                                        text: groupRow.modelData.name
                                        textFormat: Text.PlainText
                                        wrapMode: Text.Wrap
                                    }

                                    Label {
                                        Layout.alignment: Qt.AlignTop | Qt.AlignRight
                                        text: Number(groupRow.modelData.count).toLocaleString(Qt.locale(), "f", 0)
                                    }
                                }
                            }
                        }

                        ResultHeading {
                            id: geometryHeading
                            visible: controller.hasTraceGeometry
                            text: qsTr("Geometry results")
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            visible: geometryHeading.visible && geometryHeading.checked
                            spacing: 8

                            Repeater {
                                model: controller.traceGeometries

                                delegate: RowLayout {
                                    id: geometryRow
                                    required property var modelData
                                    Layout.fillWidth: true
                                    spacing: 12

                                    Image {
                                        Layout.preferredWidth: 32
                                        Layout.preferredHeight: 32
                                        source: geometryRow.modelData.swatch
                                        fillMode: Image.PreserveAspectFit
                                        mipmap: true
                                        Accessible.ignored: true
                                    }

                                    Label {
                                        Layout.fillWidth: true
                                        text: geometryRow.modelData.name
                                        textFormat: Text.PlainText
                                        wrapMode: Text.Wrap
                                    }
                                }
                            }
                        }

                        ResultHeading {
                            id: functionHeading
                            visible: functionResultsList.count > 0
                            text: qsTr("Function results")
                        }
                    }
                    delegate: RowLayout {
                        id: functionRow
                        required property string name
                        required property var value
                        width: functionResultsList.rowWidth
                        readonly property bool expanded: functionResultsList.headerItem?.functionsExpanded ?? true
                        visible: expanded
                        height: expanded ? implicitHeight : 0
                        spacing: 12

                        Label {
                            Layout.fillWidth: true
                            Layout.alignment: Qt.AlignTop
                            topPadding: 6
                            bottomPadding: 6
                            text: functionRow.name
                            textFormat: Text.PlainText
                            wrapMode: Text.Wrap
                        }

                        Label {
                            Layout.maximumWidth: functionRow.width * 0.45
                            Layout.alignment: Qt.AlignTop | Qt.AlignRight
                            topPadding: 6
                            bottomPadding: 6
                            text: functionRow.value
                            textFormat: Text.PlainText
                            horizontalAlignment: Text.AlignRight
                            wrapMode: Text.Wrap
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    visible: !controller.isTraceInProgress && controller.isResetResultsEnabled
                    uniformCellSizes: true
                    spacing: 8

                    Button {
                        id: zoomResults
                        Layout.fillWidth: true
                        text: qsTr("Zoom to results")
                        enabled: controller.hasTraceExtent
                        onClicked: controller.zoomToResults()
                    }

                    Button {
                        id: clearTraceResults
                        Layout.fillWidth: true
                        text: qsTr("Clear results")
                        onClicked: {
                            bar.currentIndex = 0
                            controller.resetTraceResults()
                        }
                    }
                }
            }
        }

        ColumnLayout {
            visible: bar.currentIndex === 0
            Layout.fillWidth: true

            Frame {
                id: startingPointWarning
                readonly property color warningAccent: controller.isInsufficientStartingPoints ? "gold" : palette.highlight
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
                        text: controller.isInsufficientStartingPoints ? "\u26a0\ufe0e" : "\u24d8"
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
                enabled: !controller.isInsufficientStartingPoints && !controller.isTraceInProgress && !controller.isAddingStartingPointEnabled
            }
        }
    }
}
