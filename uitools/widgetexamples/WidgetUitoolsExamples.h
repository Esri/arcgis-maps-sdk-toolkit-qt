#ifndef WIDGETUITOOLSEXAMPLES_H
#define WIDGETUITOOLSEXAMPLES_H

// Qt headers
#include <QMainWindow>

namespace Esri::ArcGISRuntime
{
  class Map;
  class MapViewWidget;
} // namespace Esri::ArcGISRuntime

class WidgetUitoolsExamples : public QMainWindow
{
  Q_OBJECT

public:
  explicit WidgetUitoolsExamples(QWidget* parent = nullptr);
  ~WidgetUitoolsExamples() override;

private:
  Esri::ArcGISRuntime::Map* m_map = nullptr;
  Esri::ArcGISRuntime::MapViewWidget* m_mapWidget = nullptr;
};

#endif
