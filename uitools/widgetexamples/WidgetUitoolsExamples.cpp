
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

#include "WidgetUitoolsExamples.h"

// C++ API headers
#include "Map.h"
#include "MapTypes.h"
#include "MapViewWidget.h"

// Qt headers
#include <QFont>
#include <QLabel>
#include <QListWidget>
#include <QSplitter>
#include <QStackedWidget>
#include <QStringList>
#include <QVBoxLayout>
#include <QWidget>

// Other headers
#include "BasemapGalleryDemo.h"
#include "BookmarksViewDemo.h"
#include "CoordinateConversionDemo.h"
#include "NorthArrowDemo.h"
#include "OverviewMapDemo.h"

using namespace Esri::ArcGISRuntime;

WidgetUitoolsExamples::WidgetUitoolsExamples(QWidget* parent) :
  QMainWindow(parent)
{
  auto* splitter = new QSplitter(Qt::Horizontal, this);
  splitter->setChildrenCollapsible(false);

  auto* componentList = new QListWidget(splitter);
  componentList->setObjectName(QStringLiteral("componentList"));
  componentList->setAccessibleName(tr("Toolkit components"));
  componentList->setMinimumWidth(180);
  componentList->addItems(
    QStringList{tr("Basemap Gallery"), tr("Bookmarks View"), tr("Coordinate Conversion"), tr("Floor Filter"), tr("North Arrow"), tr("Overview Map")});

  auto* demoArea = new QWidget(splitter);
  auto* demoLayout = new QVBoxLayout(demoArea);
  auto* componentTitle = new QLabel(demoArea);
  componentTitle->setObjectName(QStringLiteral("componentTitle"));
  componentTitle->setWordWrap(true);
  QFont titleFont = componentTitle->font();
  titleFont.setBold(true);
  componentTitle->setFont(titleFont);
  demoLayout->addWidget(componentTitle);

  auto* demoPages = new QStackedWidget(demoArea);
  m_map = new Map(BasemapStyle::ArcGISStreets, this);
  m_mapWidget = new MapViewWidget(demoPages);
  m_mapWidget->setAccessibleName(tr("Demo map"));
  m_mapWidget->setMap(m_map);
  demoPages->addWidget(m_mapWidget);
  demoLayout->addWidget(demoPages, 1);

  splitter->setStretchFactor(0, 0);
  splitter->setStretchFactor(1, 1);
  splitter->setSizes(QList<int>{220, 780});
  setCentralWidget(splitter);
  resize(1000, 700);

  connect(componentList, &QListWidget::currentItemChanged, this, [this, componentList, componentTitle, demoPages](QListWidgetItem* current)
  {
    if (!current)
    {
      return;
    }

    const QString componentName = current->text();
    componentTitle->setText(componentName);
    setWindowTitle(tr("%1 - Widget Uitools Examples").arg(componentName));

    int pageIndex = current->data(Qt::UserRole).toInt();
    if (pageIndex == 0)
    {
      QWidget* demo = nullptr;
      const int row = componentList->row(current);
      if (row == 0)
      {
        demo = new BasemapGalleryDemo(demoPages);
      }
      else if (row == 1)
      {
        demo = new BookmarksViewDemo(demoPages);
      }
      else if (row == 2)
      {
        demo = new CoordinateConversionDemo(demoPages);
      }
      else if (row == 4)
      {
        demo = new NorthArrowDemo(demoPages);
      }
      else if (row == 5)
      {
        demo = new OverviewMapDemo(demoPages);
      }
      if (demo)
      {
        pageIndex = demoPages->addWidget(demo);
        current->setData(Qt::UserRole, pageIndex);
      }
    }
    demoPages->setCurrentIndex(pageIndex);
  });
  componentList->setCurrentRow(0);
}

WidgetUitoolsExamples::~WidgetUitoolsExamples() = default;
