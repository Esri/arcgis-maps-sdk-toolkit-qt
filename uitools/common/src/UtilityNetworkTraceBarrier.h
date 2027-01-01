#ifndef ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACEBARRIER_H
#define ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACEBARRIER_H

// Other headers
#include "UtilityNetworkTraceLocation.h"

namespace Esri::ArcGISRuntime::Toolkit
{
  class UtilityNetworkTraceBarrier : public UtilityNetworkTraceLocation
  {
    Q_OBJECT

  public:
    UtilityNetworkTraceBarrier(UtilityElement* element, Graphic* graphic, Symbol* symbol, const Envelope& extent, QObject* parent) :
      UtilityNetworkTraceLocation(element, graphic, symbol, extent, parent)
    {
    }

    bool useAsFilterBarrier() const
    {
      return m_useAsFilterBarrier;
    }

    void setUseAsFilterBarrier(bool enabled)
    {
      m_useAsFilterBarrier = enabled;
    }

  private:
    bool m_useAsFilterBarrier = false;
  };
} // namespace Esri::ArcGISRuntime::Toolkit

#endif
