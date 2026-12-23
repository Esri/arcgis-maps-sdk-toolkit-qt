#ifndef WIDGETUITOOLSEXAMPLES_OVERVIEWMAPDEMO_H
#define WIDGETUITOOLSEXAMPLES_OVERVIEWMAPDEMO_H

// Qt headers
#include <QWidget>

class QTabWidget;

namespace Esri::ArcGISRuntime
{
  class GeoModel;
} // namespace Esri::ArcGISRuntime

class OverviewMapDemo : public QWidget
{
  Q_OBJECT

public:
  explicit OverviewMapDemo(QWidget* parent = nullptr);

private:
  void initializeGeoViewForTab(QTabWidget* views, int index);

  template<typename View>
  void initializeView(View* view, Esri::ArcGISRuntime::GeoModel* model, QWidget* page);
};

#endif
