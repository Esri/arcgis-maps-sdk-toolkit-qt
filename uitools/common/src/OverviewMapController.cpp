/*******************************************************************************
 *  Copyright 2012-2021 Esri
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
#ifndef QRT_DISABLE_DEPRECATED_WARNINGS
#define QRT_DISABLE_DEPRECATED_WARNINGS
#endif
#include "OverviewMapController.h"

#include "SingleShotConnection.h"

// ArcGISRuntime headers
#include <Error.h>
#include <Geometry.h>
#include <Graphic.h>
#include <GraphicListModel.h>
#include <GraphicsOverlay.h>
#include <GraphicsOverlayListModel.h>
#include <Map.h>
#include <MapTypes.h>
#include <MapViewTypes.h>
#include <Point.h>
#include <Polygon.h>
#include <Scene.h>
#include <SimpleFillSymbol.h>
#include <SimpleLineSymbol.h>
#include <SimpleMarkerSymbol.h>
#include <SymbolTypes.h>
#include <Viewpoint.h>

// Qt headers
#include <QKeyEvent>
#include <QtGlobal>
#ifdef WIDGETS_ARCGISRUNTIME_TOOLKIT
#include <QWidget>
#endif

namespace Esri::ArcGISRuntime::Toolkit
{

  /*!
    \internal
    This class is an internal implementation detail and is subject to change.
   */

  OverviewMapController::OverviewMapController(QObject* parent) :
    QObject(parent),
    m_reticle(new Graphic(this))
  {
    connect(&m_setViewpointWatcher, &QFutureWatcher<bool>::finished, this, [this]
    {
      m_isUpdatingGeoViewFromInset = false;
    });
    connect(&m_setViewpointInsetWatcher, &QFutureWatcher<bool>::finished, this, [this]
    {
      m_isUpdatingInsetFromGeoView = false;
    });

#ifndef WIDGETS_ARCGISRUNTIME_TOOLKIT
    initializeInsetView(new MapViewToolkit);
#endif
  }

  template<typename View>
  void OverviewMapController::initializeInsetView(View* view)
  {
    m_insetViewObject = view;
    m_insetView = view;
    m_insetView->setAttributionTextVisible(false);

    // Disable keyboard interactions, and mouse
    // interactions on devices. Keep track of mouse
    // touches.
    disableInteractions(view);

    // Add the Graphic to the insetView.
    auto* graphicsOverlay = new GraphicsOverlay(view);
    graphicsOverlay->graphics()->append(m_reticle);
    m_insetView->graphicsOverlays()->append(graphicsOverlay);

    // If the user navigates the inset, apply navigation changes
    // to the main GeoView if applicable.
    connect(view, &View::viewpointChanged, this, [this]
    {
      if (m_insetView->isNavigating() && !m_isUpdatingInsetFromGeoView)
      {
        if (auto* sceneView = qobject_cast<SceneViewToolkit*>(m_geoView))
        {
          applyInsetNavigationToSceneView(sceneView);
        }
        else if (auto* localSceneView = qobject_cast<LocalSceneViewToolkit*>(m_geoView))
        {
          applyInsetNavigationToLocalSceneView(localSceneView);
        }
        else if (auto* mapView = qobject_cast<MapViewToolkit*>(m_geoView))
        {
          applyInsetNavigationToMapView(mapView);
        }
#ifdef WIDGETS_ARCGISRUNTIME_TOOLKIT
        else if (auto* sceneWidget = qobject_cast<SceneWidgetToolkit*>(m_geoView))
        {
          applyInsetNavigationToSceneWidget(sceneWidget);
        }
        else if (auto* mapWidget = qobject_cast<MapWidgetToolkit*>(m_geoView))
        {
          applyInsetNavigationToMapWidget(mapWidget);
        }
#endif
      }
    });
    emit insetViewChanged();
  }

  OverviewMapController::~OverviewMapController()
  {
    if (m_insetViewObject)
    {
      m_insetViewObject->deleteLater();
    }
  }

  QObject* OverviewMapController::geoView() const
  {
    return m_geoView;
  }

  void OverviewMapController::setGeoView(QObject* geoView)
  {
    if (geoView == m_geoView)
    {
      return;
    }

#ifdef WIDGETS_ARCGISRUNTIME_TOOLKIT
    if (geoView)
    {
      const bool nativeView = qobject_cast<NativeWidget*>(geoView) != nullptr;
      if (m_insetViewObject && nativeView != (qobject_cast<NativeWidget*>(m_insetViewObject) != nullptr))
      {
        qWarning() << "OverviewMap cannot switch between legacy and native graphics backends.";
        return;
      }

      if (!m_insetView)
      {
        if (nativeView)
        {
          // MapViewWidget creates its native window in its constructor, before the layout can adopt it.
          initializeInsetView(new MapWidgetToolkit(qobject_cast<QWidget*>(parent())));
        }
        else
        {
          initializeInsetView(new MapViewToolkit);
        }
      }
    }
#endif

    resetNavigationSynchronization();

    if (m_geoView)
    {
      disconnect(m_geoView, nullptr, this, nullptr);
    }

    m_geoView = geoView;

    if (auto* sceneView = qobject_cast<SceneViewToolkit*>(m_geoView))
    {
      // set up the inset map once the scene is done loading
      connect(sceneView->arcGISScene(), &Scene::doneLoading, this, [this, sceneView](const Error& e)
      {
        if (!e.isEmpty())
        {
          qDebug() << "Error. Main scene did not load" << e.message() << e.additionalMessage();
          return;
        }

        setupInsetMapForScene(sceneView);
      });

      // double check if the map is already loaded, setup the inset map
      if (sceneView->arcGISScene()->loadStatus() == LoadStatus::Loaded)
      {
        setupInsetMapForScene(sceneView);
      }

      // If Symbol has not yet been set, we provide a default symbol appropriate for SceneViews.
      if (symbol() == nullptr)
      {
        setSymbol(new SimpleMarkerSymbol(SimpleMarkerSymbolStyle::Cross, Qt::GlobalColor::red, 16.0F, this));
      }
      // Connect to geoViews's viewpointChanged. Updates insetView when the SceneView-geoView viewpoint changes.
      QObject::connect(sceneView, &SceneViewToolkit::viewpointChanged, this, [this, sceneView]
      {
        const Viewpoint viewpoint = sceneView->currentViewpoint(ViewpointType::CenterAndScale);
        m_reticle->setGeometry(viewpoint.targetGeometry());
        if (sceneView->isNavigating() && !m_isUpdatingGeoViewFromInset)
        {
          applySceneNavigationToInset(sceneView);
        }
      });
      // Create single-shot connection to geoView's drawStatusChanged to ensure OverviewMap updates when the scene initially loads.
      singleShotConnection(sceneView, &SceneViewToolkit::drawStatusChanged, this, [this, sceneView](DrawStatus status)
      {
        if (status == DrawStatus::Completed)
        {
          applySceneNavigationToInset(sceneView);
        }
      });
    }
#ifdef WIDGETS_ARCGISRUNTIME_TOOLKIT
    else if (auto* sceneWidget = qobject_cast<SceneWidgetToolkit*>(m_geoView))
    {
      connect(sceneWidget->arcGISScene(), &Scene::doneLoading, this, [this, sceneWidget](const Error& e)
      {
        if (!e.isEmpty())
        {
          qDebug() << "Error. Main scene did not load" << e.message() << e.additionalMessage();
          return;
        }

        setupInsetMapForSceneWidget(sceneWidget);
      });

      if (sceneWidget->arcGISScene()->loadStatus() == LoadStatus::Loaded)
      {
        setupInsetMapForSceneWidget(sceneWidget);
      }

      if (symbol() == nullptr)
      {
        setSymbol(new SimpleMarkerSymbol(SimpleMarkerSymbolStyle::Cross, Qt::GlobalColor::red, 16.0F, this));
      }

      QObject::connect(sceneWidget, &SceneWidgetToolkit::viewpointChanged, this, [this, sceneWidget]
      {
        const Viewpoint viewpoint = sceneWidget->currentViewpoint(ViewpointType::CenterAndScale);
        m_reticle->setGeometry(viewpoint.targetGeometry());
        if (sceneWidget->isNavigating() && !m_isUpdatingGeoViewFromInset)
        {
          applySceneWidgetNavigationToInset(sceneWidget);
        }
      });
      singleShotConnection(sceneWidget, &SceneWidgetToolkit::drawStatusChanged, this, [this, sceneWidget](DrawStatus status)
      {
        if (status == DrawStatus::Completed)
        {
          applySceneWidgetNavigationToInset(sceneWidget);
        }
      });
    }
#endif
    else if (auto* localSceneView = qobject_cast<LocalSceneViewToolkit*>(m_geoView))
    {
      // set up the inset map once the scene is done loading
      connect(localSceneView->arcGISScene(), &Scene::doneLoading, this, [this, localSceneView](const Error& e)
      {
        if (!e.isEmpty())
        {
          qDebug() << "Error. Main scene did not load" << e.message() << e.additionalMessage();
          return;
        }

        setupInsetMapForLocalScene(localSceneView);
      });

      // double check if the map is already loaded, setup the inset map
      if (localSceneView->arcGISScene()->loadStatus() == LoadStatus::Loaded)
      {
        setupInsetMapForLocalScene(localSceneView);
      }

      // If Symbol has not yet been set, we provide a default symbol appropriate for LocalSceneViews.
      if (symbol() == nullptr)
      {
        setSymbol(new SimpleMarkerSymbol(SimpleMarkerSymbolStyle::Cross, Qt::GlobalColor::red, 16.0F, this));
      }
      // Connect to geoViews's viewpointChanged. Updates insetView when the SceneView-geoView viewpoint changes.
      QObject::connect(localSceneView, &LocalSceneViewToolkit::viewpointChanged, this, [this, localSceneView]
      {
        const Viewpoint viewpoint = localSceneView->currentViewpoint(ViewpointType::CenterAndScale);
        m_reticle->setGeometry(viewpoint.targetGeometry());
        if (localSceneView->isNavigating() && !m_isUpdatingGeoViewFromInset)
        {
          applyLocalSceneNavigationToInset(localSceneView);
        }
      });
      // Create single-shot connection to geoView's drawStatusChanged to ensure OverviewMap updates when the scene initially loads.
      singleShotConnection(localSceneView, &LocalSceneViewToolkit::drawStatusChanged, this, [this, localSceneView](DrawStatus status)
      {
        if (status == DrawStatus::Completed)
        {
          applyLocalSceneNavigationToInset(localSceneView);
        }
      });
    }
    else if (auto* mapView = qobject_cast<MapViewToolkit*>(m_geoView))
    {
      // set up the inset map once the map is done loading
      connect(mapView->map(), &Map::doneLoading, this, [this, mapView](const Error& e)
      {
        if (!e.isEmpty())
        {
          qDebug() << "Error. Main map did not load" << e.message() << e.additionalMessage();
          return;
        }

        setupInsetMapForMap(mapView);
      });

      // double check if the map is already loaded, setup the inset map
      if (mapView->map()->loadStatus() == LoadStatus::Loaded)
      {
        setupInsetMapForMap(mapView);
      }

      // If Symbol has not yet been set, we provide a default symbol appropriate for MapViews.
      if (symbol() == nullptr)
      {
        auto* symbol = new SimpleFillSymbol(this);
        symbol->setStyle(SimpleFillSymbolStyle::Null);
        symbol->setOutline(new SimpleLineSymbol(SimpleLineSymbolStyle::Solid, Qt::GlobalColor::red, 1.0F, symbol));
        setSymbol(symbol);
      }
      // Connect to geoView's viewpointChanged. Updates insetView when MapView-geoView viewpoint changes.
      QObject::connect(mapView, &MapViewToolkit::viewpointChanged, this, [this, mapView]
      {
        m_reticle->setGeometry(mapView->visibleArea());
        if (mapView->isNavigating() && !m_isUpdatingGeoViewFromInset)
        {
          applyMapNavigationToInset(mapView);
        }
      });
      // Create single-shot connection to geoView's drawStatusChanged to ensure OverviewMap updates when the map initially loads.
      singleShotConnection(mapView, &MapViewToolkit::drawStatusChanged, this, [this, mapView](DrawStatus status)
      {
        if (status == DrawStatus::Completed)
        {
          applyMapNavigationToInset(mapView);
        }
      });
    }
#ifdef WIDGETS_ARCGISRUNTIME_TOOLKIT
    else if (auto* mapWidget = qobject_cast<MapWidgetToolkit*>(m_geoView))
    {
      connect(mapWidget->map(), &Map::doneLoading, this, [this, mapWidget](const Error& e)
      {
        if (!e.isEmpty())
        {
          qDebug() << "Error. Main map did not load" << e.message() << e.additionalMessage();
          return;
        }

        setupInsetMapForMapWidget(mapWidget);
      });

      if (mapWidget->map()->loadStatus() == LoadStatus::Loaded)
      {
        setupInsetMapForMapWidget(mapWidget);
      }

      if (symbol() == nullptr)
      {
        auto* mapSymbol = new SimpleFillSymbol(this);
        mapSymbol->setStyle(SimpleFillSymbolStyle::Null);
        mapSymbol->setOutline(new SimpleLineSymbol(SimpleLineSymbolStyle::Solid, Qt::GlobalColor::red, 1.0F, mapSymbol));
        setSymbol(mapSymbol);
      }

      QObject::connect(mapWidget, &MapWidgetToolkit::viewpointChanged, this, [this, mapWidget]
      {
        m_reticle->setGeometry(mapWidget->visibleArea());
        if (mapWidget->isNavigating() && !m_isUpdatingGeoViewFromInset)
        {
          applyMapWidgetNavigationToInset(mapWidget);
        }
      });
      singleShotConnection(mapWidget, &MapWidgetToolkit::drawStatusChanged, this, [this, mapWidget](DrawStatus status)
      {
        if (status == DrawStatus::Completed)
        {
          applyMapWidgetNavigationToInset(mapWidget);
        }
      });
    }
#endif
    emit geoViewChanged();
  }

  OverviewMapInsetView* OverviewMapController::insetView() const
  {
    return m_insetViewObject;
  }

  Symbol* OverviewMapController::symbol() const
  {
    return m_reticle->symbol();
  }

  void OverviewMapController::setSymbol(Symbol* symbol)
  {
    if (m_reticle->symbol() == symbol)
    {
      return;
    }

    if (m_reticle->symbol() && m_reticle->symbol()->parent() == this)
    {
      // If we own the symbol, delete it.
      m_reticle->symbol()->deleteLater();
    }

    m_reticle->setSymbol(symbol);
    emit symbolChanged();
  }

  double OverviewMapController::scaleFactor() const
  {
    return m_scaleFactor;
  }

  void OverviewMapController::setScaleFactor(double scaleFactor)
  {
    if (qFuzzyIsNull(m_scaleFactor - scaleFactor))
    {
      return;
    }

    m_scaleFactor = scaleFactor;
    emit scaleFactorChanged();

    // Force a redraw of the inset geometry.
    if (auto* sceneView = qobject_cast<SceneViewToolkit*>(m_geoView))
    {
      emit sceneView->viewpointChanged();
    }
    else if (auto* localSceneView = qobject_cast<LocalSceneViewToolkit*>(m_geoView))
    {
      emit localSceneView->viewpointChanged();
    }
    else if (auto* mapView = qobject_cast<MapViewToolkit*>(m_geoView))
    {
      emit mapView->viewpointChanged();
    }
#ifdef WIDGETS_ARCGISRUNTIME_TOOLKIT
    else if (auto* sceneWidget = qobject_cast<SceneWidgetToolkit*>(m_geoView))
    {
      emit sceneWidget->viewpointChanged();
    }
    else if (auto* mapWidget = qobject_cast<MapWidgetToolkit*>(m_geoView))
    {
      emit mapWidget->viewpointChanged();
    }
#endif
  }

  void OverviewMapController::resetNavigationSynchronization()
  {
    m_isUpdatingGeoViewFromInset = false;
    m_isUpdatingInsetFromGeoView = false;
  }

  void OverviewMapController::startGeoViewNavigationUpdate(const QFuture<bool>& future)
  {
    m_isUpdatingGeoViewFromInset = true;
    m_setViewpointWatcher.setFuture(future);
  }

  void OverviewMapController::startInsetNavigationUpdate(const QFuture<bool>& future)
  {
    m_isUpdatingInsetFromGeoView = true;
    m_setViewpointInsetWatcher.setFuture(future);
  }

  void OverviewMapController::applyInsetNavigationToMapView(MapViewToolkit* view)
  {
    // Note we care about rotation in the mapView case.
    const Viewpoint viewpoint = m_insetView->currentViewpoint(ViewpointType::CenterAndScale);
    const Viewpoint newViewpoint{geometry_cast<Point>(viewpoint.targetGeometry()), viewpoint.targetScale() / scaleFactor(), viewpoint.rotation()};

    constexpr float animationDuration{0};
    startGeoViewNavigationUpdate(view->setViewpointAsync(newViewpoint, animationDuration));
  }

#ifdef WIDGETS_ARCGISRUNTIME_TOOLKIT
  void OverviewMapController::applyInsetNavigationToMapWidget(MapWidgetToolkit* view)
  {
    const Viewpoint viewpoint = m_insetView->currentViewpoint(ViewpointType::CenterAndScale);
    const Viewpoint newViewpoint{geometry_cast<Point>(viewpoint.targetGeometry()), viewpoint.targetScale() / scaleFactor(), viewpoint.rotation()};

    constexpr float animationDuration{0};
    startGeoViewNavigationUpdate(view->setViewpointAsync(newViewpoint, animationDuration));
  }
#endif

  void OverviewMapController::applyInsetNavigationToSceneView(SceneViewToolkit* view)
  {
    // Note we do not care about rotation in the sceneView case.
    const Viewpoint viewpoint = m_insetView->currentViewpoint(ViewpointType::CenterAndScale);
    const Viewpoint newViewpoint{geometry_cast<Point>(viewpoint.targetGeometry()), viewpoint.targetScale() / scaleFactor()};

    constexpr float animationDuration{0};
    startGeoViewNavigationUpdate(view->setViewpointAsync(newViewpoint, animationDuration));
  }

#ifdef WIDGETS_ARCGISRUNTIME_TOOLKIT
  void OverviewMapController::applyInsetNavigationToSceneWidget(SceneWidgetToolkit* view)
  {
    const Viewpoint viewpoint = m_insetView->currentViewpoint(ViewpointType::CenterAndScale);
    const Viewpoint newViewpoint{geometry_cast<Point>(viewpoint.targetGeometry()), viewpoint.targetScale() / scaleFactor()};

    constexpr float animationDuration{0};
    startGeoViewNavigationUpdate(view->setViewpointAsync(newViewpoint, animationDuration));
  }
#endif

  void OverviewMapController::applyInsetNavigationToLocalSceneView(LocalSceneViewToolkit* view)
  {
    // Note we do not care about rotation in the sceneView case.
    const Viewpoint viewpoint = m_insetView->currentViewpoint(ViewpointType::CenterAndScale);
    const Viewpoint newViewpoint{geometry_cast<Point>(viewpoint.targetGeometry()), viewpoint.targetScale() / scaleFactor()};

    constexpr float animationDuration{0};
    startGeoViewNavigationUpdate(view->setViewpointAsync(newViewpoint, animationDuration));
  }

  void OverviewMapController::applyMapNavigationToInset(MapViewToolkit* view)
  {
    // Note we care about rotation in the mapView case.
    const Viewpoint viewpoint = view->currentViewpoint(ViewpointType::CenterAndScale);
    const Viewpoint newViewpoint{geometry_cast<Point>(viewpoint.targetGeometry()), viewpoint.targetScale() * scaleFactor(), viewpoint.rotation()};

    constexpr float animationDuration{0};
    startInsetNavigationUpdate(m_insetView->setViewpointAsync(newViewpoint, animationDuration));
  }

#ifdef WIDGETS_ARCGISRUNTIME_TOOLKIT
  void OverviewMapController::applyMapWidgetNavigationToInset(MapWidgetToolkit* view)
  {
    const Viewpoint viewpoint = view->currentViewpoint(ViewpointType::CenterAndScale);
    const Viewpoint newViewpoint{geometry_cast<Point>(viewpoint.targetGeometry()), viewpoint.targetScale() * scaleFactor(), viewpoint.rotation()};

    constexpr float animationDuration{0};
    startInsetNavigationUpdate(m_insetView->setViewpointAsync(newViewpoint, animationDuration));
  }
#endif

  void OverviewMapController::applySceneNavigationToInset(SceneViewToolkit* view)
  {
    // Note we do not care about rotation in the sceneView case.
    const Viewpoint viewpoint = view->currentViewpoint(ViewpointType::CenterAndScale);
    const Viewpoint newViewpoint{geometry_cast<Point>(viewpoint.targetGeometry()), viewpoint.targetScale() * scaleFactor()};

    constexpr float animationDuration{0};
    startInsetNavigationUpdate(m_insetView->setViewpointAsync(newViewpoint, animationDuration));
  }

#ifdef WIDGETS_ARCGISRUNTIME_TOOLKIT
  void OverviewMapController::applySceneWidgetNavigationToInset(SceneWidgetToolkit* view)
  {
    const Viewpoint viewpoint = view->currentViewpoint(ViewpointType::CenterAndScale);
    const Viewpoint newViewpoint{geometry_cast<Point>(viewpoint.targetGeometry()), viewpoint.targetScale() * scaleFactor()};

    constexpr float animationDuration{0};
    startInsetNavigationUpdate(m_insetView->setViewpointAsync(newViewpoint, animationDuration));
  }
#endif

  void OverviewMapController::applyLocalSceneNavigationToInset(LocalSceneViewToolkit* view)
  {
    // Note we do not care about rotation in the sceneView case.
    const Viewpoint viewpoint = view->currentViewpoint(ViewpointType::CenterAndScale);
    const Viewpoint newViewpoint{geometry_cast<Point>(viewpoint.targetGeometry()), viewpoint.targetScale() * scaleFactor()};

    constexpr float animationDuration{0};
    startInsetNavigationUpdate(m_insetView->setViewpointAsync(newViewpoint, animationDuration));
  }

  template<typename View>
  void OverviewMapController::disableInteractions(View* view)
  {
    // Disable all keyboard interactions
    QObject::connect(view, &View::keyPressed, this, [](QKeyEvent& e)
    {
      e.accept();
    });
    QObject::connect(view, &View::keyReleased, this, [](QKeyEvent& e)
    {
      e.accept();
    });
    // Disable all mouse interactions on devices.
#if defined Q_OS_ANDROID || defined Q_OS_IOS
    QObject::connect(view, &View::mouseClicked, this, [](QMouseEvent& e)
    {
      e.accept();
    });
    QObject::connect(view, &View::mouseDoubleClicked, this, [](QMouseEvent& e)
    {
      e.accept();
    });
    QObject::connect(view, &View::mouseMoved, this, [](QMouseEvent& e)
    {
      e.accept();
    });
    QObject::connect(view, &View::mousePressed, this, [](QMouseEvent& e)
    {
      e.accept();
    });
    QObject::connect(view, &View::mousePressedAndHeld, this, [](QMouseEvent& e)
    {
      e.accept();
    });
    QObject::connect(view, &View::mouseReleased, this, [](QMouseEvent& e)
    {
      e.accept();
    });
    QObject::connect(view, &View::mouseWheelChanged, this, [](QWheelEvent& e)
    {
      e.accept();
    });
#endif
  }

  // create a function to handle setting up the inset map and viewpoint
  void OverviewMapController::setupInsetMapForMap(MapViewToolkit* mapView)
  {
    // create the map
    auto* map = new Map(BasemapStyle::ArcGISTopographic, m_insetViewObject);

    // set the initial viewpoint (scale = main maps's scale * scaleFactor)
    auto initialViewpoint = mapView->map()->initialViewpoint();
    const Viewpoint newViewpoint{geometry_cast<Point>(initialViewpoint.targetGeometry()), initialViewpoint.targetScale() * scaleFactor(),
                                 initialViewpoint.rotation()};

    // set the initial viewpoint before setting on the mapview
    map->setInitialViewpoint(newViewpoint);
    m_insetView->setMap(map);
  }

#ifdef WIDGETS_ARCGISRUNTIME_TOOLKIT
  void OverviewMapController::setupInsetMapForMapWidget(MapWidgetToolkit* mapWidget)
  {
    auto* map = new Map(BasemapStyle::ArcGISTopographic, m_insetViewObject);
    const auto initialViewpoint = mapWidget->map()->initialViewpoint();
    const Viewpoint newViewpoint{geometry_cast<Point>(initialViewpoint.targetGeometry()), initialViewpoint.targetScale() * scaleFactor(),
                                 initialViewpoint.rotation()};
    map->setInitialViewpoint(newViewpoint);
    m_insetView->setMap(map);
  }
#endif

  // create a function to handle setting up the inset map and viewpoint
  void OverviewMapController::setupInsetMapForScene(SceneViewToolkit* sceneView)
  {
    // create the map
    auto* map = new Map(BasemapStyle::ArcGISTopographic, m_insetViewObject);
    // set the initial viewpoint (scale = main scene's scale * scaleFactor)
    // scenes shouldn't set the rotation parameter
    const Viewpoint viewpoint = sceneView->currentViewpoint(ViewpointType::CenterAndScale);
    const Viewpoint newViewpoint{geometry_cast<Point>(viewpoint.targetGeometry()), viewpoint.targetScale() * scaleFactor()};

    // set the initial viewpoint before setting on the inset view
    map->setInitialViewpoint(newViewpoint);
    m_insetView->setMap(map);
  }

#ifdef WIDGETS_ARCGISRUNTIME_TOOLKIT
  void OverviewMapController::setupInsetMapForSceneWidget(SceneWidgetToolkit* sceneWidget)
  {
    auto* map = new Map(BasemapStyle::ArcGISTopographic, m_insetViewObject);
    const Viewpoint viewpoint = sceneWidget->currentViewpoint(ViewpointType::CenterAndScale);
    const Viewpoint newViewpoint{geometry_cast<Point>(viewpoint.targetGeometry()), viewpoint.targetScale() * scaleFactor()};
    map->setInitialViewpoint(newViewpoint);
    m_insetView->setMap(map);
  }
#endif

  // create a function to handle setting up the inset map and viewpoint
  void OverviewMapController::setupInsetMapForLocalScene(LocalSceneViewToolkit* localSceneView)
  {
    // create the map
    auto* map = new Map(BasemapStyle::ArcGISTopographic, m_insetViewObject);
    // set the initial viewpoint (scale = main scene's scale * scaleFactor)
    // scenes shouldn't set the rotation parameter
    const Viewpoint viewpoint = localSceneView->currentViewpoint(ViewpointType::CenterAndScale);
    const Viewpoint newViewpoint{geometry_cast<Point>(viewpoint.targetGeometry()), viewpoint.targetScale() * scaleFactor()};

    // set the initial viewpoint before setting on the inset view
    map->setInitialViewpoint(newViewpoint);
    m_insetView->setMap(map);
  }

} // namespace Esri::ArcGISRuntime::Toolkit
