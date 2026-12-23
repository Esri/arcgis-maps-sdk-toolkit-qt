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

// Qt headers
#include <QEvent>
#include <QFont>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QPainter>
#include <QShowEvent>
#include <QSplitter>
#include <QStackedWidget>
#include <QStringList>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>
#include <QWindow>

// Other headers
#include "BasemapGalleryDemo.h"
#include "BookmarksViewDemo.h"
#include "CoordinateConversionDemo.h"
#include "FloorFilterDemo.h"
#include "NorthArrowDemo.h"
#include "OverviewMapDemo.h"

namespace
{
  class ExamplesToggleButton final : public QToolButton
  {
  public:
    explicit ExamplesToggleButton(QWidget* parent) :
      QToolButton(parent)
    {
      connect(this, &QToolButton::toggled, this, [this]()
      {
        updateIcon();
      });
    }

    void updateIcon()
    {
      const QIcon source(isChecked() ? QStringLiteral(":/Esri/ArcGISRuntime/Toolkit/chevrons-left.svg") :
                                       QStringLiteral(":/Esri/ArcGISRuntime/Toolkit/chevrons-right.svg"));
      QPixmap pixmap = source.pixmap(iconSize(), devicePixelRatioF());
      QPainter painter(&pixmap);
      painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
      painter.fillRect(pixmap.rect(), palette().color(QPalette::ButtonText));
      painter.end();
      setIcon(QIcon(pixmap));
    }

  protected:
    void changeEvent(QEvent* event) override
    {
      QToolButton::changeEvent(event);
      if (event->type() == QEvent::PaletteChange || event->type() == QEvent::ApplicationPaletteChange)
      {
        // The rasterized icon must follow the palette without changing sidebar visibility.
        updateIcon();
      }
    }
  };
} // namespace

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

  auto* examplesButton = new ExamplesToggleButton(shell);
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

  examplesButton->updateIcon();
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
  // Reserve page zero for items whose demos have not been created yet.
  demoPages->addWidget(new QWidget(demoPages));
  demoLayout->addWidget(demoPages, 1);

  splitter->setStretchFactor(0, 0);
  splitter->setStretchFactor(1, 1);
  setCentralWidget(shell);
  resize(1000, 700);
  splitter->setSizes(QList<int>{240, 760});

  m_examplesSplitter = splitter;
  m_componentList = componentList;
  m_examplesButton = examplesButton;
  connect(examplesButton, &QToolButton::toggled, this, &WidgetUitoolsExamples::setExamplesVisible);

  connect(componentList, &QListWidget::currentItemChanged, this, [this, componentList, componentTitle, demoPages](QListWidgetItem* current)
  {
    if (!current)
    {
      return;
    }

    const QString componentName = current->text();
    componentTitle->setText(componentName);
    setWindowTitle(tr("%1 - Widget Uitools Examples").arg(componentName));

    // Create each demo on first selection and retain its state on later visits.
    int pageIndex = current->data(Qt::UserRole).toInt();
    if (pageIndex == 0)
    {
      QWidget* demo = nullptr;
      const int row = componentList->row(current);
      switch (row)
      {
        case 0:
          demo = new BasemapGalleryDemo(demoPages);
          break;
        case 1:
          demo = new BookmarksViewDemo(demoPages);
          break;
        case 2:
          demo = new CoordinateConversionDemo(demoPages);
          break;
        case 3:
          demo = new FloorFilterDemo(demoPages);
          break;
        case 4:
          demo = new NorthArrowDemo(demoPages);
          break;
        case 5:
          demo = new OverviewMapDemo(demoPages);
          break;
        default:
          break;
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

void WidgetUitoolsExamples::setExamplesVisible(bool visible)
{
  if (visible)
  {
    m_componentList->show();
    m_examplesSplitter->setSizes(
      QList<int>{m_savedExamplesWidth, qMax(0, m_examplesSplitter->width() - m_savedExamplesWidth - m_examplesSplitter->handleWidth())});
  }
  else
  {
    m_savedExamplesWidth = m_examplesSplitter->sizes().first();
    m_componentList->hide();
  }

  const QString label = visible ? tr("Hide examples") : tr("Show examples");
  m_examplesButton->setText(label);
  m_examplesButton->setAccessibleName(label);
  m_examplesButton->setToolTip(label);
}

void WidgetUitoolsExamples::showEvent(QShowEvent* event)
{
  QMainWindow::showEvent(event);
  if (auto* handle = windowHandle())
  {
    connect(handle, &QWindow::screenChanged, this, &WidgetUitoolsExamples::refreshScreen,
            static_cast<Qt::ConnectionType>(Qt::QueuedConnection | Qt::UniqueConnection));
  }
}

void WidgetUitoolsExamples::refreshScreen()
{
  centralWidget()->update();
  if (auto* componentList = findChild<QListWidget*>(QStringLiteral("componentList")))
  {
    componentList->viewport()->update();
  }
}
