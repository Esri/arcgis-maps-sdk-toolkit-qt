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
