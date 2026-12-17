#ifndef WIDGETUITOOLSEXAMPLES_NORTHARROWDEMO_H
#define WIDGETUITOOLSEXAMPLES_NORTHARROWDEMO_H

// Qt headers
#include <QWidget>

class NorthArrowDemo : public QWidget
{
  Q_OBJECT

public:
  explicit NorthArrowDemo(QWidget* parent = nullptr);

private:
  template<typename View>
  void initializeView(View* view, QWidget* page);
};

#endif
