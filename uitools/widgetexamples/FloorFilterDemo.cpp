#include "FloorFilterDemo.h"

// C++ API headers
#include "Error.h"
#include "Map.h"
#include "MapViewWidget.h"
#include "PortalItem.h"

// Qt headers
#include <QLabel>
#include <QVBoxLayout>

// Other headers
#include "Esri/ArcGISRuntime/Toolkit/FloorFilter.h"

using namespace Esri::ArcGISRuntime;

FloorFilterDemo::FloorFilterDemo(QWidget* parent) :
  QWidget(parent)
{
  auto* layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  auto* map = new Map(new PortalItem(QStringLiteral("f133a698536f44c8884ad81f80b6cfc7"), this), this);
  auto* view = new MapViewWidget(this);
  view->setObjectName(QStringLiteral("floorFilterMapView"));
  view->setAccessibleName(tr("Floor filter demo map"));
  view->setMinimumSize(320, 380);
  view->setMap(map);

  auto* filter = new Toolkit::FloorFilter(view);
  filter->setObjectName(QStringLiteral("floorFilter"));
  filter->setAccessibleName(tr("Floor filter"));
  filter->setAutoFillBackground(true);
  filter->setFixedSize(300, 360);
  filter->move(10, 10);
  filter->setGeoViewWidget(view);
  filter->raise();

  auto* status = new QLabel(tr("Loading floor-aware map..."), this);
  status->setObjectName(QStringLiteral("floorFilterStatus"));
  status->setWordWrap(true);
  connect(map, &Map::doneLoading, this, [status](const Error& error)
  {
    status->setText(error.isEmpty() ? QString{} : tr("Load error: %1").arg(error.message()));
    status->setVisible(!error.isEmpty());
  });
  layout->addWidget(view, 1);
  layout->addWidget(status);
}
