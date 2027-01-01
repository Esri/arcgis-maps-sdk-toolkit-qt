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
#ifndef QRT_DISABLE_DEPRECATED_WARNINGS
#define QRT_DISABLE_DEPRECATED_WARNINGS
#endif
#include "UtilityNetworkTraceController.h"

// ArcGISRuntime headers
#include <ArcGISFeature.h>
#include <ArcGISFeatureListModel.h>
#include <ArcGISRuntimeEnvironment.h>
#include <AttributeListModel.h>
#include <Authentication/ArcGISAuthenticationChallenge.h>
#include <Authentication/AuthenticationManager.h>
#include <Authentication/TokenCredential.h>
#include <Error.h>
#include <ErrorException.h>
#include <FeatureLayer.h>
#include <FeatureTable.h>
#include <GeoView.h>
#include <GeometryEngine.h>
#include <GeometryTypes.h>
#include <Graphic.h>
#include <GraphicListModel.h>
#include <GraphicsOverlay.h>
#include <GraphicsOverlayListModel.h>
#include <IdentifyLayerResult.h>
#include <LinearUnit.h>
#include <Map.h>
#include <MapQuickView.h>
#include <Multipoint.h>
#include <Polygon.h>
#include <Polyline.h>
#include <Renderer.h>
#include <SimpleFillSymbol.h>
#include <SimpleLineSymbol.h>
#include <SimpleMarkerSymbol.h>
#include <SpatialReference.h>
#include <Symbol.h>
#include <SymbolTypes.h>
#include <UtilityAssetGroup.h>
#include <UtilityAssetType.h>
#include <UtilityElement.h>
#include <UtilityElementTraceResult.h>
#include <UtilityFunctionTraceResult.h>
#include <UtilityGeometryTraceResult.h>
#include <UtilityNamedTraceConfiguration.h>
#include <UtilityNetwork.h>
#include <UtilityNetworkAttribute.h>
#include <UtilityNetworkListModel.h>
#include <UtilityNetworkSource.h>
#include <UtilityNetworkTypes.h>
#include <UtilityTerminalConfiguration.h>
#include <UtilityTraceFunction.h>
#include <UtilityTraceFunctionOutput.h>
#include <UtilityTraceParameters.h>
#include <UtilityTraceResult.h>
#include <UtilityTraceResultListModel.h>
#include <Viewpoint.h>

// Toolkit headers
#include "DisconnectOnSignal.h"
#include "DoOnLoad.h"
#include "GeoViews.h"
#include "UtilityNetworkFunctionTraceResult.h"
#include "UtilityNetworkFunctionTraceResultsModel.h"
#include "UtilityNetworkTraceBarriersModel.h"
#include "UtilityNetworkTraceStartingPoint.h"
#include "UtilityNetworkTraceStartingPointsModel.h"

// Qt headers
#include <QFuture>
#include <QHash>
#include <QList>
#include <QUuid>

// std headers
#include <algorithm>
#include <cmath>
#include <utility>

using namespace Esri::ArcGISRuntime::Authentication;

namespace Esri::ArcGISRuntime::Toolkit
{
  /*!
    \internal
    \brief Manages the connection between Controller \a self and GeoView \a geoView.
    Attempts to call functor `f` if/when the UtilityNetwork within the geoModel is loaded.
    This may also cause the geoModel itself to load.
    Will continue to call `f` every time a mapChanged signal is triggered on
    the GeoView.
   */
  template<typename GeoViewToolkit, typename Func>
  static void connectToGeoView(GeoViewToolkit* geoView, UtilityNetworkTraceController* self, Func&& f)
  {
    static_assert(std::is_same_v<GeoViewToolkit, MapViewToolkit>, "Must be connected to a MapView");

    auto connectToGeoModel = [self, geoView, f = std::forward<Func>(f)]
    {
      auto model = getGeoModel(geoView);
      if (!model)
      {
        return;
      }

      // Here we attempt to call `f` if/when both the GeoModel and UtilityNetwork are loaded.
      // This may happen immediately or asyncnronously. This can be interrupted if GeoView or
      // GeoModel changes in the interim.
      auto c = doOnLoaded(model, self, [self, model, geoView, f = std::move(f)]()
      {
        auto utilityNetworks = model->utilityNetworks();

        for (const auto utilityNetwork : *utilityNetworks)
        {
          if (!utilityNetwork)
          {
            continue;
          }

          auto c2 = doOnLoaded(utilityNetwork, self, [f = std::move(f)]
          {
            f();
          });
          // Destroy the connection `c` if the map changes, or the geoView changes.
          // This means the connection is only relevant for as long as the model/view is relavant to
          // the UtilityNetworkTraceController.
          disconnectOnSignal(geoView, getGeoModelChangedSignal(geoView), self, c2);
          disconnectOnSignal(self, &UtilityNetworkTraceController::geoViewChanged, self, c2);
        }
      });

      // Destroy the connection `c` if the map changes, or the geoView changes. This means
      // the connection is only relevant for as long as the model/view is relavant to the UtilityNetworkTraceController.
      disconnectOnSignal(geoView, getGeoModelChangedSignal(geoView), self, c);
      disconnectOnSignal(self, &UtilityNetworkTraceController::geoViewChanged, self, c);
    };

    // Hooks up to any geoModels that appear when the mapView changed signal is called.
    QObject::connect(geoView, getGeoModelChangedSignal(geoView), self, connectToGeoModel);
    connectToGeoModel();
  }

  /*!
    \class Esri::ArcGISRuntime::Toolkit::UtilityNetworkTraceController
    \ingroup ArcGISQtToolkitUiCppControllers
    \internal
    This class is an internal implementation detail and is subject to change.
   */

  /*!
    \brief Constructor.
    \list
      \li \a parent owning parent object.
    \endlist
   */
  UtilityNetworkTraceController::UtilityNetworkTraceController(QObject* parent) :
    ArcGISAuthenticationChallengeHandler(parent),
    m_startingPoints(new UtilityNetworkTraceStartingPointsModel(this),
                     new SimpleMarkerSymbol(SimpleMarkerSymbolStyle::Cross, QColor(Qt::green), 20.0F, this),
                     this),
    m_defaultBarrierSymbol(new SimpleMarkerSymbol(SimpleMarkerSymbolStyle::X, QColor(Qt::red), 20.0F, this)),
    m_barriers(new UtilityNetworkTraceBarriersModel(this), m_defaultBarrierSymbol, this),
    m_functionResults(new UtilityNetworkFunctionTraceResultsModel(this)),
    m_resultsGraphicsOverlay(new GraphicsOverlay(this)),
    m_resultPointSymbol(new SimpleMarkerSymbol(SimpleMarkerSymbolStyle::Circle, QColor(0, 0, 255, 126), 20, this)),
    m_resultLineSymbol(new SimpleLineSymbol(SimpleLineSymbolStyle::Dot, QColor(0, 0, 255, 126), 5, this)),
    m_resultFillSymbol(new SimpleFillSymbol(SimpleFillSymbolStyle::ForwardDiagonal,
                                            QColor(0, 0, 255, 126),
                                            new SimpleLineSymbol(SimpleLineSymbolStyle::Solid, QColor(0, 0, 255, 126), 2, this),
                                            this))
  {
    ArcGISRuntimeEnvironment::authenticationManager()->setArcGISAuthenticationChallengeHandler(this);
  }

  UtilityNetworkTraceController::~UtilityNetworkTraceController()
  {
    ArcGISRuntimeEnvironment::authenticationManager()->setArcGISAuthenticationChallengeHandler(nullptr);
  }

  /*!
    \brief Returns the \c GeoView as a \c QObject.
   */
  QObject* UtilityNetworkTraceController::geoView() const
  {
    return m_geoView;
  }

  /*!
    \brief Set the GeoView object this Controller uses.

    Internally this is cast to a \c MapView using \c qobject_cast,
    which is why the paremeter is of form \c QObject and not \c GeoView.

    \list
      \li \a geoView \c Object which must inherit from \c{GeoView*} and
        \c{QObject*}.
    \endlist
   */
  void UtilityNetworkTraceController::setGeoView(QObject* geoView)
  {
    if (geoView == m_geoView)
    {
      return;
    }

    if (m_geoView)
    {
      disconnect(m_geoView, nullptr, this, nullptr);
    }

    if (auto* oldView = qobject_cast<MapViewToolkit*>(m_geoView))
    {
      auto* overlays = oldView->graphicsOverlays();
      overlays->removeOne(m_startingPoints.overlay);
      overlays->removeOne(m_barriers.overlay);
      overlays->removeOne(m_resultsGraphicsOverlay);
    }

    setSelectionMode(SelectionMode::None);
    invalidateTrace();
    m_geoView = geoView;
    removeAllStartingPoints();
    removeAllBarriers();
    resetTraceConfigurations();

    // Important that this emit happens before the below connections,
    // as this emit will destroy the connections set up below.
    emit geoViewChanged();

    auto* mapView = qobject_cast<MapViewToolkit*>(m_geoView);
    if (!mapView)
    {
      return;
    }

    connect(this, &UtilityNetworkTraceController::selectedUtilityNetworkChanged, this, [this](UtilityNetwork* network)
    {
      if (!network)
      {
        refresh();
        return;
      }
      loadAsync();
    });

    mapView->graphicsOverlays()->append(m_startingPoints.overlay);
    mapView->graphicsOverlays()->append(m_barriers.overlay);
    mapView->graphicsOverlays()->append(m_resultsGraphicsOverlay);

    // identify symbols on mouse click
    connect(mapView, &MapViewToolkit::mouseClicked, this, [this, mapView](QMouseEvent& mouseEvent)
    {
      if (m_selectionMode == SelectionMode::None || isAddingStartingPointInProgress() || isAddingBarrierInProgress())
      {
        return;
      }

      const auto request = ++m_selectionRequest;
      const bool addingBarrier = isAddingBarrierEnabled();
      const double tolerance = addingBarrier ? 22.0 : 10.0;
      const bool returnPopups = false;
      const auto mapPoint = mapView->screenToLocation(mouseEvent.pos().x(), mouseEvent.pos().y());
      if (addingBarrier)
      {
        setIsAddingBarrierInProgress(true);
        setBarrierWarning({});
      }
      else
      {
        setIsAddingStartingPointInProgress(true);
        setStartingPointWarning({});
      }
      if (request != m_selectionRequest)
      {
        return;
      }

      auto identify = addingBarrier ? mapView->identifyLayersAsync(mouseEvent.position(), tolerance, returnPopups, -1) :
                                      mapView->identifyLayersAsync(mouseEvent.position(), tolerance, returnPopups);
      identify
        .then(this,
              [this, request, mapPoint](const QList<IdentifyLayerResult*>& results)
      {
        const auto result = processSelectionCandidates(results, mapPoint, request);
        qDeleteAll(results);

        if (request == m_selectionRequest)
        {
          finishSelection(result);
        }
      })
        .onFailed(this,
                  [this, request]()
      {
        if (request == m_selectionRequest)
        {
          finishSelection(SelectionResult::Failed);
        }
      })
        .onCanceled(this, [this, request]()
      {
        if (request == m_selectionRequest)
        {
          setSelectionMode(SelectionMode::None);
        }
      });
    });

    connect(this, &UtilityNetworkTraceController::selectedTraceConfigurationChanged, this, [this]()
    {
      applyStartingPointWarnings();
    });

    connect(this, &UtilityNetworkTraceController::startingPointsChanged, this, [this]()
    {
      applyStartingPointWarnings();
    });

    setupUtilityNetworks();
  }

  UtilityNetwork* UtilityNetworkTraceController::selectedUtilityNetwork() const
  {
    return m_selectedUtilityNetwork;
  }

  void UtilityNetworkTraceController::setSelectedUtilityNetwork(UtilityNetwork* selectedUtilityNetwork)
  {
    if (m_selectedUtilityNetwork == selectedUtilityNetwork)
    {
      return;
    }

    if (m_selectedUtilityNetwork != nullptr)
    {
      disconnect(m_selectedUtilityNetwork, nullptr, this, nullptr);
    }

    setSelectionMode(SelectionMode::None);
    invalidateTrace();
    m_selectedUtilityNetwork = selectedUtilityNetwork;
    removeAllStartingPoints();
    removeAllBarriers();

    emit selectedUtilityNetworkChanged(m_selectedUtilityNetwork);
  }

  QAbstractItemModel* UtilityNetworkTraceController::startingPoints() const
  {
    return m_startingPoints.model;
  }

  QAbstractItemModel* UtilityNetworkTraceController::barriers() const
  {
    return m_barriers.model;
  }

  QAbstractItemModel* UtilityNetworkTraceController::functionResults() const
  {
    return m_functionResults;
  }

  quint64 UtilityNetworkTraceController::resetTraceConfigurations(bool loading)
  {
    const auto request = ++m_configurationRequest;
    const bool wasLoading = m_loadingConfigurations;
    m_loadingConfigurations = loading;
    for (auto* configuration : std::as_const(m_traceConfigurations))
    {
      configuration->deleteLater();
    }
    m_traceConfigurations.clear();
    setSelectedTraceConfiguration(nullptr);
    if (request == m_configurationRequest)
    {
      setTraceConfigurationNames({});
    }
    if (wasLoading)
    {
      emit traceConfigurationsLoaded(tr("Trace configuration loading was canceled."));
    }
    return request;
  }

  void UtilityNetworkTraceController::loadAsync(const QStringList& visibleTraceNames)
  {
    const auto request = resetTraceConfigurations(true);
    if (request != m_configurationRequest)
    {
      return;
    }
    auto* view = qobject_cast<MapViewToolkit*>(m_geoView);
    auto* map = view ? view->map() : nullptr;
    auto* network = m_selectedUtilityNetwork;
    if (!map || !network)
    {
      m_loadingConfigurations = false;
      emit traceConfigurationsLoaded(tr("Select a map and utility network before loading trace configurations."));
      return;
    }

    auto query =
      map->item() ? map->namedTraceConfigurationsFromUtilityNetworkAsync(network, this) : network->queryNamedTraceConfigurationsAsync(nullptr, this);
    query
      .then(this,
            [this, request, map, network, visibleTraceNames](const QList<UtilityNamedTraceConfiguration*>& configurations)
    {
      auto* currentView = qobject_cast<MapViewToolkit*>(m_geoView);
      if (request != m_configurationRequest || !currentView || currentView->map() != map || network != m_selectedUtilityNetwork)
      {
        qDeleteAll(configurations);
        if (request == m_configurationRequest)
        {
          resetTraceConfigurations();
        }
        return;
      }

      for (auto* configuration : configurations)
      {
        if (!visibleTraceNames.isEmpty() && !visibleTraceNames.contains(configuration->name(), Qt::CaseInsensitive))
        {
          configuration->deleteLater();
          continue;
        }
        m_traceConfigurations.append(configuration);
      }
      std::sort(m_traceConfigurations.begin(), m_traceConfigurations.end(), [](const auto* left, const auto* right)
      {
        return left->name() < right->name();
      });
      QStringList names;
      for (const auto* configuration : std::as_const(m_traceConfigurations))
      {
        names.append(configuration->name());
      }
      setSelectedTraceConfiguration(m_traceConfigurations.value(0));
      if (request == m_configurationRequest)
      {
        setTraceConfigurationNames(names);
      }
      if (request == m_configurationRequest)
      {
        m_loadingConfigurations = false;
        emit traceConfigurationsLoaded({});
      }
    })
      .onFailed(this, [this, request](const ErrorException& error)
    {
      if (request == m_configurationRequest)
      {
        m_loadingConfigurations = false;
        const auto message = error.error().message();
        emit traceConfigurationsLoaded(message.isEmpty() ? tr("Could not load trace configurations.") : message);
      }
    });
  }

  QStringList UtilityNetworkTraceController::traceConfigurationNames() const
  {
    return m_traceConfigurationNames;
  }

  void UtilityNetworkTraceController::setTraceConfigurationNames(const QStringList& traceConfigurationNames)
  {
    if (m_traceConfigurationNames == traceConfigurationNames)
    {
      return;
    }

    m_traceConfigurationNames = traceConfigurationNames;
    emit traceConfigurationNamesChanged();
  }

  UtilityNamedTraceConfiguration* UtilityNetworkTraceController::selectedTraceConfiguration() const
  {
    return m_selectedTraceConfiguration;
  }

  void UtilityNetworkTraceController::setSelectedTraceConfiguration(UtilityNamedTraceConfiguration* selectedTraceConfiguration)
  {
    if (m_selectedTraceConfiguration == selectedTraceConfiguration)
    {
      return;
    }

    m_selectedTraceConfiguration = selectedTraceConfiguration;
    emit selectedTraceConfigurationChanged();
  }

  bool UtilityNetworkTraceController::isTraceInProgress() const
  {
    return m_isTraceInProgress;
  }

  qsizetype UtilityNetworkTraceController::traceElementCount() const
  {
    return m_traceElementCount;
  }

  QVariantList UtilityNetworkTraceController::traceElementGroups() const
  {
    return m_traceElementGroups;
  }

  bool UtilityNetworkTraceController::hasTraceGeometry() const
  {
    return m_resultsGraphicsOverlay->graphics()->rowCount() > 0;
  }

  QString UtilityNetworkTraceController::traceError() const
  {
    return m_traceError;
  }

  QStringList UtilityNetworkTraceController::traceWarnings() const
  {
    return m_traceWarnings;
  }

  void UtilityNetworkTraceController::setIsTraceInProgress(const bool isTraceInProgress)
  {
    if (m_isTraceInProgress == isTraceInProgress)
    {
      return;
    }

    m_isTraceInProgress = isTraceInProgress;
    emit isTraceInProgressChanged();
  }

  bool UtilityNetworkTraceController::isAddingStartingPointEnabled() const
  {
    return m_selectionMode == SelectionMode::StartingPoint;
  }

  void UtilityNetworkTraceController::setIsAddingStartingPointEnabled(bool enabled)
  {
    if (isAddingStartingPointEnabled() == enabled)
    {
      return;
    }
    setSelectionMode(enabled ? SelectionMode::StartingPoint : SelectionMode::None);
  }

  bool UtilityNetworkTraceController::isAddingBarrierEnabled() const
  {
    return m_selectionMode == SelectionMode::Barrier;
  }

  void UtilityNetworkTraceController::setIsAddingBarrierEnabled(bool enabled)
  {
    if (isAddingBarrierEnabled() == enabled)
    {
      return;
    }
    setSelectionMode(enabled ? SelectionMode::Barrier : SelectionMode::None);
  }

  void UtilityNetworkTraceController::setSelectionMode(SelectionMode mode)
  {
    if (m_selectionMode == mode)
    {
      return;
    }
    const auto previous = m_selectionMode;
    m_selectionMode = mode;
    ++m_selectionRequest;
    if (previous == SelectionMode::StartingPoint)
    {
      setStartingPointWarning({});
      setIsAddingStartingPointInProgress(false);
      emit isAddingStartingPointEnabledChanged();
    }
    if (previous == SelectionMode::Barrier)
    {
      setBarrierWarning({});
      setIsAddingBarrierInProgress(false);
      emit isAddingBarrierEnabledChanged();
    }
    if (mode == SelectionMode::StartingPoint)
    {
      emit isAddingStartingPointEnabledChanged();
    }
    if (mode == SelectionMode::Barrier)
    {
      emit isAddingBarrierEnabledChanged();
    }
  }

  bool UtilityNetworkTraceController::isAddingBarrierInProgress() const
  {
    return m_isAddingBarrierInProgress;
  }

  void UtilityNetworkTraceController::setIsAddingBarrierInProgress(bool inProgress)
  {
    if (m_isAddingBarrierInProgress == inProgress)
    {
      return;
    }
    m_isAddingBarrierInProgress = inProgress;
    emit isAddingBarrierInProgressChanged();
  }

  void UtilityNetworkTraceController::setBarrierWarning(const QString& warning)
  {
    if (m_barrierWarning == warning)
    {
      return;
    }
    m_barrierWarning = warning;
    emit barrierWarningChanged();
  }

  bool UtilityNetworkTraceController::isAddingStartingPointInProgress() const
  {
    return m_isAddingStartingPointInProgress;
  }

  void UtilityNetworkTraceController::setIsAddingStartingPointInProgress(const bool isAddingStartingPointInProgress)
  {
    if (m_isAddingStartingPointInProgress == isAddingStartingPointInProgress)
    {
      return;
    }

    m_isAddingStartingPointInProgress = isAddingStartingPointInProgress;
    emit isAddingStartingPointInProgressChanged();
  }

  Symbol* UtilityNetworkTraceController::startingPointSymbol() const
  {
    return m_startingPoints.marker;
  }

  void UtilityNetworkTraceController::setStartingPointSymbol(Symbol* startingPointSymbol)
  {
    if (m_startingPoints.marker == startingPointSymbol)
    {
      return;
    }

    m_startingPoints.marker = startingPointSymbol;
    emit startingPointSymbolChanged();
  }

  Symbol* UtilityNetworkTraceController::barrierSymbol() const
  {
    return m_barriers.marker;
  }

  void UtilityNetworkTraceController::setBarrierSymbol(Symbol* barrierSymbol)
  {
    auto* marker = barrierSymbol ? barrierSymbol : m_defaultBarrierSymbol;
    if (marker == m_barriers.marker)
    {
      return;
    }
    disconnect(m_barrierSymbolDestroyed);
    m_barriers.marker = marker;
    if (marker != m_defaultBarrierSymbol)
    {
      m_barrierSymbolDestroyed = connect(marker, &QObject::destroyed, this, [this]()
      {
        setBarrierSymbol(nullptr);
      });
    }
    auto* graphics = m_barriers.overlay->graphics();
    for (int index = 0; index < graphics->rowCount(); ++index)
    {
      graphics->at(index)->setSymbol(marker);
    }
    emit barrierSymbolChanged();
  }

  bool UtilityNetworkTraceController::isInsufficientStartingPoints() const
  {
    return m_isInsufficientStartingPoints;
  }

  void UtilityNetworkTraceController::setIsInsufficientStartingPoints(bool isInsufficientStartingPoints)
  {
    if (m_isInsufficientStartingPoints == isInsufficientStartingPoints)
    {
      return;
    }

    m_isInsufficientStartingPoints = isInsufficientStartingPoints;
    emit isInsufficientStartingPointsChanged();
  }

  bool UtilityNetworkTraceController::isAboveMinimumStartingPoint() const
  {
    return m_isAboveMinimumStartingPoint;
  }

  void UtilityNetworkTraceController::setIsAboveMinimumStartingPoint(bool isAboveMinimumStartingPoint)
  {
    if (m_isAboveMinimumStartingPoint == isAboveMinimumStartingPoint)
    {
      return;
    }

    m_isAboveMinimumStartingPoint = isAboveMinimumStartingPoint;
    emit isAboveMinimumStartingPointChanged();
  }

  bool UtilityNetworkTraceController::isResetResultsEnabled() const
  {
    return m_isResetResultsEnabled;
  }

  void UtilityNetworkTraceController::setIsResetResultsEnabled(bool isResetResultsEnabled)
  {
    if (m_isResetResultsEnabled == isResetResultsEnabled)
    {
      return;
    }

    m_isResetResultsEnabled = isResetResultsEnabled;
    emit isResetResultsEnabledChanged();
  }

  void UtilityNetworkTraceController::runTrace()
  {
    if (isTraceInProgress() || !m_selectedUtilityNetwork || !m_selectedTraceConfiguration)
    {
      return;
    }

    resetTraceResults();
    const auto request = m_traceRequest;
    setIsTraceInProgress(true);

    if (m_utilityTraceParameters)
    {
      delete m_utilityTraceParameters;
      m_utilityTraceParameters = nullptr;
    }

    m_utilityTraceParameters = new UtilityTraceParameters(m_selectedTraceConfiguration, m_startingPoints.model->utilityElements(), this);
    const auto* barrierModel = static_cast<const UtilityNetworkTraceBarriersModel*>(m_barriers.model);
    m_utilityTraceParameters->setBarriers(barrierModel->barriers());
    m_utilityTraceParameters->setFilterBarriers(barrierModel->filterBarriers());

    // Async UtilityNetwork::trace
    m_selectedUtilityNetwork->traceAsync(m_utilityTraceParameters)
      .then(this,
            [this, request](const QList<UtilityTraceResult*>&)
    {
      if (request == m_traceRequest)
      {
        onTraceCompleted(request);
      }
    })
      .onFailed(this, [this, request](const ErrorException& error)
    {
      if (request == m_traceRequest)
      {
        onSelectedUtilityNetworkError(error);
      }
    });
  }

  QList<UtilityNamedTraceConfiguration*> UtilityNetworkTraceController::traceConfigurations() const
  {
    return m_traceConfigurations;
  }

  UtilityTraceResultListModel* UtilityNetworkTraceController::traceResults()
  {
    return m_traceResults;
  }

  void UtilityNetworkTraceController::refresh()
  {
    setSelectionMode(SelectionMode::None);
    invalidateTrace();
    delete m_selectedUtilityNetwork;
    m_selectedUtilityNetwork = nullptr;
    resetTraceConfigurations();
    m_startingPoints.clear();
    removeAllBarriers();
    m_functionResults->clear();
    m_resultsGraphicsOverlay->graphics()->clear();
    m_isInsufficientStartingPoints = true;
    m_isAboveMinimumStartingPoint = false;
    setIsResetResultsEnabled(false);
    m_traceElementCount = 0;
    m_traceElementGroups.clear();
    m_traceError.clear();
    m_traceWarnings.clear();
    emit traceSummaryChanged();
    emit startingPointsChanged();

    setupUtilityNetworks();
  }

  void UtilityNetworkTraceController::setStartingPointWarning(const QString& warning)
  {
    if (m_startingPointWarning != warning)
    {
      m_startingPointWarning = warning;
      emit startingPointWarningChanged();
    }
  }

  UtilityNetworkTraceController::SelectionResult UtilityNetworkTraceController::processSelectionCandidates(const QList<IdentifyLayerResult*>& results,
                                                                                                           const Point& mapPoint,
                                                                                                           quint64 request)
  {
    auto result = SelectionResult::Empty;
    for (auto* layer : results)
    {
      if (request != m_selectionRequest)
      {
        return result;
      }
      if (!layer->error().isEmpty())
      {
        result = std::max(result, SelectionResult::Failed);
      }
      for (auto* geoElement : layer->geoElements())
      {
        if (request != m_selectionRequest)
        {
          return result;
        }
        auto* feature = dynamic_cast<ArcGISFeature*>(geoElement);
        if (!feature)
        {
          continue;
        }
        if (isAddingStartingPointEnabled())
        {
          result = std::max(result, addStartingPoint(feature, mapPoint));
          continue;
        }
        const auto candidate = addTraceLocation(m_barriers, feature, mapPoint);
        result = std::max(result, candidate);
        if (candidate == SelectionResult::Added)
        {
          emit barriersChanged();
        }
      }
      result = std::max(result, processSelectionCandidates(layer->sublayerResults(), mapPoint, request));
    }
    return result;
  }

  void UtilityNetworkTraceController::finishSelection(SelectionResult result)
  {
    const bool addingBarrier = isAddingBarrierEnabled();
    QString warning;
    switch (result)
    {
      case SelectionResult::Empty:
        warning = addingBarrier ? tr("No barrier found. Select another location.") : tr("No starting point found. Select another location.");
        break;
      case SelectionResult::Failed:
        warning = addingBarrier ? tr("Could not identify barriers. Try again.") : tr("Could not identify starting points. Try again.");
        break;
      case SelectionResult::Invalid:
        warning = tr("This feature does not belong to the selected utility network.");
        break;
      case SelectionResult::Duplicate:
        warning = addingBarrier ? tr("This barrier has already been added.") : tr("This starting point has already been added.");
        break;
      case SelectionResult::Added:
        setSelectionMode(SelectionMode::None);
        return;
    }
    if (addingBarrier)
    {
      setBarrierWarning(warning);
      setIsAddingBarrierInProgress(false);
      return;
    }
    setStartingPointWarning(warning);
    setIsAddingStartingPointInProgress(false);
  }

  UtilityNetworkTraceController::SelectionResult UtilityNetworkTraceController::addStartingPoint(ArcGISFeature* identifiedFeature,
                                                                                                 const Point& mapPoint)
  {
    const auto result = addTraceLocation(m_startingPoints, identifiedFeature, mapPoint);
    if (result == SelectionResult::Added)
    {
      emit startingPointsChanged();
    }
    return result;
  }

  static Polyline positionOnEdge(Polyline polyline, const Point& mapPoint, UtilityElement* element)
  {
    if (polyline.hasZ())
    {
      polyline = geometry_cast<Polyline>(GeometryEngine::removeZ(polyline));
    }
    if (mapPoint.isEmpty())
    {
      return polyline;
    }
    if (mapPoint.spatialReference() != polyline.spatialReference())
    {
      polyline = geometry_cast<Polyline>(GeometryEngine::project(polyline, mapPoint.spatialReference()));
    }
    const double fraction = GeometryEngine::fractionAlong(polyline, mapPoint, -1);
    if (!std::isnan(fraction))
    {
      element->setFractionAlongEdge(fraction);
    }
    return polyline;
  }

  UtilityNetworkTraceController::SelectionResult UtilityNetworkTraceController::addTraceLocation(const TraceLocations& locations,
                                                                                                 ArcGISFeature* identifiedFeature,
                                                                                                 const Point& mapPoint)
  {
    if (!m_selectedUtilityNetwork || !identifiedFeature)
    {
      return SelectionResult::Failed;
    }

    auto geometry = identifiedFeature->geometry();
    auto* utilityElement = m_selectedUtilityNetwork->createElementWithArcGISFeature(identifiedFeature);

    if (!utilityElement)
    {
      // This input feature does not belong to this utility network.
      return SelectionResult::Invalid;
    }

    if (locations.model->doesItemAlreadyExist(utilityElement))
    {
      utilityElement->deleteLater();
      return SelectionResult::Duplicate;
    }

    const auto sourceType = utilityElement->networkSource()->sourceType();
    if (sourceType == UtilityNetworkSourceType::Edge && geometry.geometryType() == GeometryType::Polyline)
    {
      geometry = positionOnEdge(geometry_cast<Polyline>(geometry), mapPoint, utilityElement);
    }
    else if (sourceType == UtilityNetworkSourceType::Junction && utilityElement->assetType()->terminalConfiguration() != nullptr)
    {
      const QList<UtilityTerminal*> terminals = utilityElement->assetType()->terminalConfiguration()->terminals();
      if (terminals.size() > 1)
      {
        utilityElement->setTerminal(terminals.first());
      }
    }

    auto* graphic = new Graphic(geometry, utilityElement);
    graphic->attributes()->insertAttribute("GlobalId", utilityElement->globalId());
    graphic->setSymbol(locations.marker);
    auto* featureTable = identifiedFeature->featureTable();
    auto* featureLayer = featureTable ? dynamic_cast<FeatureLayer*>(featureTable->layer()) : nullptr;
    auto* renderer = featureLayer ? featureLayer->renderer() : nullptr;
    auto* symbol = renderer ? renderer->symbol(identifiedFeature) : nullptr;

    locations.overlay->graphics()->append(graphic);
    const auto extent = !symbol && featureLayer ? featureLayer->fullExtent() : graphic->geometry().extent();
    locations.model->addLocation(utilityElement, graphic, symbol, extent, identifiedFeature);
    return SelectionResult::Added;
  }

  UtilityNetworkTraceController::TraceLocations::TraceLocations(UtilityNetworkTraceLocationsModel* locationsModel,
                                                                Symbol* markerSymbol,
                                                                QObject* parent) :
    model(locationsModel),
    overlay(new GraphicsOverlay(parent)),
    marker(markerSymbol)
  {
  }

  bool UtilityNetworkTraceController::TraceLocations::removeAt(int index)
  {
    if (index < 0 || index >= model->size())
    {
      return false;
    }
    if (auto* graphic = model->selectionGraphicAt(index))
    {
      overlay->graphics()->removeOne(graphic);
    }
    model->removeAt(index);
    return true;
  }

  void UtilityNetworkTraceController::TraceLocations::clear()
  {
    overlay->graphics()->clear();
    model->clear();
  }

  void UtilityNetworkTraceController::addBarrier(ArcGISFeature* feature, const Point& mapPoint, bool useAsFilterBarrier)
  {
    if (addTraceLocation(m_barriers, feature, mapPoint) != SelectionResult::Added)
    {
      return;
    }
    if (useAsFilterBarrier)
    {
      auto* model = m_barriers.model;
      model->setData(model->index(model->size() - 1), true, UtilityNetworkTraceBarriersModel::UseAsFilterBarrierRole);
    }
    emit barriersChanged();
  }

  void UtilityNetworkTraceController::removeBarrier(int index)
  {
    if (!m_barriers.removeAt(index))
    {
      return;
    }
    emit barriersChanged();
  }

  void UtilityNetworkTraceController::removeAllBarriers()
  {
    if (m_barriers.model->size() == 0)
    {
      return;
    }
    m_barriers.clear();
    emit barriersChanged();
  }

  void UtilityNetworkTraceController::zoomToBarrier(int index)
  {
    zoomToTraceLocation(m_barriers, index);
  }

  void UtilityNetworkTraceController::removeStartingPoint(int index)
  {
    if (!m_startingPoints.removeAt(index))
    {
      return;
    }
    emit startingPointsChanged();
  }

  void UtilityNetworkTraceController::zoomToStartingPoint(int index)
  {
    zoomToTraceLocation(m_startingPoints, index);
  }

  void UtilityNetworkTraceController::zoomToTraceLocation(const TraceLocations& locations, int index)
  {
    auto* mapView = qobject_cast<MapViewToolkit*>(m_geoView);
    if (!mapView || index < 0 || index >= locations.model->size())
    {
      return;
    }
    const Viewpoint currVP = mapView->currentViewpoint(ViewpointType::CenterAndScale);
    const Viewpoint newViewPoint(locations.model->pointAt(index), currVP.targetScale());
    auto future = mapView->setViewpointAsync(newViewPoint, 1.0);
    Q_UNUSED(future)
  }

  bool UtilityNetworkTraceController::hasTraceExtent() const
  {
    return m_traceExtent.isValid() && !m_traceExtent.isEmpty();
  }

  void UtilityNetworkTraceController::clearTraceExtent()
  {
    if (hasTraceExtent())
    {
      m_traceExtent = Envelope{};
      emit traceExtentChanged();
    }
  }

  void UtilityNetworkTraceController::updateTraceExtent(const Envelope& featureExtent)
  {
    m_traceExtent = featureExtent;
    const auto* graphics = m_resultsGraphicsOverlay->graphics();
    for (const auto* graphic : *graphics)
    {
      const auto geometry = graphic->geometry();
      if (!hasTraceExtent())
      {
        m_traceExtent = geometry.extent();
        continue;
      }
      const auto projected = GeometryEngine::project(geometry.extent(), m_traceExtent.spatialReference());
      if (!projected.isEmpty())
      {
        m_traceExtent = GeometryEngine::combineExtents(m_traceExtent, projected);
      }
    }
    if (hasTraceExtent())
    {
      emit traceExtentChanged();
    }
  }

  void UtilityNetworkTraceController::zoomToResults()
  {
    auto* mapView = qobject_cast<MapViewToolkit*>(m_geoView);
    if (!mapView || !hasTraceExtent())
    {
      return;
    }

    constexpr double minimumRadiusMeters = 15.0;
    constexpr double padding = 32.0;
    const auto minimumArea =
      GeometryEngine::bufferGeodetic(m_traceExtent.center(), minimumRadiusMeters, LinearUnit::meters(), 0.1, GeodeticCurveType::Geodesic);
    const auto target = minimumArea.isEmpty() ? m_traceExtent : GeometryEngine::combineExtents(m_traceExtent, minimumArea);
    auto future = mapView->setViewpointGeometryAsync(target, padding);
    Q_UNUSED(future)
  }

  void UtilityNetworkTraceController::removeAllStartingPoints()
  {
    m_startingPoints.clear();
    emit startingPointsChanged();
  }

  void UtilityNetworkTraceController::setSelectedTraceConfigurationNameByIndex(int index)
  {
    if (index >= 0 && index < m_traceConfigurations.size())
    {
      setSelectedTraceConfiguration(m_traceConfigurations.at(index));
    }
  }

  void UtilityNetworkTraceController::invalidateTrace()
  {
    ++m_traceRequest;
    clearTraceExtent();
    setIsTraceInProgress(false);
  }

  void UtilityNetworkTraceController::resetTraceResults()
  {
    invalidateTrace();
    setIsResetResultsEnabled(false);

    // Clearing GEOMETRY TRACE RESULTS
    auto* graphics = m_resultsGraphicsOverlay->graphics();
    for (auto* graphic : *graphics)
    {
      delete graphic;
    }
    graphics->clear();

    // Clearing FUNCTION TRACE RESULTS
    m_functionResults->clear();
    m_traceElementCount = 0;
    m_traceElementGroups.clear();
    m_traceError.clear();
    m_traceWarnings.clear();
    emit traceSummaryChanged();

    // Clearing ELEMENT TRACE RESULTS
    if (!m_selectedUtilityNetwork)
    {
      return;
    }
    auto* featuresList = m_selectedUtilityNetwork->featuresForElementsResult();
    QHash<FeatureLayer*, QList<Feature*>> layerToFeatures;
    for (auto* const f : *featuresList)
    {
      auto* featureLayer = static_cast<FeatureLayer*>(f->featureTable()->layer());

      layerToFeatures[featureLayer].append(f);
    }

    const auto layerKeys = layerToFeatures.keys();
    for (auto* const lyr : layerKeys)
    {
      lyr->unselectFeatures(layerToFeatures[lyr]);
    }
  }

  static QVariantList groupTraceElements(const QList<UtilityElement*>& elements)
  {
    struct Group
    {
      QString name;
      QString sourceName;
      qsizetype count = 0;
    };

    QHash<QPair<int, int>, Group> groups;
    QHash<QString, int> nameCounts;
    qsizetype unknownCount = 0;
    for (const auto* element : elements)
    {
      const auto* source = element->networkSource();
      const auto* assetGroup = element->assetGroup();
      if (!source || !assetGroup)
      {
        ++unknownCount;
        continue;
      }
      auto& group = groups[{source->sourceId(), assetGroup->code()}];
      if (group.count == 0)
      {
        group.name = assetGroup->name();
        group.sourceName = source->name();
        ++nameCounts[group.name];
      }
      ++group.count;
    }

    auto sortedGroups = groups.values();
    for (auto& group : sortedGroups)
    {
      if (nameCounts.value(group.name) > 1)
      {
        group.name = QStringLiteral("%1 (%2)").arg(group.name, group.sourceName);
      }
    }
    if (unknownCount > 0)
    {
      sortedGroups.append(Group{UtilityNetworkTraceController::tr("Unknown asset group"), {}, unknownCount});
    }
    std::sort(sortedGroups.begin(), sortedGroups.end(), [](const Group& left, const Group& right)
    {
      return left.count == right.count ? left.name < right.name : left.count > right.count;
    });

    QVariantList rows;
    rows.reserve(sortedGroups.size());
    for (const auto& group : std::as_const(sortedGroups))
    {
      rows.append(QVariantMap{{QStringLiteral("name"), group.name}, {QStringLiteral("count"), group.count}});
    }
    return rows;
  }

  void UtilityNetworkTraceController::appendTraceGeometry(const Geometry& geometry, Symbol* symbol)
  {
    if (geometry.isEmpty())
    {
      return;
    }

    m_resultsGraphicsOverlay->graphics()->append(new Graphic(geometry, symbol, this));
  }

  void UtilityNetworkTraceController::appendTraceWarnings(const QStringList& warnings)
  {
    for (const auto& warning : warnings)
    {
      const auto message = warning.trimmed();
      if (!message.isEmpty() && !m_traceWarnings.contains(message))
      {
        m_traceWarnings.append(message);
      }
    }
  }

  void UtilityNetworkTraceController::onTraceCompleted(quint64 request)
  {
    m_traceResults = m_selectedUtilityNetwork->traceResult();

    QList<UtilityElement*> allElements;
    for (auto* result : *m_traceResults)
    {
      const auto type = result->traceResultObjectType();
      appendTraceWarnings(result->warnings());

      switch (type)
      {
        case UtilityTraceResultObjectType::UtilityElementTraceResult:
        {
          // Trace completed with Element Result
          auto* elementResult = static_cast<UtilityElementTraceResult*>(result);
          allElements.append(elementResult->elements());
          break;
        }
        case UtilityTraceResultObjectType::UtilityFunctionTraceResult:
        {
          // Trace completed with Function Result
          auto* const functionResult = static_cast<UtilityFunctionTraceResult*>(result);
          const auto outputList = functionResult->functionOutputs();

          for (auto* const o : outputList)
          {
            auto* const function = o->function();
            m_functionResults->addFunctionResult(UtilityNetworkFunctionTraceResult(function->functionName(), function->networkAttribute()->name(),
                                                                                   function->functionType(), o->result().toDouble()));
          }

          break;
        }
        case UtilityTraceResultObjectType::UtilityGeometryTraceResult:
        {
          // Trace completed with Geometry Result
          const auto* geometryResult = static_cast<UtilityGeometryTraceResult*>(result);
          appendTraceGeometry(geometryResult->multipoint(), m_resultPointSymbol);
          appendTraceGeometry(geometryResult->polyline(), m_resultLineSymbol);
          appendTraceGeometry(geometryResult->polygon(), m_resultFillSymbol);

          break;
        }
        default:
        {
          qDebug() << "Trace completed without usable object type";
          break;
        }
      }
    }

    m_traceElementCount = allElements.size();
    m_traceElementGroups = groupTraceElements(allElements);
    emit traceSummaryChanged();
    if (request != m_traceRequest)
    {
      return;
    }
    setIsResetResultsEnabled(true);
    if (!allElements.isEmpty())
    {
      // calling async featuresForElements with elements
      m_selectedUtilityNetwork->featuresForElementsAsync(allElements)
        .then(this,
              [this, request](const QList<ArcGISFeature*>&)
      {
        if (request == m_traceRequest)
        {
          onFeaturesForElementsCompleted();
        }
      })
        .onFailed(this, [this, request](const ErrorException& error)
      {
        if (request == m_traceRequest)
        {
          onSelectedUtilityNetworkError(error);
        }
      });
    }
    else
    {
      updateTraceExtent();
      setIsTraceInProgress(false);
    }
  }

  void UtilityNetworkTraceController::onSelectedUtilityNetworkError(const ErrorException& e)
  {
    const auto& error = e.error();
    m_traceError = error.message().trimmed();
    const auto detail = error.additionalMessage().trimmed();
    if (!detail.isEmpty() && detail != m_traceError)
    {
      m_traceError = m_traceError.isEmpty() ? detail : m_traceError + QStringLiteral("\n") + detail;
    }
    if (m_traceError.isEmpty())
    {
      m_traceError = tr("An unknown error occurred.");
    }
    emit traceSummaryChanged();
    setIsResetResultsEnabled(true);
    qDebug() << "selectedUtilityNetwork Error Occurred" << e.error().message() << "||" << e.error().additionalMessage();
    setIsTraceInProgress(false);
  }

  void UtilityNetworkTraceController::onFeaturesForElementsCompleted()
  {
    auto* featuresList = m_selectedUtilityNetwork->featuresForElementsResult();
    QList<Geometry> geometries;
    geometries.reserve(featuresList->rowCount());
    QHash<FeatureLayer*, QList<Feature*>> layerToFeatures;
    for (auto* const f : *featuresList)
    {
      const auto geometry = f->geometry();
      if (!geometry.isEmpty())
      {
        geometries.append(geometry);
      }
      auto* featureLayer = static_cast<FeatureLayer*>(f->featureTable()->layer());

      layerToFeatures[featureLayer].append(f);
    }

    const auto layerKeys = layerToFeatures.keys();
    for (auto* const lyr : layerKeys)
    {
      lyr->selectFeatures(layerToFeatures[lyr]);
    }

    updateTraceExtent(geometries.isEmpty() ? Envelope{} : GeometryEngine::combineExtents(geometries));
    setIsTraceInProgress(false);
  }

  void UtilityNetworkTraceController::setupUtilityNetworks()
  {
    auto* const mapView = qobject_cast<MapViewToolkit*>(m_geoView);
    if (!mapView)
    {
      return;
    }
    auto* map = mapView->map();
    if (!map)
    {
      qDebug() << "There is no ArcGIS Map attached to the MapView. Utility Network Trace will not be"
               << " displayed. Call UtilityNetworkTrace.refresh() after updating the ArcGIS Map to try again.";
      return;
    }

    connect(map, &Map::doneLoading, this, [this, mapView, map]()
    {
      if (m_geoView != mapView || mapView->map() != map)
      {
        return;
      }
      if (map->utilityNetworks()->isEmpty())
      {
        qDebug() << "There are no Utility Networks associated with the ArcGIS Map attached "
                 << "to the MapView. Utility Network Trace will not be displayed. Call "
                 << "UtilityNetworkTrace.refresh() after updating the ArcGIS Map to try again.";
        return;
      }
      // TODO append all UNs into a list and allow the user to select which one to load
      // User can load any of them during the app's lifetime.
      // Load the first one by default.
      setSelectedUtilityNetwork(map->utilityNetworks()->at(0));

      for (auto* const un : std::as_const(*map->utilityNetworks()))
      {
        if (un->loadStatus() != LoadStatus::NotLoaded)
        {
          continue;
        }
        //single shot connection
        auto* const connection = new QMetaObject::Connection;
        QT_WARNING_PUSH
        QT_WARNING_DISABLE_MSVC(4573)
        *connection = connect(un, &UtilityNetwork::doneLoading, this, [connection](const Error& e)
        {
          if (!e.isEmpty())
          {
            qDebug() << "Utility Network done loading with error:" << e.message() << e.additionalMessage();
            return;
          }
          // append UN with explicit loading
          QObject::disconnect(*connection);
          delete connection;
        });
        QT_WARNING_POP
        un->load();
      }
    });

    if (map->loadStatus() != LoadStatus::Loaded)
    {
      map->load();
    }
  }

  void UtilityNetworkTraceController::applyStartingPointWarnings()
  {
    if (!selectedTraceConfiguration())
    {
      setIsInsufficientStartingPoints(false);
      setIsAboveMinimumStartingPoint(false);
      return;
    }

    const int minimum = selectedTraceConfiguration()->minimumStartingLocations() == UtilityMinimumStartingLocations::Many ? 2 : 1;
    setIsInsufficientStartingPoints(m_startingPoints.model->size() < minimum);
    setIsAboveMinimumStartingPoint(m_startingPoints.model->size() > minimum);
  }

  void UtilityNetworkTraceController::handleArcGISAuthenticationChallenge(ArcGISAuthenticationChallenge* challenge)
  {
    TokenCredential::createWithChallengeAsync(challenge, "viewer01", "I68VGU^nMurF", {}, this)
      .then(this,
            [challenge](TokenCredential* tokenCredential)
    {
      challenge->continueWithCredential(tokenCredential);
    })
      .onFailed(this, [challenge](const ErrorException& e)
    {
      challenge->continueWithError(e.error());
    });
  }

} // namespace Esri::ArcGISRuntime::Toolkit
