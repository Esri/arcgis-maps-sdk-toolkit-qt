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

#ifndef WIDGETUITOOLSEXAMPLES_H
#define WIDGETUITOOLSEXAMPLES_H

// Qt headers
#include <QMainWindow>

namespace Esri::ArcGISRuntime
{
  class Map;
  class MapViewWidget;
} // namespace Esri::ArcGISRuntime

class WidgetUitoolsExamples : public QMainWindow
{
  Q_OBJECT

public:
  explicit WidgetUitoolsExamples(QWidget* parent = nullptr);
  ~WidgetUitoolsExamples() override;

private:
  Esri::ArcGISRuntime::Map* m_map = nullptr;
  Esri::ArcGISRuntime::MapViewWidget* m_mapWidget = nullptr;
};

#endif
