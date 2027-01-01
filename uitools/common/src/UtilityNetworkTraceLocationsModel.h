/*******************************************************************************
 *  Copyright 2012-2026 Esri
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
#ifndef ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACELOCATIONSMODEL_H
#define ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACELOCATIONSMODEL_H

// Qt headers
#include <QAbstractListModel>

// STL headers
#include <Point.h>

namespace Esri::ArcGISRuntime
{
  class ArcGISFeature;
  class Graphic;
  class Popup;
  class Symbol;
  class UtilityElement;
  class Envelope;
} // namespace Esri::ArcGISRuntime

namespace Esri::ArcGISRuntime::Toolkit
{
  class UtilityNetworkTraceLocation;

  class UtilityNetworkTraceLocationsModel : public QAbstractListModel
  {
    Q_OBJECT

  public:
    enum LocationRoles
    {
      SourceNameRole = Qt::UserRole + 1,
      GroupNameRole = Qt::UserRole + 2,
      HasFractionAlongEdgeRole = Qt::UserRole + 3,
      FractionAlongEdgeRole = Qt::UserRole + 4,
      HasMultipleTerminalsRole = Qt::UserRole + 5,
      MultipleTerminalNamesRole = Qt::UserRole + 6,
      SelectedTerminalIndexRole = Qt::UserRole + 7,
      FeatureSwatchRole = Qt::UserRole + 8,
      AssetPopupRole = Qt::UserRole + 9
    };

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role) override;
    QHash<int, QByteArray> roleNames() const override;

    void addLocation(UtilityElement* element, Graphic* graphic, Symbol* symbol, const Envelope& extent, ArcGISFeature* feature);
    QList<UtilityElement*> utilityElements() const;
    void clear();
    bool doesItemAlreadyExist(UtilityElement* utilityElement) const;
    void removeAt(int index);
    Graphic* selectionGraphicAt(int index) const;
    Point pointAt(int index);
    int size() const;

  protected:
    explicit UtilityNetworkTraceLocationsModel(QObject* parent);
    UtilityNetworkTraceLocation* locationAt(int row) const;

    // Existing starting points retain their parent. Only locations parented to the model are deleted on removal.
    void appendLocation(UtilityNetworkTraceLocation* location, ArcGISFeature* feature);

  private:
    virtual UtilityNetworkTraceLocation* createLocation(UtilityElement* element, Graphic* graphic, Symbol* symbol, const Envelope& extent) = 0;

    struct TraceLocationRow
    {
      UtilityNetworkTraceLocation* point;
      Popup* popup;
      QString swatch;
    };

    QList<TraceLocationRow> m_data;
  };
} // namespace Esri::ArcGISRuntime::Toolkit

#endif
