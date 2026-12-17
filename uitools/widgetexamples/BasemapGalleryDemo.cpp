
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

#include "BasemapGalleryDemo.h"

// C++ API headers
#include "Basemap.h"
#include "Error.h"
#include "LocalSceneViewWidget.h"
#include "Map.h"
#include "MapTypes.h"
#include "MapViewWidget.h"
#include "Portal.h"
#include "Scene.h"
#include "SceneViewTypes.h"
#include "SceneViewWidget.h"

// Qt headers
#include <QLabel>
#include <QListView>
#include <QSplitter>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>
#include <QTabWidget>
#include <QVBoxLayout>

// Other headers
#include "BasemapGalleryController.h"
#include "Esri/ArcGISRuntime/Toolkit/BasemapGallery.h"
#include "GenericListModel.h"

using namespace Esri::ArcGISRuntime;

namespace
{
  class BasemapThumbnailDelegate final : public QStyledItemDelegate
  {
  public:
    using QStyledItemDelegate::QStyledItemDelegate;

  protected:
    void initStyleOption(QStyleOptionViewItem* option, const QModelIndex& index) const override
    {
      QStyledItemDelegate::initStyleOption(option, index);
      option->decorationSize = option->decorationSize.scaled(QSize(80, 54), Qt::KeepAspectRatio);
    }
  };
} // namespace

BasemapGalleryDemo::BasemapGalleryDemo(QWidget* parent) :
  QWidget(parent)
{
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  auto* views = new QTabWidget(this);
  views->setObjectName(QStringLiteral("basemapGalleryViews"));
  views->setAccessibleName(tr("View mode"));
  views->addTab(new QWidget(views), tr("Map"));
  views->addTab(new QWidget(views), tr("Global Scene"));
  views->addTab(new QWidget(views), tr("Local Scene"));
  layout->addWidget(views);

  const auto initializePage = [this, views](int index)
  {
    QWidget* page = views->widget(index);
    if (!page || page->layout())
    {
      return;
    }

    if (index == 0)
    {
      auto* view = new MapViewWidget(page);
      view->setAccessibleName(tr("Basemap Gallery demo map"));
      auto* map = new Map(BasemapStyle::ArcGISStreets, view);
      view->setMap(map);
      initializeView(view, map, page);
    }
    else if (index == 1)
    {
      auto* view = new SceneViewWidget(page);
      view->setAccessibleName(tr("Basemap Gallery demo global scene"));
      auto* scene = new Scene(SceneViewingMode::Global, BasemapStyle::ArcGISStreets, view);
      view->setArcGISScene(scene);
      initializeView(view, scene, page);
    }
    else
    {
      auto* view = new LocalSceneViewWidget(page);
      view->setAccessibleName(tr("Basemap Gallery demo local scene"));
      auto* scene = new Scene(SceneViewingMode::Local, BasemapStyle::ArcGISStreets, view);
      view->setArcGISScene(scene);
      initializeView(view, scene, page);
    }
  };
  connect(views, &QTabWidget::currentChanged, this, initializePage);
  initializePage(views->currentIndex());
}

template<typename View, typename Model>
void BasemapGalleryDemo::initializeView(View* view, Model* model, QWidget* page)
{
  view->setMinimumSize(320, 240);
  auto* layout = new QVBoxLayout(page);
  auto* splitter = new QSplitter(Qt::Horizontal, page);
  splitter->setChildrenCollapsible(false);
  auto* galleryPanel = new QWidget(splitter);
  auto* galleryLayout = new QVBoxLayout(galleryPanel);
  galleryLayout->setContentsMargins(0, 0, 0, 0);
  auto* gallery = new Toolkit::BasemapGallery(model, galleryPanel);
  gallery->setObjectName(QStringLiteral("basemapGallery"));
  gallery->setAccessibleName(tr("Available basemaps"));
  gallery->setMinimumWidth(180);
  auto* listView = gallery->findChild<QListView*>();
  if (listView)
  {
    listView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    listView->setResizeMode(QListView::Adjust);
    listView->setWordWrap(false);
    listView->setSpacing(4);
    listView->setItemDelegate(new BasemapThumbnailDelegate(listView));
  }
  auto* galleryStatus = new QLabel(tr("Loading basemaps..."), galleryPanel);
  galleryStatus->setWordWrap(true);
  galleryStatus->setObjectName(QStringLiteral("galleryStatus"));
  galleryLayout->addWidget(gallery, 1);
  galleryLayout->addWidget(galleryStatus);
  splitter->addWidget(view);
  splitter->setStretchFactor(0, 0);
  splitter->setStretchFactor(1, 1);
  splitter->setSizes(QList<int>{220, 560});

  auto* modelStatus = new QLabel(page);
  modelStatus->setObjectName(QStringLiteral("basemapStatus"));
  modelStatus->setWordWrap(true);
  auto* controller = gallery->controller();
  connect(controller, &Toolkit::BasemapGalleryController::basemapsChanged, page, [controller, galleryStatus]()
  {
    const int count = controller->gallery()->rowCount();
    galleryStatus->setText(count > 0 ? tr("%1 basemaps").arg(count) : tr("No basemaps available."));
  });
  connect(controller->portal(), &Portal::doneLoading, page, [galleryStatus](const Error& error)
  {
    if (!error.isEmpty())
    {
      galleryStatus->setText(tr("Portal error: %1").arg(error.message()));
    }
  });

  const auto watchBasemap = [model, modelStatus, page]()
  {
    Basemap* basemap = model->basemap();
    modelStatus->setText(tr("Loading basemap..."));
    if (!basemap)
    {
      modelStatus->setText(tr("No basemap selected."));
      return;
    }
    const auto updateStatus = [model, modelStatus, basemap]()
    {
      if (model->basemap() != basemap)
      {
        return;
      }
      const Error error = basemap->loadError();
      if (!error.isEmpty())
      {
        modelStatus->setText(tr("Basemap error: %1").arg(error.message()));
      }
      else if (basemap->loadStatus() == LoadStatus::Loaded)
      {
        modelStatus->clear();
      }
    };
    connect(basemap, &Basemap::doneLoading, page, updateStatus);
    updateStatus();
  };
  connect(model, &Model::basemapChanged, page, watchBasemap);
  watchBasemap();
  layout->addWidget(splitter, 1);
  layout->addWidget(modelStatus);
}
