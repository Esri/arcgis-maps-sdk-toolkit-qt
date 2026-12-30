/*******************************************************************************
 *  Copyright 2012-2022 Esri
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
#include "UtilityNetworkTraceStartingPointsModel.h"

#include "UtilityNetworkTraceStartingPoint.h"

#include <ArcGISFeature.h>
#include <PictureMarkerSymbol.h>
#include <Popup.h>
#include <Symbol.h>
#include <UtilityElement.h>
#include <UtilityNetworkSource.h>

#include <QBuffer>
#include <QFuture>
#include <QGuiApplication>
#include <QImage>

#include <algorithm>
#include <cmath>
#include <utility>

namespace Esri::ArcGISRuntime::Toolkit
{
  constexpr float swatchSize = 32.0F;

  static QImage prepareSwatch(QImage image, float size)
  {
    image = image.convertToFormat(QImage::Format_ARGB32);
    const auto forEachPixel = [&image](const auto& visit)
    {
      for (int row = 0; row < image.height(); ++row)
      {
        auto* pixels = reinterpret_cast<QRgb*>(image.scanLine(row));
        std::for_each_n(pixels, image.width(), visit);
      }
    };

    int darkest = 255;
    int lightest = 0;
    forEachPixel([&darkest, &lightest](QRgb pixel)
    {
      if (qAlpha(pixel) > 0)
      {
        darkest = std::min(darkest, qGray(pixel));
        lightest = std::max(lightest, qGray(pixel));
      }
    });

    const int contrast = lightest - darkest;
    if (contrast > 0)
    {
      forEachPixel([lightest, contrast](QRgb& pixel)
      {
        const int opacity = qAlpha(pixel) * (lightest - qGray(pixel)) / contrast;
        pixel = qRgba(0, 0, 0, opacity);
      });
    }

    if (size < swatchSize)
    {
      const int side = qRound(static_cast<float>(image.width()) * swatchSize / size);
      return image.copy((image.width() - side) / 2, (image.height() - side) / 2, side, side);
    }
    return image;
  }

  /*!
    \internal
    This class is an internal implementation detail and is subject to change.
   */

  UtilityNetworkTraceStartingPointsModel::UtilityNetworkTraceStartingPointsModel(QObject* parent) :
    QAbstractListModel(parent)
  {
    setupRoles();
  }

  Qt::ItemFlags UtilityNetworkTraceStartingPointsModel::flags(const QModelIndex& index) const
  {
    return QAbstractListModel::flags(index);
  }

  int UtilityNetworkTraceStartingPointsModel::rowCount(const QModelIndex& /*parent*/) const
  {
    return static_cast<int>(m_data.size());
  }

  QVariant UtilityNetworkTraceStartingPointsModel::data(const QModelIndex& index, int role) const
  {
    if (index.row() < 0 || index.row() >= rowCount())
    {
      return {};
    }

    const auto& row = m_data.at(index.row());
    const auto* startingPoint = row.point;

    switch (role)
    {
      case SourceNameRole:
        return startingPoint->sourceName();
      case GroupNameRole:
        return startingPoint->groupName();
      case HasFractionAlongEdgeRole:
        return startingPoint->hasFractionAlongEdge();
      case FractionAlongEdgeRole:
        return startingPoint->fractionAlongEdge();
      case HasMultipleTerminalsRole:
        return startingPoint->hasMultipleTerminals();
      case MultipleTerminalNamesRole:
        return startingPoint->multipleTerminalNames();
      case SelectedTerminalIndexRole:
        return startingPoint->selectedTerminalIndex();
      case FeatureSwatchRole:
        return row.swatch;
      case AssetPopupRole:
        return QVariant::fromValue(row.popup);
      default:
        qDebug() << "Incorrect UtilityNetworkTraceStartingPointsModel data.";
    }

    return {};
  }

  bool UtilityNetworkTraceStartingPointsModel::setData(const QModelIndex& index, const QVariant& value, int role)
  {
    if (index.row() < 0 || index.row() >= rowCount())
    {
      return false;
    }

    auto* startingPoint = m_data.at(index.row()).point;

    switch (role)
    {
      case FractionAlongEdgeRole:
      {
        bool success = false;
        const double fraction = value.toDouble(&success);
        if (!success || !std::isfinite(fraction) || fraction < 0.0 || fraction > 1.0 || !startingPoint->hasFractionAlongEdge())
        {
          return false;
        }
        if (qFuzzyIsNull(startingPoint->fractionAlongEdge() - fraction))
        {
          return true;
        }
        startingPoint->setFractionAlongEdge(fraction);
        break;
      }
      case SelectedTerminalIndexRole:
      {
        bool success = false;
        const int terminalIndex = value.toInt(&success);
        if (!success || terminalIndex < 0 || terminalIndex >= startingPoint->multipleTerminalNames().size())
        {
          return false;
        }
        if (terminalIndex == startingPoint->selectedTerminalIndex())
        {
          return true;
        }
        startingPoint->setSelectedTerminalNameByIndex(terminalIndex);
        break;
      }
      default:
        return false;
    }
    emit dataChanged(index, index, {role});
    return true;
  }

  void UtilityNetworkTraceStartingPointsModel::addStartingPoint(UtilityNetworkTraceStartingPoint* startingPoint, ArcGISFeature* feature)
  {
    auto* popup = feature ? new Popup(feature, startingPoint) : nullptr;
    const int count = static_cast<int>(m_data.size());
    beginInsertRows(QModelIndex(), count, count);

    m_data.push_back({startingPoint, popup, {}});
    const QPersistentModelIndex pointIndex(index(count));

    endInsertRows();

    auto* symbol = startingPoint->featureSymbol();
    if (!symbol)
    {
      return;
    }

    const float renderScale = 2.0F * static_cast<float>(qGuiApp->devicePixelRatio());
    const auto* marker = dynamic_cast<const PictureMarkerSymbol*>(symbol);
    const float markerSize = marker ? std::max(marker->width(), marker->height()) : 0.0F;
    const float size = markerSize > 0.0F ? std::clamp(markerSize, 1.0F, swatchSize) : swatchSize;
    symbol->createSwatchAsync(size, size, renderScale)
      .then(this, [this, pointIndex, size](QImage image)
    {
      if (!pointIndex.isValid() || image.isNull())
      {
        return;
      }

      image = prepareSwatch(image, size);
      QBuffer buffer;
      if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG"))
      {
        return;
      }

      m_data[pointIndex.row()].swatch = QStringLiteral("data:image/png;base64,") + QString::fromLatin1(buffer.data().toBase64());
      emit dataChanged(pointIndex, pointIndex, {FeatureSwatchRole});
    });
  }

  QList<Esri::ArcGISRuntime::UtilityElement*> UtilityNetworkTraceStartingPointsModel::utilityElements() const
  {
    QList<UtilityElement*> utilityElementsForStartingPoints;
    for (const auto& row : m_data)
    {
      utilityElementsForStartingPoints.append(row.point->utilityElement());
    }

    return utilityElementsForStartingPoints;
  }

  void UtilityNetworkTraceStartingPointsModel::clear()
  {
    beginResetModel();
    for (const auto& row : std::as_const(m_data))
    {
      if (row.point->parent() == this)
      {
        row.point->deleteLater();
      }
    }
    m_data.clear();
    endResetModel();
  }

  bool UtilityNetworkTraceStartingPointsModel::doesItemAlreadyExist(UtilityElement* utilityElement) const
  {
    return std::any_of(m_data.cbegin(), m_data.cend(), [utilityElement](const StartingPointRow& row)
    {
      const auto* existing = row.point->utilityElement();
      return existing->objectId() == utilityElement->objectId() &&
             existing->networkSource()->sourceId() == utilityElement->networkSource()->sourceId();
    });
  }

  void UtilityNetworkTraceStartingPointsModel::removeAt(int index)
  {
    beginRemoveRows(QModelIndex(), index, index);
    auto* point = m_data.takeAt(index).point;
    if (point->parent() == this)
    {
      point->deleteLater();
    }
    endRemoveRows();
  }

  Esri::ArcGISRuntime::Point UtilityNetworkTraceStartingPointsModel::pointAt(int index)
  {
    return m_data.at(index).point->extent().center();
  }

  int UtilityNetworkTraceStartingPointsModel::size() const
  {
    return rowCount();
  }

  QHash<int, QByteArray> UtilityNetworkTraceStartingPointsModel::roleNames() const
  {
    return m_roles;
  }

  void UtilityNetworkTraceStartingPointsModel::setupRoles()
  {
    m_roles[SourceNameRole] = "sourceName";
    m_roles[GroupNameRole] = "groupName";
    m_roles[HasFractionAlongEdgeRole] = "hasFractionAlongEdge";
    m_roles[FractionAlongEdgeRole] = "fractionAlongEdge";
    m_roles[HasMultipleTerminalsRole] = "hasMultipleTerminals";
    m_roles[MultipleTerminalNamesRole] = "multipleTerminalNames";
    m_roles[SelectedTerminalIndexRole] = "selectedTerminalIndex";
    m_roles[FeatureSwatchRole] = "featureSwatch";
    m_roles[AssetPopupRole] = "assetPopup";
  }
} // namespace Esri::ArcGISRuntime::Toolkit
