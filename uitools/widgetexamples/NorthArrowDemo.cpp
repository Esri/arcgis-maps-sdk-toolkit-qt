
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

#include "NorthArrowDemo.h"

// C++ API headers
#include "LocalSceneViewWidget.h"
#include "Map.h"
#include "MapTypes.h"
#include "MapViewWidget.h"
#include "Scene.h"
#include "SceneViewTypes.h"
#include "SceneViewWidget.h"

// Qt headers
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyle>
#include <QTabWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtMath>

// Other headers
#include "Esri/ArcGISRuntime/Toolkit/NorthArrow.h"
#include "NorthArrowController.h"

using namespace Esri::ArcGISRuntime;

NorthArrowDemo::NorthArrowDemo(QWidget* parent) :
  QWidget(parent)
{
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);

  auto* views = new QTabWidget(this);
  views->setObjectName(QStringLiteral("northArrowViews"));
  views->setAccessibleName(tr("View mode"));
  views->addTab(new QWidget(views), tr("Map"));
  views->addTab(new QWidget(views), tr("Global Scene"));
  views->addTab(new QWidget(views), tr("Local Scene"));
  layout->addWidget(views);

  // Create each native view only when its tab is first selected.
  connect(views, &QTabWidget::currentChanged, this, [this, views](int index)
  {
    initializeGeoViewForTab(views, index);
  });
  initializeGeoViewForTab(views, views->currentIndex());
}

void NorthArrowDemo::initializeGeoViewForTab(QTabWidget* views, int index)
{
  QWidget* page = views->widget(index);
  if (!page || page->layout())
  {
    return;
  }

  if (index == 0)
  {
    auto* view = new MapViewWidget(page);
    view->setAccessibleName(tr("North Arrow demo map"));
    view->setMap(new Map(BasemapStyle::ArcGISStreets, view));
    initializeView(view, page);
  }
  else if (index == 1)
  {
    auto* view = new SceneViewWidget(page);
    view->setAccessibleName(tr("North Arrow demo global scene"));
    view->setArcGISScene(new Scene(SceneViewingMode::Global, BasemapStyle::ArcGISStreets, view));
    initializeView(view, page);
  }
  else
  {
    auto* view = new LocalSceneViewWidget(page);
    view->setAccessibleName(tr("North Arrow demo local scene"));
    view->setArcGISScene(new Scene(SceneViewingMode::Local, BasemapStyle::ArcGISStreets, view));
    initializeView(view, page);
  }
}

template<typename View>
void NorthArrowDemo::initializeView(View* view, QWidget* page)
{
  view->setMinimumSize(320, 240);
  auto* layout = new QVBoxLayout(page);

  auto* controls = new QHBoxLayout();

  auto* northArrow = new Toolkit::NorthArrow(page);
  northArrow->setObjectName(QStringLiteral("northArrow"));
  northArrow->setFixedSize(48, 48);
  northArrow->setPixmap(QPixmap(QStringLiteral(":/Esri/ArcGISRuntime/Toolkit/compass.svg")));
  northArrow->setAccessibleName(tr("North Arrow"));
  northArrow->setGeoViewWidget(view);
  controls->addWidget(northArrow);

  auto* rotationLabel = new QLabel(tr("&Rotation"), page);
  auto* rotation = new QSlider(Qt::Horizontal, page);
  rotation->setObjectName(QStringLiteral("mapRotation"));
  rotation->setAccessibleName(tr("Rotation in degrees"));
  rotation->setRange(0, 360);
  rotation->setSingleStep(1);
  rotation->setPageStep(15);
  rotationLabel->setBuddy(rotation);

  auto* rotationValue = new QLabel(tr("%1 degrees").arg(0), page);
  rotationValue->setObjectName(QStringLiteral("rotationValue"));
  rotationValue->setFixedWidth(rotationValue->fontMetrics().horizontalAdvance(tr("%1 degrees").arg(360)));
  rotationValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  controls->addWidget(rotationLabel);
  controls->addWidget(rotation, 1);
  controls->addWidget(rotationValue);

  auto* resetNorth = new QToolButton(page);
  resetNorth->setObjectName(QStringLiteral("resetNorth"));
  resetNorth->setIcon(style()->standardIcon(QStyle::SP_ArrowUp));
  resetNorth->setToolTip(tr("Reset to north"));
  resetNorth->setAccessibleName(tr("Reset to north"));
  controls->addWidget(resetNorth);

  Toolkit::NorthArrowController* controller = northArrow->controller();
  connect(rotation, &QSlider::valueChanged, controller, [controller, rotationValue](int heading)
  {
    rotationValue->setText(tr("%1 degrees").arg(heading));
    controller->setHeading(heading);
  });

  // Avoid feeding view updates back into the slider during user navigation.
  const auto synchronizeRotation = [controller, view, rotation, rotationValue]()
  {
    if (rotation->isSliderDown() || view->isNavigating())
    {
      return;
    }

    const int heading = qRound(controller->heading());
    const QSignalBlocker blocker(rotation);
    rotation->setValue(heading);
    rotationValue->setText(tr("%1 degrees").arg(heading));
  };
  connect(controller, &Toolkit::NorthArrowController::headingChanged, this, synchronizeRotation);
  connect(view, &View::navigatingChanged, page, synchronizeRotation);

  connect(resetNorth, &QToolButton::clicked, controller, [controller]()
  {
    controller->setHeading(0.0);
  });

  layout->addLayout(controls);
  layout->addWidget(view, 1);
}
