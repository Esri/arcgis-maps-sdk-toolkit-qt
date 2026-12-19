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
#include <QFont>
#include <QGridLayout>
#include <QLabel>
#include <QListView>
#include <QPalette>
#include <QVBoxLayout>

// std headers
#include <algorithm>

// Other headers
#include "Esri/ArcGISRuntime/Toolkit/BookmarksView.h"

using namespace Esri::ArcGISRuntime;

BookmarksViewDemo::BookmarksViewDemo(QWidget* parent) :
  QWidget(parent)
{
  auto* map = new Map(new PortalItem(QStringLiteral("16f1b8ba37b44dc3884afc8d5f454dd2"), this), this);
  auto* view = new MapViewWidget(this);
  view->setAccessibleName(tr("Bookmarks demo map"));
  view->setMinimumSize(320, 300);

  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);

  // Keep the opaque native panel beside the paint-on-screen view, not inside it.
  auto* bookmarkPanel = new QWidget(this);
  bookmarkPanel->setObjectName(QStringLiteral("bookmarksPanel"));
  bookmarkPanel->setAttribute(Qt::WA_NativeWindow);
  bookmarkPanel->setBackgroundRole(QPalette::Base);
  bookmarkPanel->setAutoFillBackground(true);
  bookmarkPanel->setFixedWidth(292);

  auto* panelLayout = new QVBoxLayout(bookmarkPanel);
  panelLayout->setContentsMargins(6, 6, 6, 6);

  auto* bookmarks = new Toolkit::BookmarksView(bookmarkPanel);
  bookmarks->setObjectName(QStringLiteral("bookmarksView"));
  bookmarks->setAccessibleName(tr("Bookmarks"));
  bookmarks->setAutoFillBackground(true);
  bookmarks->setFixedSize(280, 40);
  bookmarks->setGeoViewWidget(view);
  panelLayout->addWidget(bookmarks);

  auto* bookmarkList = bookmarks->findChild<QListView*>();
  QFont bookmarkFont = bookmarkList->font();
  bookmarkFont.setPointSizeF(bookmarkFont.pointSizeF() + 2.0);
  bookmarkList->setFont(bookmarkFont);

  // Fit the loaded rows while limiting how much of the map the panel covers.
  const auto resizeBookmarks = [bookmarkPanel, bookmarks, bookmarkList]()
  {
    bookmarks->layout()->activate();
    bookmarkList->doItemsLayout();

    int height = bookmarkList->frameWidth() * 2;
    for (int row = 0; row < bookmarkList->model()->rowCount(); ++row)
    {
      height += bookmarkList->sizeHintForRow(row);
    }
    bookmarks->setFixedHeight(std::clamp(height, 40, 240));
    bookmarkPanel->setFixedHeight(bookmarks->height() + 12);
  };
  connect(bookmarkList->model(), &QAbstractItemModel::rowsInserted, this, resizeBookmarks);
  connect(bookmarkList->model(), &QAbstractItemModel::rowsRemoved, this, resizeBookmarks);
  connect(bookmarkList->model(), &QAbstractItemModel::modelReset, this, resizeBookmarks);
  connect(bookmarkList->model(), &QAbstractItemModel::dataChanged, this, resizeBookmarks);
  resizeBookmarks();

  auto* status = new QLabel(tr("Loading bookmarks..."), this);
  status->setObjectName(QStringLiteral("bookmarksStatus"));
  status->setWordWrap(true);

  connect(map, &Map::doneLoading, this, [map, status](const Error& error)
  {
    status->setText(error.isEmpty() ? tr("%1 bookmarks, %2 operational layers").arg(map->bookmarks()->size()).arg(map->operationalLayers()->size()) :
                                      tr("Load error: %1").arg(error.message()));
  });

  auto* mapLayout = new QGridLayout;
  mapLayout->setContentsMargins(0, 0, 0, 0);
  mapLayout->addWidget(view, 0, 0);

  auto* overlayLayout = new QVBoxLayout;
  overlayLayout->setContentsMargins(10, 10, 10, 10);
  overlayLayout->addWidget(bookmarkPanel, 0, Qt::AlignLeft | Qt::AlignTop);
  overlayLayout->addStretch();
  mapLayout->addLayout(overlayLayout, 0, 0);

  layout->addLayout(mapLayout, 1);
  layout->addWidget(status);

  bookmarkPanel->raise();
  view->setMap(map);
}
