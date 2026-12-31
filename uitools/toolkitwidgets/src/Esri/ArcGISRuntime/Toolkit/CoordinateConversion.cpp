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
#include "CoordinateConversion.h"

#include "ui_CoordinateConversion.h"

// Toolkit headers
#include "Internal/CoordinateEditDelegate.h"
#include "Internal/Flash.h"

// Toolkit Controller headers
#include "ApplyToGeoView.h"
#include "CoordinateConversionController.h"
#include "CoordinateConversionResult.h"
#include "GenericListModel.h"
#include "GenericTableProxyModel.h"

// ArcGISRuntime headers
#include <Graphic.h>
#include <GraphicListModel.h>
#include <GraphicsOverlay.h>
#include <GraphicsOverlayListModel.h>
#include <LocalSceneViewWidget.h>
#include <MapGraphicsView.h>
#include <NativeWidget.h>
#include <SceneGraphicsView.h>
#include <SimpleMarkerSymbol.h>
#include <SymbolTypes.h>

// Qt headers
#include <QAbstractButton>
#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QEvent>
#include <QGraphicsView>
#include <QIcon>
#include <QItemDelegate>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPainter>
#include <QVariantAnimation>
#include <QVBoxLayout>

// std headers
#include <cmath>

namespace Esri::ArcGISRuntime::Toolkit
{
  static constexpr int FLASH_RADIUS = 8;
  static constexpr int FLASH_DURATION_MS = 750;

  /*!
    \class Esri::ArcGISRuntime::Toolkit::CoordinateConversion
    \inmodule Esri.ArcGISRuntime.Toolkit
    \ingroup ArcGISQtToolkitUiCppWidgetsViews
    \brief The user interface for the coordinate conversion tool.
    This tool allows a user to select a point on the map or to enter a point by
    text entry.
    The point may be highlighted by zooming into that point, or by highlighting
    the point on the \c GeoView.
    A list of different coordinate formats represnenting the same point are
    available to the user.
   */

  /*!
    \brief Constructor.
    \list
      \li \a parent Parent widget.
    \endlist
   */
  CoordinateConversion::CoordinateConversion(QWidget* parent) :
    QFrame(parent),
    m_controller(new CoordinateConversionController(this)),
    m_flash(nullptr),
    m_ui(new Ui::CoordinateConversion)
  {
    m_ui->setupUi(this);
    updateIcons();

    auto* coordinateEditDelegate = new CoordinateEditDelegate(m_ui->resultsView);
    coordinateEditDelegate->setController(m_controller);
    m_ui->resultsView->setItemDelegate(coordinateEditDelegate);

    auto* tableModel = new GenericTableProxyModel(this);
    tableModel->setSourceModel(m_controller->conversionResults());
    m_ui->resultsView->setModel(tableModel);
    m_ui->resultsView->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    m_ui->resultsView->hideColumn(2);

    m_ui->resultsView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_ui->resultsView, &QTableView::customContextMenuRequested, this, &CoordinateConversion::addContextMenu);

    connect(m_ui->addConversion, &QPushButton::clicked, this, [this]()
    {
      auto* formats = m_controller->coordinateFormats();
      if (formats->rowCount() == 0)
      {
        return;
      }

      auto* dialog = new QDialog(this);
      dialog->setAttribute(Qt::WA_DeleteOnClose);
      dialog->setWindowTitle(tr("Add conversion"));
      auto* layout = new QVBoxLayout(dialog);
      auto* label = new QLabel(tr("Coordinate &format:"), dialog);
      auto* formatList = new QListWidget(dialog);
      for (int index = 0; index < formats->rowCount(); ++index)
      {
        auto* format = formats->element<CoordinateConversionOption>(formats->index(index));
        if (format)
        {
          formatList->addItem(format->name());
        }
      }
      formatList->setCurrentRow(0);
      label->setBuddy(formatList);
      layout->addWidget(label);
      layout->addWidget(formatList);
      auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, dialog);
      buttons->button(QDialogButtonBox::Ok)->setText(tr("Add"));
      layout->addWidget(buttons);
      connect(buttons, &QDialogButtonBox::accepted, dialog, &QDialog::accept);
      connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
      connect(dialog, &QDialog::accepted, this, [this, formatList]()
      {
        if (auto* option = m_controller->getOption(formatList->currentRow()))
        {
          m_controller->addNewCoordinateResultForOption(option);
        }
      });
      dialog->adjustSize();
      dialog->open();
    });

    connect(m_ui->captureMode, &QCheckBox::toggled, m_controller, &CoordinateConversionController::setInPickingMode);

    connect(m_ui->zoomTo, &QPushButton::clicked, m_controller, &CoordinateConversionController::zoomToCurrentPoint);

    connect(m_ui->flash, &QPushButton::clicked, this, &CoordinateConversion::flash);

    connect(m_controller, &CoordinateConversionController::geoViewChanged, this, &CoordinateConversion::clearFlash);
  }

  /*!
    \brief Destructor.
   */
  CoordinateConversion::~CoordinateConversion()
  {
    clearFlash();
    delete m_ui;
  }

  void CoordinateConversion::changeEvent(QEvent* event)
  {
    QFrame::changeEvent(event);
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::ApplicationPaletteChange ||
        event->type() == QEvent::DevicePixelRatioChange)
    {
      updateIcons();
    }
  }

  void CoordinateConversion::updateIcons()
  {
    const auto setIcon = [](QAbstractButton* button, const QString& resource)
    {
      const QIcon source(resource);
      QIcon icon;
      for (const QIcon::Mode mode : {QIcon::Normal, QIcon::Disabled})
      {
        QPixmap pixmap = source.pixmap(button->iconSize(), button->devicePixelRatioF());
        QPainter painter(&pixmap);
        painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
        painter.fillRect(pixmap.rect(),
                         button->palette().color(mode == QIcon::Disabled ? QPalette::Disabled : QPalette::Active, QPalette::ButtonText));
        painter.end();
        icon.addPixmap(pixmap, mode);
      }
      button->setIcon(icon);
    };
    setIcon(m_ui->zoomTo, QStringLiteral(":/Esri/ArcGISRuntime/Toolkit/layer-zoom-to.svg"));
    setIcon(m_ui->flash, QStringLiteral(":/Esri/ArcGISRuntime/Toolkit/flash.svg"));
    setIcon(m_ui->captureMode, QStringLiteral(":/Esri/ArcGISRuntime/Toolkit/cursor-click.svg"));
  }

  /*!
    \brief Set the \c GeoView.
    \list
      \li \a mapView Sets the GeoView to a \c MapView.
    \endlist
   */
  void CoordinateConversion::setMapView(MapGraphicsView* mapView)
  {
    m_controller->setGeoView(mapView);
  }

  /*!
    \brief Set the \c GeoView.
    \list
      \li \a sceneView Sets the \c GeoView to a \c SceneView.
    \endlist
   */
  void CoordinateConversion::setSceneView(SceneGraphicsView* sceneView)
  {
    m_controller->setGeoView(sceneView);
  }

  /*!
    \brief Set the \c GeoView.
    \list
      \li \a localSceneView Sets the \c GeoView to a \c LocalSceneView.
    \endlist
   */
  void CoordinateConversion::setLocalSceneView(LocalSceneViewWidget* localSceneView)
  {
    m_controller->setGeoView(localSceneView);
  }

  /*!
    \brief Sets the view to \a geoViewWidget.
    \list
      \li \a geoViewWidget Sets the \c GeoView to a \c NativeWidget.
    \endlist

    Supported views are \c MapViewWidget, \c SceneViewWidget, and \c LocalSceneViewWidget.
   */
  void CoordinateConversion::setGeoViewWidget(NativeWidget* geoViewWidget)
  {
    m_controller->setGeoView(geoViewWidget);
  }

  /*!
    \internal
   */
  CoordinateConversionController* CoordinateConversion::controller() const
  {
    return m_controller;
  }

  void CoordinateConversion::populateConversionMenu(QMenu* menu)
  {
    auto* formats = m_controller->coordinateFormats();
    const int rowCount = formats->rowCount();
    for (int index = 0; index < rowCount; ++index)
    {
      auto* format = formats->element<CoordinateConversionOption>(formats->index(index));
      menu->addAction(format->name(), m_controller, [this, option = QPointer<CoordinateConversionOption>(format)]()
      {
        if (option)
        {
          m_controller->addNewCoordinateResultForOption(option.data());
        }
      });
    }
  }

  /*!
    \internal
    \brief Bring up the context menu at the given point.
    \list
      \li \a point Point to show menu
    \endlist
   */
  void CoordinateConversion::addContextMenu(const QPoint& point)
  {
    auto* menu = new QMenu(window());
    connect(menu, &QMenu::aboutToHide, menu, &QObject::deleteLater);
    auto* addMenu = menu->addMenu(tr("Add..."));
    populateConversionMenu(addMenu);

    // If the user clicked on an index, give them the option to delete it.
    auto index = m_ui->resultsView->indexAt(point);
    if (index.isValid())
    {
      auto* action = menu->addAction("Delete");
      connect(action, &QAction::triggered, menu, [this, index, menu]()
      {
        m_ui->resultsView->model()->removeRow(index.row());
        menu->deleteLater();
      });
    }

    // Show the menu.
    menu->popup(m_ui->resultsView->mapToGlobal(point));
  }

  /*!
    \internal
    \brief Flash the dot on the screen at current location.
   */
  void CoordinateConversion::flash()
  {
    clearFlash();

    auto* geoView = m_controller->geoView();
    auto* nativeView = qobject_cast<NativeWidget*>(geoView);
    QWidget* overlayHost = nativeView;
    if (auto* graphicsView = qobject_cast<QGraphicsView*>(geoView))
    {
      overlayHost = graphicsView->viewport();
    }
    if (!overlayHost || m_controller->currentPoint().isEmpty())
    {
      return;
    }

    const auto point = m_controller->screenCoordinate();
    if (!std::isfinite(point.x()) || !std::isfinite(point.y()) || point.x() < 0.0 || point.y() < 0.0 || point.x() >= overlayHost->width() ||
        point.y() >= overlayHost->height())
    {
      return;
    }

    // Draw in the native view rather than relying on child widget compositing.
    if (nativeView)
    {
      const auto flashInView = [this, nativeView](auto* view)
      {
        flashInGeoView(view->graphicsOverlays(), nativeView);
      };
      applyToGeoView(geoView, flashInView, flashInView);
      return;
    }
    m_flash = new Flash(overlayHost);
    m_flash->setRadius(FLASH_RADIUS);
    m_flash->setTargetColor(QApplication::palette().color(QPalette::Highlight));
    m_flash->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_flash->setFocusPolicy(Qt::NoFocus);
    m_flash->setGeometry(QRect((point - QPointF(FLASH_RADIUS, FLASH_RADIUS)).toPoint(), QSize(2 * FLASH_RADIUS, 2 * FLASH_RADIUS)));
    m_flash->setPoint(point - QPointF(m_flash->pos()));
    m_flash->show();
    m_flash->raise();
    m_flash->play(FLASH_DURATION_MS);
  }

  void CoordinateConversion::flashInGeoView(GraphicsOverlayListModel* overlays, NativeWidget* nativeView)
  {
    auto* overlay = new GraphicsOverlay(nativeView);
    auto* symbol =
      new SimpleMarkerSymbol(SimpleMarkerSymbolStyle::Circle, QApplication::palette().color(QPalette::Highlight), 2 * FLASH_RADIUS, overlay);
    auto* graphic = new Graphic(m_controller->currentPoint(), symbol, overlay);
    overlay->graphics()->append(graphic);
    overlay->setOpacity(0.0F);

    auto* animation = new QVariantAnimation(overlay);
    animation->setDuration(FLASH_DURATION_MS);
    animation->setStartValue(0.0);
    animation->setKeyValueAt(0.5, 1.0);
    animation->setEndValue(0.0);
    const auto updateOpacity = [overlay](const QVariant& value)
    {
      overlay->setOpacity(value.toFloat());
    };
    connect(animation, &QVariantAnimation::valueChanged, overlay, updateOpacity);
    // Queue cleanup so the animation is not destroyed while emitting finished().
    const auto removeFlash = [this]
    {
      clearFlash();
    };
    connect(animation, &QVariantAnimation::finished, overlay, removeFlash, Qt::QueuedConnection);

    m_flashOverlays = overlays;
    m_flashOverlay = overlay;
    overlays->append(overlay);
    animation->start();
  }

  void CoordinateConversion::clearFlash()
  {
    delete m_flash;

    QPointer<GraphicsOverlay> overlay;
    QPointer<GraphicsOverlayListModel> overlayList;
    m_flashOverlay.swap(overlay);
    m_flashOverlays.swap(overlayList);
    if (overlay && overlayList)
    {
      overlayList->removeOne(overlay);
    }
    delete overlay;
  }

} // namespace Esri::ArcGISRuntime::Toolkit
