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
    // Switching modes preserves the selected terminal or fraction along the edge.
    bool m_useAsFilterBarrier = false;
  };
} // namespace Esri::ArcGISRuntime::Toolkit

#endif
