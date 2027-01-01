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
#ifndef ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACEBARRIERSMODEL_H
#define ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACEBARRIERSMODEL_H

// Other headers
#include "UtilityNetworkTraceLocationsModel.h"

namespace Esri::ArcGISRuntime::Toolkit
{
  class UtilityNetworkTraceBarriersModel final : public UtilityNetworkTraceLocationsModel
  {
    Q_OBJECT

  public:
    explicit UtilityNetworkTraceBarriersModel(QObject* parent = nullptr);

    enum BarrierRoles
    {
      UseAsFilterBarrierRole = AssetPopupRole + 1
    };

    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role) override;
    QHash<int, QByteArray> roleNames() const override;

    // Each row contributes to exactly one of the two UtilityTraceParameters lists.
    QList<UtilityElement*> barriers() const;
    QList<UtilityElement*> filterBarriers() const;

  private:
    UtilityNetworkTraceLocation* createLocation(UtilityElement* element, Graphic* graphic, Symbol* symbol, const Envelope& extent) override;
    QList<UtilityElement*> barrierElements(bool useAsFilterBarrier) const;
  };
} // namespace Esri::ArcGISRuntime::Toolkit

#endif
