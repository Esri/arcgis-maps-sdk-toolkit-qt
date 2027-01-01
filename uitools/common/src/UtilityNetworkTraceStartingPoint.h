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
#ifndef ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACESTARTINGPOINT_H
#define ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACESTARTINGPOINT_H

// Other headers
#include "UtilityNetworkTraceLocation.h"

namespace Esri::ArcGISRuntime::Toolkit
{

  class UtilityNetworkTraceStartingPoint : public UtilityNetworkTraceLocation
  {
    Q_OBJECT

  public:
    Q_INVOKABLE explicit UtilityNetworkTraceStartingPoint(QObject* parent = nullptr);
    Q_INVOKABLE UtilityNetworkTraceStartingPoint(Esri::ArcGISRuntime::UtilityElement* utilityElement,
                                                 Esri::ArcGISRuntime::Graphic* selectionGraphic,
                                                 Esri::ArcGISRuntime::Symbol* featureSymbol,
                                                 Esri::ArcGISRuntime::Envelope extent,
                                                 QObject* parent = nullptr);
    ~UtilityNetworkTraceStartingPoint() override;
  };

} // namespace Esri::ArcGISRuntime::Toolkit

#endif // ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACESTARTINGPOINT_H
