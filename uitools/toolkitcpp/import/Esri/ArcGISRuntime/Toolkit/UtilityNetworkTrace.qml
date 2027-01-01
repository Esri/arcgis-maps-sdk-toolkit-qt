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

 The new trace tab lists starting points and barriers separately. Each barrier can be used as a filter barrier.

 The results tab shows trace status, warnings, element counts by asset group, and function results.
 Trace features and geometries are displayed on the map.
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
    property var controller: UtilityNetworkTraceController { id: traceController }

    readonly property bool selectingLocation: controller.isAddingStartingPointEnabled || controller.isAddingBarrierEnabled

    /*!
        \qmlproperty Symbol UtilityNetworkTrace::barrierSymbol
        The symbol for existing and new barriers. Set to null to restore the default red X.
    */
    property alias barrierSymbol: traceController.barrierSymbol

    /*!
        \qmlmethod void UtilityNetworkTrace::addBarrier(var feature, var mapPoint, bool useAsFilterBarrier)
        Adds a barrier for \a feature at the optional \a mapPoint. Set \a useAsFilterBarrier
        to true to apply it during the second trace pass. Duplicate barriers are ignored.
    */
    function addBarrier(feature, mapPoint, useAsFilterBarrier = false) {
        if (mapPoint !== undefined && mapPoint !== null) {
            controller.addBarrier(feature, mapPoint, useAsFilterBarrier)
            return
        }

        const row = barrierSection.locations.count
        controller.addBarrier(feature)
        if (useAsFilterBarrier && barrierSection.locations.count > row)
            barrierSection.locations.itemAt(row).markAsFilterBarrier()
    }

    /*!
       \qmlproperty GeoView geoView
       \brief The \c GeoView for this tool. Currently, it can be a \c Map; but could be extended to use a \c Scene as well.
     */
    property var geoView;

    /*!
        \qmlmethod void UtilityNetworkTrace::loadAsync(var visibleTraceNames)
        Reloads the selected network's available trace configurations, matching
        \a visibleTraceNames by name, ignoring case. Pass null or an empty list
        to show all available configurations. Web maps retain their configured subset.

        Listen to \l traceConfigurationsLoaded for completion or errors.
    */
    function loadAsync(visibleTraceNames) {
        controller.loadAsync(visibleTraceNames ?? [])
    }

    /*!
        \qmlsignal UtilityNetworkTrace::traceConfigurationsLoaded(string errorMessage)
        Emitted when automatic or explicit loading finishes. The \a errorMessage
        is empty on success, including when no names match. A new load cancels
        any pending load and reports its cancellation through this signal.
    */
    signal traceConfigurationsLoaded(string errorMessage)

    /*!
         \qmlproperty bool autoZoomToTraceResults
         \brief Whether the map automatically zooms to spatial trace results. Defaults to \c true.
     */
    property bool autoZoomToTraceResults: true

    Connections {
        target: controller
        function onTraceConfigurationsLoaded(errorMessage) {
            utilityNetworkTrace.traceConfigurationsLoaded(errorMessage)
        }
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

    component StatusIcon: Rectangle {
        id: statusIcon
        property bool warning: true
        required property int iconSize
        implicitWidth: iconSize
        implicitHeight: iconSize
        layer.enabled: true
        layer.effect: MultiEffect {
            maskEnabled: true
            maskSource: Image {
                source: statusIcon.warning ? "qrc:/Esri/ArcGISRuntime/Toolkit/warning.svg"
                                           : "qrc:/Esri/ArcGISRuntime/Toolkit/information.svg"
                sourceSize: Qt.size(statusIcon.iconSize, statusIcon.iconSize)
            }
        }
        Accessible.ignored: true
    }

    component LocationPane: Pane {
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
            enabled: !controller.isTraceInProgress && !utilityNetworkTrace.selectingLocation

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
                        property Repeater inspectedList: null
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
                            model: controller.traceConfigurationNames
                            Layout.fillWidth: true
                            onCurrentIndexChanged: {
                                controller.setSelectedTraceConfigurationNameByIndex(currentIndex);
                            }
                        }

                        LocationSection { barriers: false }
                        LocationSection { id: barrierSection; barriers: true }

                        component LocationSection: ColumnLayout {
                            id: section
                            required property bool barriers
                            property alias locations: locationList
                            readonly property bool adding: barriers ? controller.isAddingBarrierEnabled : controller.isAddingStartingPointEnabled
                            readonly property bool identifying: barriers ? controller.isAddingBarrierInProgress : controller.isAddingStartingPointInProgress
                            readonly property string warning: barriers ? controller.barrierWarning : controller.startingPointWarning
                            Layout.fillWidth: true
                            Layout.minimumWidth: 0
                            visible: gridLayoutTrace.inspectedIndex < 0 || gridLayoutTrace.inspectedList === locationList
                            enabled: !utilityNetworkTrace.selectingLocation || adding

                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    Layout.fillWidth: true
                                    wrapMode: Text.Wrap
                                    text: gridLayoutTrace.inspectedIndex >= 0 ? qsTr("Asset Details") : section.barriers ? qsTr("Barriers") : qsTr("Starting Points")
                                }
                                RowLayout {
                                    visible: gridLayoutTrace.inspectedIndex >= 0 && locationList.count > 1
                                    PointActionButton {
                                        icon.source: "qrc:/Esri/ArcGISRuntime/Toolkit/chevron-left.svg"
                                        Accessible.name: qsTr("Previous asset")
                                        onClicked: gridLayoutTrace.inspectedIndex = (gridLayoutTrace.inspectedIndex + locationList.count - 1) % locationList.count
                                    }
                                    Label {
                                        text: qsTr("%1/%2").arg(gridLayoutTrace.inspectedIndex + 1).arg(locationList.count)
                                        Accessible.name: (section.barriers ? qsTr("Barrier %1 of %2") : qsTr("Starting point %1 of %2")).arg(gridLayoutTrace.inspectedIndex + 1).arg(locationList.count)
                                    }
                                    PointActionButton {
                                        icon.source: "qrc:/Esri/ArcGISRuntime/Toolkit/chevron-left.svg"
                                        contentItem.rotation: 180
                                        Accessible.name: qsTr("Next asset")
                                        onClicked: gridLayoutTrace.inspectedIndex = (gridLayoutTrace.inspectedIndex + 1) % locationList.count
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
                                columns: removeAllButton.visible && width >= 2 * Math.ceil(Math.max(removeAllButton.implicitWidth, addLocationButton.implicitWidth)) + columnSpacing ? 2 : 1

                                TraceIconButton {
                                    id: removeAllButton
                                    icon.source: "qrc:/Esri/ArcGISRuntime/Toolkit/trash.svg"
                                    text: qsTr("Remove All")
                                    flat: true
                                    Layout.fillWidth: true
                                    Accessible.name: section.barriers ? qsTr("Remove All Barriers") : qsTr("Remove All Starting Points")
                                    onClicked: section.barriers ? controller.removeAllBarriers() : controller.removeAllStartingPoints()
                                    visible: locationList.count > 0 && !section.adding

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
                                    id: addLocationButton
                                    highlighted: true
                                    icon.color: this.textColor ?? palette.highlightedText
                                    icon.source: section.adding ? "" : "qrc:/Esri/ArcGISRuntime/Toolkit/plus-circle.svg"
                                    text: section.adding ? qsTr("Cancel") : section.barriers ? qsTr("Add Barrier") : qsTr("Add Starting Point")
                                    Layout.fillWidth: true
                                    onClicked: {
                                        if (section.barriers)
                                            controller.isAddingBarrierEnabled = !section.adding
                                        else
                                            controller.isAddingStartingPointEnabled = !section.adding
                                    }
                                }
                            }

                            BusyIndicator {
                                Layout.alignment: Qt.AlignHCenter
                                Layout.minimumWidth: implicitWidth
                                Layout.minimumHeight: implicitHeight
                                running: section.identifying
                                visible: running
                                Accessible.name: section.barriers ? qsTr("Identifying barriers\u2026") : qsTr("Identifying starting points\u2026")
                            }

                            RowLayout {
                                visible: section.adding && !section.identifying
                                Layout.fillWidth: true

                                StatusIcon {
                                    visible: section.warning.length > 0
                                    iconSize: 24
                                    color: selectionMessage.color
                                }

                                Label {
                                    id: selectionMessage
                                    Layout.fillWidth: true
                                    wrapMode: Text.Wrap
                                    text: section.warning || (section.barriers ? qsTr("Select a barrier on the map.") : qsTr("Select a starting point on the map."))
                                }
                            }

                            Repeater {
                                id: locationList
                                model: section.barriers ? controller.barriers : controller.startingPoints
                                onItemRemoved: index => {
                                    if (gridLayoutTrace.inspectedList !== locationList)
                                        return
                                    if (gridLayoutTrace.inspectedIndex === index)
                                        gridLayoutTrace.inspectedIndex = -1
                                    else if (gridLayoutTrace.inspectedIndex > index)
                                        --gridLayoutTrace.inspectedIndex
                                }
                                delegate: LocationPane {
                                    id: pointPane
                                    function markAsFilterBarrier() {
                                        model.useAsFilterBarrier = true
                                    }
                                    enabled: !section.adding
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
                                                Accessible.name: section.barriers ? qsTr("Zoom to barrier") : qsTr("Zoom to starting point")
                                                onClicked: section.barriers ? controller.zoomToBarrier(index) : controller.zoomToStartingPoint(index)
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
                                                    gridLayoutTrace.inspectedList = locationList
                                                    gridLayoutTrace.inspectedIndex = index
                                                    if (closeDetailsButton.focusReturnTarget)
                                                        closeDetailsButton.forceActiveFocus(Qt.TabFocusReason)
                                                }
                                            }
                                            PointActionButton {
                                                visible: !pointPane.inspecting
                                                icon.source: "qrc:/Esri/ArcGISRuntime/Toolkit/trash.svg"
                                                Accessible.name: section.barriers ? qsTr("Remove barrier") : qsTr("Remove starting point")
                                                onClicked: section.barriers ? controller.removeBarrier(index) : controller.removeStartingPoint(index)
                                            }
                                        }
                                        RowLayout {
                                            spacing: 4
                                            Layout.fillWidth: true
                                            visible: hasMultipleTerminals || hasFractionAlongEdge

                                            ComboBox {
                                                Layout.fillWidth: true
                                                padding: 0
                                                visible: hasMultipleTerminals
                                                model: multipleTerminalNames
                                                currentIndex: selectedTerminalIndex
                                                onActivated: index => selectedTerminalIndex = index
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
                                                onMoved: fractionAlongEdge = value
                                            }
                                            Label {
                                                text: slider.value.toFixed(2)
                                                visible: hasFractionAlongEdge
                                            }
                                        }
                                        CheckBox {
                                            Layout.fillWidth: true
                                            visible: section.barriers
                                            text: qsTr("Use as filter barrier")
                                            checked: section.barriers && model.useAsFilterBarrier
                                            onToggled: model.useAsFilterBarrier = checked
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
                    popup: visible ? (gridLayoutTrace.inspectedList?.itemAt(gridLayoutTrace.inspectedIndex) as LocationPane)?.detailsPopup ?? null : null
                    closeCallback: null
                }
            }

            ColumnLayout {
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
                        onHeightChanged: if (visible && !functionResultsList.moving && elementHeading.checked) Qt.callLater(functionResultsList.positionViewAtBeginning)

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
                        Layout.fillWidth: true
                        text: qsTr("Zoom to results")
                        enabled: controller.hasTraceExtent
                        onClicked: controller.zoomToResults()
                    }

                    Button {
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

                    StatusIcon {
                        warning: controller.isInsufficientStartingPoints
                        iconSize: 32
                        color: startingPointWarning.warningAccent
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
                    controller.runTrace()
                }
                enabled: controller.traceConfigurationNames.length > 0 && !controller.isInsufficientStartingPoints
                         && !controller.isTraceInProgress && !utilityNetworkTrace.selectingLocation
            }
        }
    }
}
