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

#ifndef UTILITYNETWORKTRACESTARTINGPOINTSMODEL_H
#define UTILITYNETWORKTRACESTARTINGPOINTSMODEL_H

// Other headers
#include "UtilityNetworkTraceLocationsModel.h"

namespace Esri::ArcGISRuntime
{

  class ArcGISFeature;
  class Popup;
  class UtilityElement;

  namespace Toolkit
  {
    class UtilityNetworkTraceStartingPoint;

    class UtilityNetworkTraceStartingPointsModel : public UtilityNetworkTraceLocationsModel
    {
      Q_OBJECT

    public:
      explicit UtilityNetworkTraceStartingPointsModel(QObject* parent = nullptr);

      using StartingPointRoles = LocationRoles;

      void addStartingPoint(UtilityNetworkTraceStartingPoint* startingPoint, ArcGISFeature* feature = nullptr);

    private:
      UtilityNetworkTraceLocation* createLocation(UtilityElement* element, Graphic* graphic, Symbol* symbol, const Envelope& extent) override;
    };
  } // namespace Toolkit
} // namespace Esri::ArcGISRuntime

#endif // UTILITYNETWORKTRACESTARTINGPOINTSMODEL_H
