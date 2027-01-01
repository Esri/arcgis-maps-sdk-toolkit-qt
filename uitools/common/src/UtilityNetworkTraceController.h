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
#ifndef ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACECONTROLLER_H
#define ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACECONTROLLER_H

// Qt headers
#include <QObject>
#include <QVariant>

// STL headers
#include <Authentication/ArcGISAuthenticationChallengeHandler.h>
#include <Envelope.h>
#include <Point.h>

// Other headers
#include "GenericListModel.h"
#include "GeoViews.h"

Q_MOC_INCLUDE("ArcGISFeature.h")
Q_MOC_INCLUDE("UtilityNetwork.h")
Q_MOC_INCLUDE("UtilityNetworkTraceStartingPoint.h")
Q_MOC_INCLUDE("UtilityNamedTraceConfiguration.h")
Q_MOC_INCLUDE("Symbol.h")

namespace Esri::ArcGISRuntime
{

  class ArcGISFeature;
  class ErrorException;
  class GraphicsOverlay;
  class IdentifyLayerResult;
  class SimpleFillSymbol;
  class SimpleLineSymbol;
  class SimpleMarkerSymbol;
  class Symbol;
  class UtilityElementTraceResult;
  class UtilityNamedTraceConfiguration;
  class UtilityNetwork;
  class UtilityNetworkListModel;
  class UtilityTraceParameters;
  class UtilityTraceResultListModel;

  namespace Toolkit
  {

    class UtilityNetworkFunctionTraceResultsModel;
    class UtilityNetworkTraceStartingPoint;
    class UtilityNetworkTraceLocationsModel;

    class UtilityNetworkTraceController : public Authentication::ArcGISAuthenticationChallengeHandler
    {
      Q_OBJECT
      Q_PROPERTY(QObject* geoView READ geoView WRITE setGeoView NOTIFY geoViewChanged)
      Q_PROPERTY(
        UtilityNetwork* selectedUtilityNetwork READ selectedUtilityNetwork WRITE setSelectedUtilityNetwork NOTIFY selectedUtilityNetworkChanged)
      Q_PROPERTY(UtilityNamedTraceConfiguration* selectedTraceConfiguration READ selectedTraceConfiguration WRITE setSelectedTraceConfiguration NOTIFY
                   selectedTraceConfigurationChanged)
      Q_PROPERTY(bool isTraceInProgress READ isTraceInProgress WRITE setIsTraceInProgress NOTIFY isTraceInProgressChanged)
      Q_PROPERTY(qsizetype traceElementCount READ traceElementCount NOTIFY traceSummaryChanged)
      Q_PROPERTY(QVariantList traceElementGroups READ traceElementGroups NOTIFY traceSummaryChanged)
      Q_PROPERTY(bool hasTraceGeometry READ hasTraceGeometry NOTIFY traceSummaryChanged)
      Q_PROPERTY(bool hasTraceExtent READ hasTraceExtent NOTIFY traceExtentChanged)
      Q_PROPERTY(QString traceError READ traceError NOTIFY traceSummaryChanged)
      Q_PROPERTY(QStringList traceWarnings READ traceWarnings NOTIFY traceSummaryChanged)
      Q_PROPERTY(bool isAddingStartingPointEnabled READ isAddingStartingPointEnabled WRITE setIsAddingStartingPointEnabled NOTIFY
                   isAddingStartingPointEnabledChanged)
      Q_PROPERTY(bool isAddingStartingPointInProgress READ isAddingStartingPointInProgress WRITE setIsAddingStartingPointInProgress NOTIFY
                   isAddingStartingPointInProgressChanged)
      Q_PROPERTY(QString startingPointWarning MEMBER m_startingPointWarning NOTIFY startingPointWarningChanged)
      Q_PROPERTY(Symbol* startingPointSymbol READ startingPointSymbol WRITE setStartingPointSymbol NOTIFY startingPointSymbolChanged)
      Q_PROPERTY(QAbstractItemModel* startingPoints READ startingPoints CONSTANT)
      Q_PROPERTY(QAbstractItemModel* barriers READ barriers CONSTANT)
      Q_PROPERTY(bool isAddingBarrierEnabled READ isAddingBarrierEnabled WRITE setIsAddingBarrierEnabled NOTIFY isAddingBarrierEnabledChanged)
      Q_PROPERTY(bool isAddingBarrierInProgress READ isAddingBarrierInProgress NOTIFY isAddingBarrierInProgressChanged)
      Q_PROPERTY(QString barrierWarning MEMBER m_barrierWarning NOTIFY barrierWarningChanged)
      Q_PROPERTY(Symbol* barrierSymbol READ barrierSymbol WRITE setBarrierSymbol NOTIFY barrierSymbolChanged)
      Q_PROPERTY(QAbstractItemModel* functionResults READ functionResults CONSTANT)
      Q_PROPERTY(QStringList traceConfigurationNames READ traceConfigurationNames NOTIFY traceConfigurationNamesChanged)
      Q_PROPERTY(bool isInsufficientStartingPoints READ isInsufficientStartingPoints WRITE setIsInsufficientStartingPoints NOTIFY
                   isInsufficientStartingPointsChanged)
      Q_PROPERTY(bool isAboveMinimumStartingPoint READ isAboveMinimumStartingPoint WRITE setIsAboveMinimumStartingPoint NOTIFY
                   isAboveMinimumStartingPointChanged)
      Q_PROPERTY(bool isResetResultsEnabled READ isResetResultsEnabled WRITE setIsResetResultsEnabled NOTIFY isResetResultsEnabledChanged)

    public:
      Q_INVOKABLE explicit UtilityNetworkTraceController(QObject* parent = nullptr);

      ~UtilityNetworkTraceController() override;

      QObject* geoView() const;
      void setGeoView(QObject* geoView);

      UtilityNetwork* selectedUtilityNetwork() const;
      void setSelectedUtilityNetwork(UtilityNetwork* selectedUtilityNetwork);

      QAbstractItemModel* startingPoints() const;
      QAbstractItemModel* barriers() const;
      bool isAddingBarrierEnabled() const;
      void setIsAddingBarrierEnabled(bool enabled);
      bool isAddingBarrierInProgress() const;

      QAbstractItemModel* functionResults() const;

      QStringList traceConfigurationNames() const;
      void setTraceConfigurationNames(const QStringList& traceConfigurationNames);

      UtilityNamedTraceConfiguration* selectedTraceConfiguration() const;
      void setSelectedTraceConfiguration(UtilityNamedTraceConfiguration* selectedTraceConfiguration);

      bool isTraceInProgress() const;
      qsizetype traceElementCount() const;
      QVariantList traceElementGroups() const;
      bool hasTraceGeometry() const;
      bool hasTraceExtent() const;
      QString traceError() const;
      QStringList traceWarnings() const;
      void setIsTraceInProgress(const bool isTraceInProgress);

      bool isAddingStartingPointEnabled() const;
      void setIsAddingStartingPointEnabled(bool enabled);

      bool isAddingStartingPointInProgress() const;
      void setIsAddingStartingPointInProgress(const bool isAddingStartingPointInProgress);

      Symbol* startingPointSymbol() const;
      void setStartingPointSymbol(Symbol* startingPointSymbol);
      Symbol* barrierSymbol() const;
      void setBarrierSymbol(Symbol* barrierSymbol);

      bool isInsufficientStartingPoints() const;
      void setIsInsufficientStartingPoints(bool isInsufficientStartingPoints);

      bool isAboveMinimumStartingPoint() const;
      void setIsAboveMinimumStartingPoint(bool isAboveMinimumStartingPoint);

      bool isResetResultsEnabled() const;
      void setIsResetResultsEnabled(bool isResetResultsEnabled);

      Q_INVOKABLE void runTrace();

      Q_INVOKABLE void loadAsync(const QStringList& visibleTraceNames = {});

      QList<Esri::ArcGISRuntime::UtilityNamedTraceConfiguration*> traceConfigurations() const;

      Q_INVOKABLE UtilityTraceResultListModel* traceResults();

      Q_INVOKABLE void refresh();

      Q_INVOKABLE void removeStartingPoint(int index);

      Q_INVOKABLE void zoomToStartingPoint(int index);
      Q_INVOKABLE void zoomToResults();

      Q_INVOKABLE void removeAllStartingPoints();

      Q_INVOKABLE void addBarrier(Esri::ArcGISRuntime::ArcGISFeature* feature,
                                  const Esri::ArcGISRuntime::Point& mapPoint = Esri::ArcGISRuntime::Point(),
                                  bool useAsFilterBarrier = false);
      Q_INVOKABLE void removeBarrier(int index);
      Q_INVOKABLE void removeAllBarriers();
      Q_INVOKABLE void zoomToBarrier(int index);

      Q_INVOKABLE void setSelectedTraceConfigurationNameByIndex(int index);

      Q_INVOKABLE void resetTraceResults();

    signals:
      void geoViewChanged();
      void selectedUtilityNetworkChanged(Esri::ArcGISRuntime::UtilityNetwork* newValue);
      void startingPointsChanged();
      void barriersChanged();
      void isAddingBarrierEnabledChanged();
      void isAddingBarrierInProgressChanged();
      void barrierWarningChanged();
      void barrierSymbolChanged();
      void traceConfigurationNamesChanged();
      void traceConfigurationsLoaded(const QString& errorMessage);
      void selectedTraceConfigurationChanged();
      void isTraceInProgressChanged();
      void traceSummaryChanged();
      void traceExtentChanged();
      void isAddingStartingPointEnabledChanged();
      void isAddingStartingPointInProgressChanged();
      void startingPointWarningChanged();
      void startingPointSymbolChanged();
      void isInsufficientStartingPointsChanged();
      void isAboveMinimumStartingPointChanged();
      void isResetResultsEnabledChanged();

    private slots:
      void invalidateTrace();
      void onTraceCompleted(quint64 request);
      void onSelectedUtilityNetworkError(const Esri::ArcGISRuntime::ErrorException& e);
      void onFeaturesForElementsCompleted();

    protected:
      void handleArcGISAuthenticationChallenge(Authentication::ArcGISAuthenticationChallenge* challenge) override;

    private:
      // Identify combines candidate results with std::max, so higher-priority outcomes must come last.
      enum class SelectionResult
      {
        Empty,
        Failed,
        Invalid,
        Duplicate,
        Added
      };

      enum class SelectionMode
      {
        None,
        StartingPoint,
        Barrier
      };

      struct TraceLocations
      {
        TraceLocations(UtilityNetworkTraceLocationsModel* locationsModel, Symbol* markerSymbol, QObject* parent);
        bool removeAt(int index);
        void clear();

        UtilityNetworkTraceLocationsModel* model;
        GraphicsOverlay* overlay;
        Symbol* marker;
      };

      quint64 resetTraceConfigurations(bool loading = false);
      void zoomToTraceLocation(const TraceLocations& locations, int index);
      SelectionResult addTraceLocation(const TraceLocations& locations, ArcGISFeature* identifiedFeature, const Point& mapPoint);
      SelectionResult addStartingPoint(ArcGISFeature* identifiedFeature, const Point& mapPoint);
      SelectionResult processSelectionCandidates(const QList<IdentifyLayerResult*>& results, const Point& mapPoint, quint64 request);
      void finishSelection(SelectionResult result);
      void setStartingPointWarning(const QString& warning);
      void setSelectionMode(SelectionMode mode);
      void setBarrierWarning(const QString& warning);
      void setIsAddingBarrierInProgress(bool inProgress);
      void setupUtilityNetworks();
      void applyStartingPointWarnings();
      void appendTraceWarnings(const QStringList& warnings);
      void updateTraceExtent(const Envelope& featureExtent = {});
      void clearTraceExtent();
      void appendTraceGeometry(const Geometry& geometry, Symbol* symbol);

      QObject* m_geoView = nullptr;
      TraceLocations m_startingPoints;
      Symbol* m_defaultBarrierSymbol;
      TraceLocations m_barriers;
      QMetaObject::Connection m_barrierSymbolDestroyed;
      UtilityNetwork* m_selectedUtilityNetwork = nullptr;
      QStringList m_traceConfigurationNames;
      QList<UtilityNamedTraceConfiguration*> m_traceConfigurations;
      UtilityNamedTraceConfiguration* m_selectedTraceConfiguration = nullptr;
      UtilityNetworkFunctionTraceResultsModel* m_functionResults;
      UtilityTraceResultListModel* m_traceResults = nullptr;
      bool m_isTraceInProgress = false;
      qsizetype m_traceElementCount = 0;
      Envelope m_traceExtent;
      QVariantList m_traceElementGroups;
      QString m_traceError;
      QStringList m_traceWarnings;
      SelectionMode m_selectionMode = SelectionMode::None;
      bool m_isAddingBarrierInProgress = false;
      QString m_barrierWarning;
      bool m_isAddingStartingPointInProgress = false; // if so, it's processing selected points on the map to be starting points
      quint64 m_selectionRequest = 0;
      quint64 m_traceRequest = 0;
      quint64 m_configurationRequest = 0;
      bool m_loadingConfigurations = false;
      QString m_startingPointWarning;
      bool m_isInsufficientStartingPoints = true; // during initialization, it cannot be sufficient
      bool m_isAboveMinimumStartingPoint = false; // during initialization, it cannot be more than minimum
      bool m_isResetResultsEnabled = false;
      UtilityTraceParameters* m_utilityTraceParameters = nullptr;
      GraphicsOverlay* m_resultsGraphicsOverlay = nullptr;

      // these won't get refreshed in refresh() because they shouldn't change
      SimpleMarkerSymbol* m_resultPointSymbol = nullptr;
      SimpleLineSymbol* m_resultLineSymbol = nullptr;
      SimpleFillSymbol* m_resultFillSymbol = nullptr;
    };

  } // namespace Toolkit
} // namespace Esri::ArcGISRuntime

#endif // ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACECONTROLLER_H
