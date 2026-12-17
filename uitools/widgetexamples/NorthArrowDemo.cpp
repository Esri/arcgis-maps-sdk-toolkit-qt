#include "NorthArrowDemo.h"

// C++ API headers
#include "Map.h"
#include "MapTypes.h"
#include "MapViewWidget.h"

// Qt headers
#include <QHBoxLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyle>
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

  auto* mapView = new MapViewWidget(this);
  mapView->setAccessibleName(tr("North Arrow demo map"));
  mapView->setMap(new Map(BasemapStyle::ArcGISStreets, mapView));

  auto* controls = new QHBoxLayout();
  auto* northArrow = new Toolkit::NorthArrow(this);
  northArrow->setObjectName(QStringLiteral("northArrow"));
  northArrow->setFixedSize(48, 48);
  northArrow->setAccessibleName(tr("North Arrow"));
  northArrow->setGeoViewWidget(mapView);
  controls->addWidget(northArrow);

  auto* rotationLabel = new QLabel(tr("&Rotation"), this);
  auto* rotation = new QSlider(Qt::Horizontal, this);
  rotation->setObjectName(QStringLiteral("mapRotation"));
  rotation->setAccessibleName(tr("Rotation in degrees"));
  rotation->setRange(0, 360);
  rotation->setSingleStep(1);
  rotation->setPageStep(15);
  rotationLabel->setBuddy(rotation);
  auto* rotationValue = new QLabel(tr("%1 degrees").arg(0), this);
  rotationValue->setObjectName(QStringLiteral("rotationValue"));
  rotationValue->setFixedWidth(rotationValue->fontMetrics().horizontalAdvance(tr("%1 degrees").arg(360)));
  rotationValue->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
  controls->addWidget(rotationLabel);
  controls->addWidget(rotation, 1);
  controls->addWidget(rotationValue);

  auto* resetNorth = new QToolButton(this);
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
  const auto synchronizeRotation = [controller, mapView, rotation, rotationValue]()
  {
    if (rotation->isSliderDown() || mapView->isNavigating())
    {
      return;
    }

    const int heading = qRound(controller->heading());
    const QSignalBlocker blocker(rotation);
    rotation->setValue(heading);
    rotationValue->setText(tr("%1 degrees").arg(heading));
  };
  connect(controller, &Toolkit::NorthArrowController::headingChanged, this, synchronizeRotation);
  connect(mapView, &MapViewWidget::navigatingChanged, this, synchronizeRotation);
  connect(resetNorth, &QToolButton::clicked, controller, [controller]()
  {
    controller->setHeading(0.0);
  });

  layout->addLayout(controls);
  layout->addWidget(mapView, 1);
}
