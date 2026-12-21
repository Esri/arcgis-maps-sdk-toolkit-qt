/*******************************************************************************
 *  Copyright 2026 Esri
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

#ifndef WIDGETUITOOLSEXAMPLES_COORDINATECONVERSIONDEMO_H
#define WIDGETUITOOLSEXAMPLES_COORDINATECONVERSIONDEMO_H

// Qt headers
#include <QWidget>

class QTabWidget;

namespace Esri::ArcGISRuntime
{
  class GeoModel;

  namespace Toolkit
  {
    class CoordinateConversion;
  }
} // namespace Esri::ArcGISRuntime

class CoordinateConversionDemo : public QWidget
{
  Q_OBJECT

public:
  explicit CoordinateConversionDemo(QWidget* parent = nullptr);

private:
  void initializePage(QTabWidget* views, int index);

  template<typename View>
  void initializeView(View* view, Esri::ArcGISRuntime::GeoModel* model, QWidget* page);

  template<typename View>
  void setupPointFeedback(View* view, Esri::ArcGISRuntime::Toolkit::CoordinateConversion* conversion, QWidget* page);

  template<typename View>
  void setupZoom(View* view, Esri::ArcGISRuntime::Toolkit::CoordinateConversion* conversion, QWidget* page);
};

#endif
