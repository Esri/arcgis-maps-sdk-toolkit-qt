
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

#include "BookmarksViewDemo.h"

// C++ API headers
#include "BookmarkListModel.h"
#include "Error.h"
#include "LayerListModel.h"
#include "Map.h"
#include "MapViewWidget.h"
#include "PortalItem.h"

// Qt headers
#include <QLabel>
#include <QSplitter>
#include <QVBoxLayout>

// Other headers
#include "Esri/ArcGISRuntime/Toolkit/BookmarksView.h"

using namespace Esri::ArcGISRuntime;

BookmarksViewDemo::BookmarksViewDemo(QWidget* parent) :
  QWidget(parent)
{
  auto* map = new Map(new PortalItem(QStringLiteral("16f1b8ba37b44dc3884afc8d5f454dd2"), this), this);
  auto* view = new MapViewWidget(this);
  view->setAccessibleName(tr("Bookmarks demo map"));
  view->setMinimumSize(320, 240);
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  auto* splitter = new QSplitter(Qt::Horizontal, this);
  splitter->setChildrenCollapsible(false);
  auto* bookmarks = new Toolkit::BookmarksView(splitter);
  bookmarks->setObjectName(QStringLiteral("bookmarksView"));
  bookmarks->setAccessibleName(tr("Bookmarks"));
  bookmarks->setMinimumWidth(180);
  splitter->addWidget(view);
  bookmarks->setGeoViewWidget(view);
  splitter->setStretchFactor(0, 0);
  splitter->setStretchFactor(1, 1);
  splitter->setSizes(QList<int>{220, 560});
  auto* status = new QLabel(tr("Loading bookmarks..."), this);
  status->setObjectName(QStringLiteral("bookmarksStatus"));
  status->setWordWrap(true);
  connect(map, &Map::doneLoading, this, [map, status](const Error& error)
  {
    status->setText(error.isEmpty() ? tr("%1 bookmarks, %2 operational layers").arg(map->bookmarks()->size()).arg(map->operationalLayers()->size()) :
                                      tr("Load error: %1").arg(error.message()));
  });
  layout->addWidget(splitter, 1);
  layout->addWidget(status);
  view->setMap(map);
}
