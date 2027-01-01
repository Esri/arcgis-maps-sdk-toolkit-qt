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
#include "UtilityNetworkTraceBarriersModel.h"

// Other headers
#include "UtilityNetworkTraceBarrier.h"

namespace Esri::ArcGISRuntime::Toolkit
{
  UtilityNetworkTraceBarriersModel::UtilityNetworkTraceBarriersModel(QObject* parent) :
    UtilityNetworkTraceLocationsModel(parent)
  {
  }

  UtilityNetworkTraceLocation* UtilityNetworkTraceBarriersModel::createLocation(UtilityElement* element,
                                                                                Graphic* graphic,
                                                                                Symbol* symbol,
                                                                                const Envelope& extent)
  {
    return new UtilityNetworkTraceBarrier(element, graphic, symbol, extent, this);
  }

  QVariant UtilityNetworkTraceBarriersModel::data(const QModelIndex& index, int role) const
  {
    if (role != UseAsFilterBarrierRole)
    {
      return UtilityNetworkTraceLocationsModel::data(index, role);
    }
    const auto* barrier = qobject_cast<const UtilityNetworkTraceBarrier*>(locationAt(index.row()));
    return barrier ? QVariant(barrier->useAsFilterBarrier()) : QVariant{};
  }

  bool UtilityNetworkTraceBarriersModel::setData(const QModelIndex& index, const QVariant& value, int role)
  {
    if (role != UseAsFilterBarrierRole)
    {
      return UtilityNetworkTraceLocationsModel::setData(index, value, role);
    }
    auto* barrier = qobject_cast<UtilityNetworkTraceBarrier*>(locationAt(index.row()));
    if (!barrier || value.metaType().id() != QMetaType::Bool)
    {
      return false;
    }
    if (barrier->useAsFilterBarrier() != value.toBool())
    {
      barrier->setUseAsFilterBarrier(value.toBool());
      emit dataChanged(index, index, {role});
    }
    return true;
  }

  QHash<int, QByteArray> UtilityNetworkTraceBarriersModel::roleNames() const
  {
    auto roles = UtilityNetworkTraceLocationsModel::roleNames();
    roles.insert(UseAsFilterBarrierRole, "useAsFilterBarrier");
    return roles;
  }

  QList<UtilityElement*> UtilityNetworkTraceBarriersModel::barriers() const
  {
    return barrierElements(false);
  }

  QList<UtilityElement*> UtilityNetworkTraceBarriersModel::filterBarriers() const
  {
    return barrierElements(true);
  }

  QList<UtilityElement*> UtilityNetworkTraceBarriersModel::barrierElements(bool useAsFilterBarrier) const
  {
    QList<UtilityElement*> elements;
    for (int row = 0; row < rowCount(); ++row)
    {
      const auto* barrier = qobject_cast<const UtilityNetworkTraceBarrier*>(locationAt(row));
      if (barrier && barrier->useAsFilterBarrier() == useAsFilterBarrier)
      {
        elements.append(barrier->utilityElement());
      }
    }
    return elements;
  }
} // namespace Esri::ArcGISRuntime::Toolkit
