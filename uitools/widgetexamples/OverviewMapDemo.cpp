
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

#include "OverviewMapDemo.h"

// C++ API headers
#include "Error.h"
#include "GeoModel.h"
#include "LocalSceneViewWidget.h"
#include "Map.h"
#include "MapTypes.h"
#include "MapViewWidget.h"
#include "Scene.h"
#include "SceneViewTypes.h"
#include "SceneViewWidget.h"

// Qt headers
#include <QLabel>
#include <QTabWidget>
#include <QVBoxLayout>

// Other headers
#include "Esri/ArcGISRuntime/Toolkit/OverviewMap.h"

using namespace Esri::ArcGISRuntime;

OverviewMapDemo::OverviewMapDemo(QWidget* parent) :
  QWidget(parent)
{
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);

  auto* views = new QTabWidget(this);
  views->setObjectName(QStringLiteral("overviewMapViews"));
  views->setAccessibleName(tr("View mode"));
  views->addTab(new QWidget(views), tr("Map"));
  views->addTab(new QWidget(views), tr("Global Scene"));
  views->addTab(new QWidget(views), tr("Local Scene"));
  layout->addWidget(views);

  const auto initializeView = [](auto* view, GeoModel* model, QWidget* page)
  {
    view->setObjectName(QStringLiteral("overviewMapMainView"));
    view->setMinimumSize(320, 240);
    auto* pageLayout = new QVBoxLayout(page);

    // The overview follows the main view while remaining anchored in its corner.
    auto* overview = new Toolkit::OverviewMap(view);
    overview->setObjectName(QStringLiteral("overviewMap"));
    overview->setAccessibleName(tr("Overview map"));
    overview->setFixedSize(300, 200);
    auto* overlayLayout = new QVBoxLayout(view);
    overlayLayout->setContentsMargins(10, 10, 10, 10);
    overlayLayout->addWidget(overview, 0, Qt::AlignLeft | Qt::AlignTop);
    overlayLayout->addStretch();
    overview->setGeoViewWidget(view);
    overview->raise();

    auto* status = new QLabel(tr("Loading basemap..."), page);
    status->setObjectName(QStringLiteral("overviewMapStatus"));
    status->setWordWrap(true);

    connect(model, &GeoModel::doneLoading, page, [status](const Error& error)
    {
      status->setText(error.isEmpty() ? QString{} : tr("Load error: %1").arg(error.message()));
      status->setVisible(!error.isEmpty());
    });

    pageLayout->addWidget(view, 1);
    pageLayout->addWidget(status);
  };

  // Create each native view only when its tab is first selected.
  const auto initializePage = [views, initializeView](int index)
  {
    QWidget* page = views->widget(index);
    if (!page || page->layout())
    {
      return;
    }

    if (index == 0)
    {
      auto* view = new MapViewWidget(page);
      view->setAccessibleName(tr("Overview demo map"));
      auto* map = new Map(BasemapStyle::ArcGISCommunity, view);
      view->setMap(map);
      initializeView(view, map, page);
    }
    else if (index == 1)
    {
      auto* view = new SceneViewWidget(page);
      view->setAccessibleName(tr("Overview demo global scene"));
      auto* scene = new Scene(SceneViewingMode::Global, BasemapStyle::ArcGISCommunity, view);
      view->setArcGISScene(scene);
      initializeView(view, scene, page);
    }
    else
    {
      auto* view = new LocalSceneViewWidget(page);
      view->setAccessibleName(tr("Overview demo local scene"));
      auto* scene = new Scene(SceneViewingMode::Local, BasemapStyle::ArcGISCommunity, view);
      view->setArcGISScene(scene);
      initializeView(view, scene, page);
    }
  };
  connect(views, &QTabWidget::currentChanged, this, initializePage);
  initializePage(0);
}
