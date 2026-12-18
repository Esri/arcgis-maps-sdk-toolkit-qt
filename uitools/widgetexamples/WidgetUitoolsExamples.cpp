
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
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QSplitter>
#include <QStackedWidget>
#include <QStringList>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

// Other headers
#include "BasemapGalleryDemo.h"
#include "BookmarksViewDemo.h"
#include "CoordinateConversionDemo.h"
#include "FloorFilterDemo.h"
#include "NorthArrowDemo.h"
#include "OverviewMapDemo.h"

using namespace Esri::ArcGISRuntime;

WidgetUitoolsExamples::WidgetUitoolsExamples(QWidget* parent) :
  QMainWindow(parent)
{
  auto* shell = new QWidget(this);
  auto* shellLayout = new QVBoxLayout(shell);
  auto* headingLayout = new QHBoxLayout;
  auto* splitter = new QSplitter(Qt::Horizontal, shell);
  splitter->setChildrenCollapsible(false);
  auto* componentList = new QListWidget(splitter);
  componentList->setObjectName(QStringLiteral("componentList"));
  componentList->setAccessibleName(tr("Examples"));
  componentList->setMinimumWidth(240);
  componentList->addItems(
    QStringList{tr("Basemap Gallery"), tr("Bookmarks View"), tr("Coordinate Conversion"), tr("Floor Filter"), tr("North Arrow"), tr("Overview Map")});
  for (int row = 0; row < componentList->count(); ++row)
  {
    componentList->item(row)->setSizeHint(QSize(0, qMax(40, componentList->fontMetrics().height() + 16)));
  }

  auto* demoArea = new QWidget(splitter);
  auto* demoLayout = new QVBoxLayout(demoArea);
  demoLayout->setContentsMargins(0, 0, 0, 0);
  auto* examplesButton = new QToolButton(shell);
  examplesButton->setObjectName(QStringLiteral("componentListToggle"));
  examplesButton->setText(tr("Hide examples"));
  examplesButton->setAccessibleName(tr("Hide examples"));
  examplesButton->setToolTip(tr("Hide examples"));
  examplesButton->setCheckable(true);
  examplesButton->setChecked(true);
  examplesButton->setFocusPolicy(Qt::StrongFocus);
  examplesButton->setFixedSize(36, 36);
  examplesButton->setIconSize(QSize(20, 20));
  examplesButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
  const auto updateToggleIcon = [examplesButton](bool visible)
  {
    const QIcon source(visible ? QStringLiteral(":/Esri/ArcGISRuntime/Toolkit/chevrons-left.svg") :
                                 QStringLiteral(":/Esri/ArcGISRuntime/Toolkit/chevrons-right.svg"));
    QPixmap pixmap = source.pixmap(examplesButton->iconSize(), examplesButton->devicePixelRatioF());
    QPainter painter(&pixmap);
    painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    painter.fillRect(pixmap.rect(), examplesButton->palette().color(QPalette::ButtonText));
    painter.end();
    examplesButton->setIcon(QIcon(pixmap));
  };
  updateToggleIcon(true);
  headingLayout->addWidget(examplesButton, 0, Qt::AlignVCenter);
  auto* examplesTitle = new QLabel(tr("Examples"), shell);
  headingLayout->addWidget(examplesTitle, 0, Qt::AlignVCenter);
  headingLayout->addSpacing(16);
  auto* componentTitle = new QLabel(shell);
  componentTitle->setObjectName(QStringLiteral("componentTitle"));
  componentTitle->setWordWrap(true);
  QFont titleFont = componentTitle->font();
  titleFont.setBold(true);
  componentTitle->setFont(titleFont);
  headingLayout->addWidget(componentTitle, 1, Qt::AlignVCenter);
  shellLayout->addLayout(headingLayout);
  shellLayout->addWidget(splitter, 1);

  auto* demoPages = new QStackedWidget(demoArea);
  m_map = new Map(BasemapStyle::ArcGISStreets, this);
  m_mapWidget = new MapViewWidget(demoPages);
  m_mapWidget->setAccessibleName(tr("Demo map"));
  m_mapWidget->setMap(m_map);
  demoPages->addWidget(m_mapWidget);
  demoLayout->addWidget(demoPages, 1);

  splitter->setStretchFactor(0, 0);
  splitter->setStretchFactor(1, 1);
  setCentralWidget(shell);
  resize(1000, 700);
  splitter->setSizes(QList<int>{240, 760});

  connect(examplesButton, &QToolButton::toggled, this,
          [splitter, componentList, examplesButton, updateToggleIcon, savedWidth = 240](bool visible) mutable
  {
    if (visible)
    {
      componentList->show();
      splitter->setSizes(QList<int>{savedWidth, qMax(0, splitter->width() - savedWidth - splitter->handleWidth())});
    }
    else
    {
      savedWidth = splitter->sizes().first();
      componentList->hide();
    }
    const QString label = visible ? tr("Hide examples") : tr("Show examples");
    examplesButton->setText(label);
    examplesButton->setAccessibleName(label);
    examplesButton->setToolTip(label);
    updateToggleIcon(visible);
  });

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
      else if (row == 3)
      {
        demo = new FloorFilterDemo(demoPages);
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
