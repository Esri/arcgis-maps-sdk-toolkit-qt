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
    QList<UtilityElement*> barriers() const;
    QList<UtilityElement*> filterBarriers() const;

  private:
    UtilityNetworkTraceLocation* createLocation(UtilityElement* element, Graphic* graphic, Symbol* symbol, const Envelope& extent) override;
    QList<UtilityElement*> barrierElements(bool useAsFilterBarrier) const;
  };
} // namespace Esri::ArcGISRuntime::Toolkit

#endif
