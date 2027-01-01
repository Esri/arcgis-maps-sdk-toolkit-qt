#ifndef ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACELOCATION_H
#define ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACELOCATION_H

// Qt headers
#include <QObject>
#include <QStringList>

// STL headers
#include <Envelope.h>

namespace Esri::ArcGISRuntime
{
  class Graphic;
  class Symbol;
  class UtilityElement;
  class UtilityTerminal;
} // namespace Esri::ArcGISRuntime

namespace Esri::ArcGISRuntime::Toolkit
{
  class UtilityNetworkTraceLocation : public QObject
  {
    Q_OBJECT

  public:
    Graphic* selectionGraphic() const;
    UtilityElement* utilityElement() const;
    Symbol* featureSymbol() const;
    bool hasMultipleTerminals() const;
    QStringList multipleTerminalNames() const;
    void setMultipleTerminalNames(const QStringList& multipleTerminalNames);
    int selectedTerminalIndex() const;
    void setSelectedTerminalNameByIndex(int index);
    bool hasFractionAlongEdge() const;
    double fractionAlongEdge() const;
    void setFractionAlongEdge(double fractionAlongEdge);
    Envelope extent() const;
    QString groupName() const;
    QString sourceName() const;

  signals:
    void multipleTerminalNamesChanged();
    void fractionAlongEdgeChanged(double newValue, double oldValue);

  protected:
    explicit UtilityNetworkTraceLocation(QObject* parent);
    UtilityNetworkTraceLocation(UtilityElement* utilityElement, Graphic* selectionGraphic, Symbol* featureSymbol, Envelope extent, QObject* parent);

  private:
    UtilityElement* m_utilityElement = nullptr;
    Graphic* m_selectionGraphic = nullptr;
    Symbol* m_featureSymbol = nullptr;
    Envelope m_extent;
    bool m_hasMultipleTerminals = false;
    QStringList m_multipleTerminalNames;
    QList<UtilityTerminal*> m_multipleTerminals;
    int m_selectedTerminalIndex = 0;
    bool m_hasFractionAlongEdge = false;
    double m_fractionAlongEdge = 0.0;
  };
} // namespace Esri::ArcGISRuntime::Toolkit

#endif
