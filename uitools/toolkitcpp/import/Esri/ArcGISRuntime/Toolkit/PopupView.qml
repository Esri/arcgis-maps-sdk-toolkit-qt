/*******************************************************************************
 *  Copyright 2012-2020 Esri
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
import QtQuick.Dialogs
import QtQuick.Window
import QtQuick.Layouts


/*!
   \qmltype PopupView
   \ingroup ArcGISQtToolkit
   \ingroup ArcGISQtToolkitUiQmlViews
   \inqmlmodule Esri.ArcGISRuntime.Toolkit
   \since Esri.ArcGISRuntime 100.10
   \brief A view for displaying and editing information about a feature.

   A PopupView can be used to display information for any type that
   implements the PopupSource interface. For example, FeatureLayer
   implements PopupSource. This means that it has a PopupDefinition,
   which defines how the Popup should look for any features in that
   layer.
   An example workflow for displaying a PopupView for a feature in a
   FeatureLayer would be:
   \list
     \li Declare a PopupView and anchor it to a desired location.
     \li Perform an identify operation on a GeoView and select a
     Feature from the identify result.
     \li Create a Popup from the Feature.
     \li Optionally obtain the Popup's PopupDefinition and set the
     title, whether to show attachments, and so on.
     \li Assign the PopupView's \c popup property to the Popup
     created in the previous step.
   \endlist
   The PopupView is a QML Item that can be anchored, given to a dialog,
   or positioned using XY screen coordinates. Transform, Transition, and
   other QML animation types can be used to animate the showing and
   dismissal of the view.
   For more information, please see the Popup and PopupElement
   documentation.
   \note Each time a change is made to the Popup, PopupDefinition,
   or any of their properties, the Popup must be re-set to the PopupView.
   \image popupview.png popupview
   \snippet qml/demos/PopupViewDemoForm.qml Set up Popup View QML
 */
Page {
    id: popupView

    /*!
       \brief The Popup that controls the information being displayed in
       the view.

       \qmlproperty Popup popup
     */
    property var popup: null

    /*!
       \brief Boolean that controls if the PopupView will attempt to open URL's with an external browser.
       For more information see \l{https://doc.qt.io/qt-6/qml-qtqml-qt.html#openUrlExternally-method}{Qt.openUrlExternally}.

       Defaults to true.
       \qmlproperty bool openUrlsWithSystemDefaultApplication
     */
    property bool openUrlsWithSystemDefaultApplication: true

    /*!
       \brief Boolean that controls if the PopupView will attempt to open images with a full screen takeover.

       Defaults to true.
       \qmlproperty bool openImagesInApp
     */
    property bool openImagesInApp: true

    /*!
       \brief Boolean that controls if the PopupView will attempt to open attachments with an external viewer.
       For more information see \l{https://doc.qt.io/qt-6/qml-qtqml-qt.html#openUrlExternally-method}{Qt.openUrlExternally}.

       Defaults to true.
       \qmlproperty bool openAttachmentsWithSystemDefaultApplication
     */
    property bool openAttachmentsWithSystemDefaultApplication: true

    /*!
      \internal
    */
    property var controller: PopupViewController {}

    /*!
       \brief Callback function called when the close button is clicked. When
       this property is set to null the close button does not render. When
       the close button is clicked the function in this property is called.
       Defaults to setting visible to false.
     */
    property var closeCallback: function() {
        popupView.visible = false;
    }

    /*!
       \qmlsignal PopupView::attachmentDataFetched(var attachmentData, var name)
       \brief Signal emitted when a Popup Attachment is clicked to download the data.
       The \a attachmentData of the Popup Attachment is the raw QByteData of the attachment.
       The \a name of the Popup Attachment is the name of the attachment.
     */
    signal attachmentDataFetched(var attachmentData, var name)

    /*!
       \qmlsignal PopupView::clickedUrl(var url)
       \brief Signal emitted when a url or hyperlink is clicked.
       The \a url of the hyperlink from the Popup that was clicked on.
     */
    signal clickedUrl(var url)

    /*!
       \qmlsignal PopupView::imageClicked(var sourceUrl, var linkUrl)
       \brief Signal emitted when a Image Popup Media is clicked.
       The \a sourceUrl of the image that was clicked on. sourceUrl is the url of the image currently being displayed.
       The \a linkUrl of the image that was clicked on. linkUrl is used when the image is clicked on to load in a browser.
     */
    signal imageClicked(var sourceUrl, var linkUrl)

    MouseArea {
        anchors.fill: parent
        // stop wheel event from scrolling the map once we reach the end of the PopupView
        onWheel: (event) => {
                     event.accepted = true;
                 }
    }

    // Keeps the wheel from reaching the map under the view, also when the list cannot scroll further.
    wheelEnabled: true

    Binding {
        target: controller
        property: "popup"
        value: popupView.popup
    }

    Connections {
        target: controller

        function onAttachmentDataFetched(attachmentData, name) {
            attachmentDataFetched(attachmentData, name);
        }

        function onClickedUrl(url) {
            clickedUrl(url);
        }

        function onImageClicked(sourceUrl, linkUrl) {
            imageClicked(sourceUrl, linkUrl);
        }
    }

    // on certain Android devices the hyperlink color is not blue and makes it extremly difficult to see
    // we are searching the input string and modifying it to ensure the hyperlink color is visible
    function changeHyperlinkColor(html) {
        return html.replace(/<a /g, "<a style='color:#0070E0;' ");
    }

    implicitWidth: 300 + padding

    implicitHeight: 300 + padding

    property bool __assetDetails: false

    spacing: 5
    leftPadding: popupView.spacing
    rightPadding: popupView.spacing

    title: controller.title

    // Title Header
    header: Label {
        visible: !popupView.__assetDetails || popupView.title.trim().length > 0
        textFormat: Text.StyledText
        text: `<h2>${popupView.title}</h2>`
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        wrapMode: Text.Wrap
        font: popupView.font
        leftPadding: popupView.spacing
        rightPadding: popupView.spacing
    }

    contentItem: Loader {
        id: popupDisplayLoader
        sourceComponent: popupUsingPopupElements
    }

    Component {
        id: popupUsingPopupElements
        ListView {
            id: elementsView
            readonly property real elementWidth: width - (detailsBar.visible ? detailsBar.width : 0)

            ScrollBar.vertical: ScrollBar {
                id: detailsBar
                policy: popupView.__assetDetails && elementsView.contentHeight > elementsView.height ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
            }

            anchors.fill: parent
            model: controller.popupElementControllers
            spacing: 10
            clip: true
            focus: true

            delegate: Item {

                height: loader.item ? loader.item.height : null

                // Load the correct PopupElement based on the PopupElementType
                Component.onCompleted: {
                    switch (model.popupElementType) {
                    case QmlEnums.PopupElementTypeTextPopupElement:
                        loader.sourceComponent = textPopupElementView;
                        break;
                    case QmlEnums.PopupElementTypeFieldsPopupElement:
                        loader.sourceComponent = fieldsPopupElementView;
                        break;
                    case QmlEnums.PopupElementTypeMediaPopupElement:
                        loader.sourceComponent = mediaPopupElementView;
                        break;
                    case QmlEnums.PopupElementTypeAttachmentsPopupElement:
                        loader.sourceComponent = attachmentsPopupElementView;
                        break;
                    }
                }

                Loader {
                    id: loader
                }

                Component {
                    id: textPopupElementView
                    Column {
                        MenuSeparator {
                            width: elementsView.elementWidth
                            leftPadding: 10
                            rightPadding: 10
                        }
                        TextPopupElementView {
                            controller: listModelData
                            width: elementsView.elementWidth
                            height: children.height
                        }
                    }
                }

                Component {
                    id: mediaPopupElementView
                    MediaPopupElementView {
                        controller: listModelData
                        width: elementsView.elementWidth
                    }
                }

                Component {
                    id: attachmentsPopupElementView
                    AttachmentsPopupElementView {
                        controller: listModelData
                        width: elementsView.elementWidth
                    }
                }

                Component {
                    id: fieldsPopupElementView
                    Column {
                        MenuSeparator {
                            visible: !popupView.__assetDetails
                            width: elementsView.elementWidth
                            leftPadding: 10
                            rightPadding: 10
                        }

                        FieldsPopupElementView {
                            controller: listModelData
                            assetDetails: popupView.__assetDetails
                            width: elementsView.elementWidth
                        }
                    }
                }
            }
        }
    }

    // Footer: edit summary + close button
    footer: ColumnLayout {
        spacing: 0
        visible: popupView.closeCallback

        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: palette.mid
        }

        Label {
            text: controller.editSummary
            visible: text.length > 0
            font.pixelSize: 11
            font.italic: true
            wrapMode: Text.Wrap
            Layout.fillWidth: true
            Layout.topMargin: 8
            Layout.bottomMargin: popupView.closeCallback ? 0 : 8
            Layout.leftMargin: 16
            Layout.rightMargin: 16
        }

        Button {
            text: qsTr("Close")
            Layout.alignment: Qt.AlignHCenter | Qt.AlignVCenter
            Layout.topMargin: 4
            Layout.bottomMargin: 8
            onClicked: {
                if (popupView.closeCallback)
                    popupView.closeCallback()
            }
        }
    }
}
