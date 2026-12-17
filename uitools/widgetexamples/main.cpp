// C++ API headers
#include "ArcGISRuntimeEnvironment.h"

// Qt headers
#include <QApplication>
#include <QDebug>
#include <QString>

// Other headers
#include "WidgetUitoolsExamples.h"

using namespace Esri::ArcGISRuntime;

int main(int argc, char* argv[])
{
  QApplication application(argc, argv);

  const QString accessToken = qEnvironmentVariable("ARCGIS_RUNTIME_API_KEY");
  if (accessToken.isEmpty())
  {
    qWarning() << "Set ARCGIS_RUNTIME_API_KEY to use ArcGIS location services.";
  }
  else
  {
    ArcGISRuntimeEnvironment::setApiKey(accessToken);
  }

  WidgetUitoolsExamples applicationWindow;
  applicationWindow.setMinimumSize(800, 600);
  applicationWindow.show();

  return application.exec();
}
