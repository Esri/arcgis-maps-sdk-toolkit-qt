#ifndef ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACELOCATIONSMODEL_H
#define ESRI_ARCGISRUNTIME_TOOLKIT_UTILITYNETWORKTRACELOCATIONSMODEL_H

// Qt headers
#include <QAbstractListModel>

// STL headers
#include <Point.h>

namespace Esri::ArcGISRuntime
{
  class ArcGISFeature;
  class Graphic;
  class Popup;
  class Symbol;
  class UtilityElement;
  class Envelope;
} // namespace Esri::ArcGISRuntime

namespace Esri::ArcGISRuntime::Toolkit
{
  class UtilityNetworkTraceLocation;

  class UtilityNetworkTraceLocationsModel : public QAbstractListModel
  {
    Q_OBJECT

  public:
    enum LocationRoles
    {
      SourceNameRole = Qt::UserRole + 1,
      GroupNameRole = Qt::UserRole + 2,
      HasFractionAlongEdgeRole = Qt::UserRole + 3,
      FractionAlongEdgeRole = Qt::UserRole + 4,
      HasMultipleTerminalsRole = Qt::UserRole + 5,
      MultipleTerminalNamesRole = Qt::UserRole + 6,
      SelectedTerminalIndexRole = Qt::UserRole + 7,
      FeatureSwatchRole = Qt::UserRole + 8,
      AssetPopupRole = Qt::UserRole + 9
    };

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role) override;
    QHash<int, QByteArray> roleNames() const override;

    void addLocation(UtilityElement* element, Graphic* graphic, Symbol* symbol, const Envelope& extent, ArcGISFeature* feature);
    QList<UtilityElement*> utilityElements() const;
    void clear();
    bool doesItemAlreadyExist(UtilityElement* utilityElement) const;
    void removeAt(int index);
    Point pointAt(int index);
    int size() const;

  protected:
    explicit UtilityNetworkTraceLocationsModel(QObject* parent);
    UtilityNetworkTraceLocation* locationAt(int row) const;
    void appendLocation(UtilityNetworkTraceLocation* location, ArcGISFeature* feature);

  private:
    virtual UtilityNetworkTraceLocation* createLocation(UtilityElement* element, Graphic* graphic, Symbol* symbol, const Envelope& extent) = 0;

    struct TraceLocationRow
    {
      UtilityNetworkTraceLocation* point;
      Popup* popup;
      QString swatch;
    };

    QList<TraceLocationRow> m_data;
  };
} // namespace Esri::ArcGISRuntime::Toolkit

#endif
