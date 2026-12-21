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

#include "CoordinateConversionDemo.h"

// C++ API headers
#include "Error.h"
#include "GeoModel.h"
#include "Graphic.h"
#include "GraphicListModel.h"
#include "GraphicsOverlay.h"
#include "GraphicsOverlayListModel.h"
#include "LocalSceneViewWidget.h"
#include "Map.h"
#include "MapTypes.h"
#include "MapViewWidget.h"
#include "Point.h"
#include "Scene.h"
#include "SceneViewTypes.h"
#include "SceneViewWidget.h"
#include "SimpleMarkerSymbol.h"
#include "SymbolTypes.h"
#include "Viewpoint.h"

// Qt headers
#include <QCheckBox>
#include <QLabel>
#include <QPushButton>
#include <QSplitter>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QVariantAnimation>

// std headers
#include <type_traits>

// Other headers
#include "CoordinateConversionController.h"
#include "Esri/ArcGISRuntime/Toolkit/CoordinateConversion.h"
#include "GenericListModel.h"

using namespace Esri::ArcGISRuntime;

CoordinateConversionDemo::CoordinateConversionDemo(QWidget* parent) :
  QWidget(parent)
{
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);

  auto* views = new QTabWidget(this);
  views->setObjectName(QStringLiteral("coordinateConversionViews"));
  views->setAccessibleName(tr("View mode"));
  views->addTab(new QWidget(views), tr("Map"));
  views->addTab(new QWidget(views), tr("Global Scene"));
  views->addTab(new QWidget(views), tr("Local Scene"));
  layout->addWidget(views);

  // Defer native view creation until its tab is first selected.
  connect(views, &QTabWidget::currentChanged, this, [this, views](int index)
  {
    initializePage(views, index);
  });
  initializePage(views, 0);
}

void CoordinateConversionDemo::initializePage(QTabWidget* views, int index)
{
  QWidget* page = views->widget(index);
  if (!page || page->layout())
  {
    return;
  }

  if (index == 0)
  {
    auto* view = new MapViewWidget(page);
    view->setAccessibleName(tr("Coordinate conversion demo map"));
    auto* map = new Map(BasemapStyle::ArcGISCommunity, view);
    initializeView(view, map, page);
    view->setMap(map);
  }
  else if (index == 1)
  {
    auto* view = new SceneViewWidget(page);
    view->setAccessibleName(tr("Coordinate conversion demo global scene"));
    auto* scene = new Scene(SceneViewingMode::Global, BasemapStyle::ArcGISCommunity, view);
    initializeView(view, scene, page);
    view->setArcGISScene(scene);
  }
  else
  {
    auto* view = new LocalSceneViewWidget(page);
    view->setAccessibleName(tr("Coordinate conversion demo local scene"));
    auto* scene = new Scene(SceneViewingMode::Local, BasemapStyle::ArcGISCommunity, view);
    initializeView(view, scene, page);
    view->setArcGISScene(scene);
  }
}

template<typename View>
void CoordinateConversionDemo::initializeView(View* view, GeoModel* model, QWidget* page)
{
  view->setMinimumSize(320, 240);
  auto* pageLayout = new QVBoxLayout(page);

  auto* instruction = new QLabel(tr("With Capture enabled, click the map or scene to capture coordinates."), page);
  instruction->setObjectName(QStringLiteral("coordinateConversionInstruction"));
  instruction->setAlignment(Qt::AlignCenter);
  instruction->setWordWrap(true);
  pageLayout->addWidget(instruction);

  auto* splitter = new QSplitter(Qt::Horizontal, page);
  splitter->setChildrenCollapsible(false);

  auto* conversion = new Toolkit::CoordinateConversion(splitter);
  conversion->setObjectName(QStringLiteral("coordinateConversion"));
  conversion->setAccessibleName(tr("Coordinate conversion"));
  splitter->addWidget(view);
  conversion->setGeoViewWidget(view);

  setupPointFeedback(view, conversion, page);
  setupZoom(view, conversion, page);

  splitter->setStretchFactor(0, 0);
  splitter->setStretchFactor(1, 1);
  splitter->setSizes(QList<int>{320, 560});

  auto* status = new QLabel(tr("Loading basemap..."), page);
  status->setObjectName(QStringLiteral("coordinateConversionStatus"));
  status->setWordWrap(true);

  connect(model, &GeoModel::doneLoading, page, [status](const Error& error)
  {
    status->setText(error.isEmpty() ? QString{} : tr("Load error: %1").arg(error.message()));
    status->setVisible(!error.isEmpty());
  });

  pageLayout->addWidget(splitter, 1);
  pageLayout->addWidget(status);
}

template<typename View>
void CoordinateConversionDemo::setupPointFeedback(View* view, Toolkit::CoordinateConversion* conversion, QWidget* page)
{
  auto* controller = conversion->controller();

  // Render the flash in the native view instead of using a QWidget overlay.
  auto* flashOverlay = new GraphicsOverlay(view);
  auto* flashSymbol = new SimpleMarkerSymbol(SimpleMarkerSymbolStyle::Circle, conversion->palette().highlight().color(), 16, flashOverlay);
  auto* flashGraphic = new Graphic(flashOverlay);
  flashGraphic->setSymbol(flashSymbol);
  flashOverlay->graphics()->append(flashGraphic);
  flashOverlay->setVisible(false);
  view->graphicsOverlays()->append(flashOverlay);

  auto* selectionOverlay = new GraphicsOverlay(view);
  auto* selectionSymbol = new SimpleMarkerSymbol(SimpleMarkerSymbolStyle::X, Qt::red, 12, selectionOverlay);
  auto* selection = new Graphic(selectionOverlay);
  selection->setSymbol(selectionSymbol);
  selection->setVisible(false);
  selectionOverlay->graphics()->append(selection);
  view->graphicsOverlays()->append(selectionOverlay);

  auto* flashAnimation = new QVariantAnimation(page);
  constexpr int flashDurationMilliseconds = 750;
  flashAnimation->setDuration(flashDurationMilliseconds);
  flashAnimation->setStartValue(0.0);
  flashAnimation->setKeyValueAt(0.5, 1.0);
  flashAnimation->setEndValue(0.0);

  connect(flashAnimation, &QVariantAnimation::valueChanged, page, [flashOverlay](const QVariant& value)
  {
    flashOverlay->setOpacity(value.toFloat());
  });
  connect(flashAnimation, &QVariantAnimation::finished, page, [flashOverlay]()
  {
    flashOverlay->setVisible(false);
  });

  connect(controller, &Toolkit::CoordinateConversionController::currentPointChanged, page,
          [controller, selection, flashGraphic, flashOverlay, flashAnimation, initialized = false](const Point& point) mutable
  {
    flashAnimation->stop();
    flashOverlay->setVisible(false);
    selection->setGeometry(point);
    selection->setVisible(!point.isEmpty());
    flashGraphic->setGeometry(point);

    // Add each coordinate format once, after the first valid captured point.
    if (initialized || point.isEmpty())
    {
      return;
    }
    initialized = true;
    for (int index = 0; index < controller->coordinateFormats()->rowCount(); ++index)
    {
      controller->addNewCoordinateResultForOption(controller->getOption(index));
    }
  });

  if (auto* capture = conversion->findChild<QCheckBox*>(QStringLiteral("captureMode")))
  {
    capture->setChecked(true);
  }

  // Replace the toolkit flash connection so only the native overlay animates.
  if (auto* flash = conversion->findChild<QPushButton*>(QStringLiteral("flash")))
  {
    flash->setEnabled(false);
    disconnect(flash, &QPushButton::clicked, conversion, nullptr);
    connect(flash, &QPushButton::clicked, page, [controller, flashOverlay, flashAnimation]()
    {
      if (!controller->currentPoint().isEmpty())
      {
        flashAnimation->stop();
        flashOverlay->setOpacity(0);
        flashOverlay->setVisible(true);
        flashAnimation->start();
      }
    });
    connect(controller, &Toolkit::CoordinateConversionController::currentPointChanged, flash, [flash](const Point& point)
    {
      flash->setEnabled(!point.isEmpty());
    });
  }
}

template<typename View>
void CoordinateConversionDemo::setupZoom(View* view, Toolkit::CoordinateConversion* conversion, QWidget* page)
{
  auto* controller = conversion->controller();

  // Use a fixed map scale for point zoom; retain controller navigation for scenes.
  if (auto* zoom = conversion->findChild<QPushButton*>(QStringLiteral("zoomTo")))
  {
    zoom->setEnabled(false);
    disconnect(zoom, &QPushButton::clicked, controller, nullptr);
    connect(zoom, &QPushButton::clicked, page, [controller, view]()
    {
      if (controller->currentPoint().isEmpty())
      {
        return;
      }

      if constexpr (std::is_same_v<std::remove_pointer_t<decltype(view)>, MapViewWidget>)
      {
        constexpr double pointZoomScale = 10000.0;
        auto future = view->setViewpointAsync(Viewpoint(controller->currentPoint(), pointZoomScale), 1.0);
        Q_UNUSED(future)
      }
      else
      {
        controller->zoomToCurrentPoint();
      }
    });
    connect(controller, &Toolkit::CoordinateConversionController::currentPointChanged, zoom, [zoom](const Point& point)
    {
      zoom->setEnabled(!point.isEmpty());
    });
  }
}
