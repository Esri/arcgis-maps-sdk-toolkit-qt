#ifndef WIDGETUITOOLSEXAMPLES_BASEMAPGALLERYDEMO_H
#define WIDGETUITOOLSEXAMPLES_BASEMAPGALLERYDEMO_H

// Qt headers
#include <QWidget>

class BasemapGalleryDemo : public QWidget
{
  Q_OBJECT

public:
  explicit BasemapGalleryDemo(QWidget* parent = nullptr);

private:
  template<typename View, typename Model>
  void initializeView(View* view, Model* model, QWidget* page);
};

#endif
