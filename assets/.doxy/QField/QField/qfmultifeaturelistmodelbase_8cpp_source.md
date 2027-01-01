

# File qfmultifeaturelistmodelbase.cpp

[**File List**](files.md) **>** [**core**](dir_aebb8dcc11953d78e620bbef0b9e2183.md) **>** [**qfmultifeaturelistmodelbase.cpp**](qfmultifeaturelistmodelbase_8cpp.md)

[Go to the documentation of this file](qfmultifeaturelistmodelbase_8cpp.md)


```C++
/***************************************************************************
                            featurelistmodelbase.cpp
                              -------------------
              begin                : 10.12.2014
              copyright            : (C) 2014 by Matthias Kuhn
              email                : matthias (at) opengis.ch
 ***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qffeatureutils.h"
#include "qflayerutils.h"
#include "qfmultifeaturelistmodel.h"
#include "qfmultifeaturelistmodelbase.h"

#include <qgsconditionalstyle.h>
#include <qgscoordinatereferencesystem.h>
#include <qgsgeometry.h>
#include <qgsgeometrycollection.h>
#include <qgsmemoryproviderutils.h>
#include <qgsmessagelog.h>
#include <qgsmultipoint.h>
#include <qgsproject.h>
#include <qgsrasterlayer.h>
#include <qgsrelationmanager.h>
#include <qgsvectordataprovider.h>
#include <qgsvectorlayer.h>
#include <qgsvectortilelayer.h>

QfMultiFeatureListModelBase::QfMultiFeatureListModelBase( QObject *parent )
  : QAbstractItemModel( parent )
{
  connect( this, &QfMultiFeatureListModelBase::modelReset, this, &QfMultiFeatureListModelBase::countChanged );
}

void QfMultiFeatureListModelBase::setFeatures( const QMap<QgsVectorLayer *, QgsFeatureRequest> &requests )
{
  beginResetModel();

  mFeatures.clear();

  QMap<QgsVectorLayer *, QgsFeatureRequest>::ConstIterator it;
  for ( it = requests.constBegin(); it != requests.constEnd(); it++ )
  {
    QgsVectorLayer *vl = it.key();
    QgsFeatureRequest request = it.value();

    if ( !vl || !vl->isValid() )
      continue;

    QgsAttributeTableConfig config = vl->attributeTableConfig();
    if ( !config.sortExpression().isEmpty() )
    {
      request.addOrderBy( config.sortExpression(), config.sortOrder() == Qt::AscendingOrder );
    }
    else if ( !vl->displayExpression().isEmpty() )
    {
      request.addOrderBy( vl->displayExpression() );
    }

    QgsExpressionContext expressionContext = vl->createExpressionContext();
    QgsFeature feat;
    QgsFeatureIterator fit = vl->getFeatures( request );
    while ( fit.nextFeature( feat ) )
    {
      mFeatures.append( QPair<QgsMapLayer *, QgsFeature>( vl, feat ) );
      connect( vl, &QgsVectorLayer::destroyed, this, &QfMultiFeatureListModelBase::layerDeleted, Qt::UniqueConnection );
      connect( vl, &QgsVectorLayer::featureDeleted, this, &QfMultiFeatureListModelBase::featureDeleted, Qt::UniqueConnection );
      connect( vl, &QgsVectorLayer::attributeValueChanged, this, &QfMultiFeatureListModelBase::attributeValueChanged, Qt::UniqueConnection );
      connect( vl, &QgsVectorLayer::geometryChanged, this, &QfMultiFeatureListModelBase::geometryChanged, Qt::UniqueConnection );
      updateConditionalStylingDetails( vl, feat, expressionContext );
    }
  }

  endResetModel();
}

void QfMultiFeatureListModelBase::appendFeatures( const QList<QfIdentifyTool::IdentifyResult> &results )
{
  QList<QPair<QgsMapLayer *, QgsFeature>> newFeatures;

  QMap<QString, QgsExpressionContext> expressionContext;
  for ( const QfIdentifyTool::IdentifyResult &result : results )
  {
    if ( !result.layer )
    {
      continue;
    }

    if ( QgsVectorLayer *layer = qobject_cast<QgsVectorLayer *>( result.layer ) )
    {
      QPair<QgsMapLayer *, QgsFeature> item( layer, result.feature );
      if ( !mFeatures.contains( item ) )
      {
        newFeatures.append( item );
        connect( layer, &QgsVectorLayer::destroyed, this, &QfMultiFeatureListModelBase::layerDeleted, Qt::UniqueConnection );
        connect( layer, &QgsVectorLayer::featureDeleted, this, &QfMultiFeatureListModelBase::featureDeleted, Qt::UniqueConnection );
        connect( layer, &QgsVectorLayer::attributeValueChanged, this, &QfMultiFeatureListModelBase::attributeValueChanged, Qt::UniqueConnection );
        connect( layer, &QgsVectorLayer::geometryChanged, this, &QfMultiFeatureListModelBase::geometryChanged, Qt::UniqueConnection );

        if ( !expressionContext.contains( layer->id() ) )
        {
          expressionContext[layer->id()] = layer->createExpressionContext();
        }
        updateConditionalStylingDetails( layer, result.feature, expressionContext[layer->id()] );

        if ( !mSelectedFeatures.isEmpty() )
        {
          mSelectedFeatures.append( item );
        }
      }
      else if ( mSelectedFeatures.size() > 1 && mSelectedFeatures.contains( item ) )
      {
        const qsizetype row = mFeatures.indexOf( item );
        mSelectedFeatures.removeAll( item );

        QModelIndex index = createIndex( static_cast<int>( row ), 0 );
        emit dataChanged( index, index, QVector<int>() << QfMultiFeatureListModel::FeatureSelectedRole );
      }
    }
    else if ( QgsRasterLayer *layer = qobject_cast<QgsRasterLayer *>( result.layer ) )
    {
      QgsVectorLayer *representationalLayer;
      const QString representativeLayerKey = QStringLiteral( "%1:%2" ).arg( layer->id(), result.representationalLayerName );
      if ( !mRepresentationalLayers.contains( representativeLayerKey ) )
      {
#if _QGIS_VERSION_INT >= 40500
        representationalLayer = QgsMemoryProviderUtils::createMemoryLayer( result.representationalLayerName, result.feature.fields(), result.feature.geometry().wkbType(), layer->crs() ).release();
#else
        representationalLayer = QgsMemoryProviderUtils::createMemoryLayer( result.representationalLayerName, result.feature.fields(), result.feature.geometry().wkbType(), layer->crs() );
#endif
        representationalLayer->setReadOnly( true );
        mRepresentationalLayers[representativeLayerKey] = representationalLayer;
      }
      else
      {
        representationalLayer = mRepresentationalLayers[representativeLayerKey];
      }

      QPair<QgsMapLayer *, QgsFeature> item( representationalLayer, result.feature );
      if ( !mFeatures.contains( item ) )
      {
        newFeatures.append( item );
      }
    }
    else if ( QgsVectorTileLayer *layer = qobject_cast<QgsVectorTileLayer *>( result.layer ) )
    {
      QgsVectorLayer *representationalLayer;
      const QString representativeLayerKey = QStringLiteral( "%1:%2" ).arg( layer->id(), result.representationalLayerName );
      if ( !mRepresentationalLayers.contains( representativeLayerKey ) )
      {
#if _QGIS_VERSION_INT >= 40500
        representationalLayer = QgsMemoryProviderUtils::createMemoryLayer( result.representationalLayerName, result.feature.fields(), result.feature.geometry().wkbType(), layer->crs() ).release();
#else
        representationalLayer = QgsMemoryProviderUtils::createMemoryLayer( result.representationalLayerName, result.feature.fields(), result.feature.geometry().wkbType(), layer->crs() );
#endif
        representationalLayer->setReadOnly( true );

        const int nameIndex = result.feature.fields().lookupField( QStringLiteral( "name" ) );
        if ( nameIndex >= 0 )
        {
          representationalLayer->setDisplayExpression( result.feature.fields().at( nameIndex ).name() );
        }

        mRepresentationalLayers[representativeLayerKey] = representationalLayer;
      }
      else
      {
        representationalLayer = mRepresentationalLayers[representativeLayerKey];
      }

      QPair<QgsMapLayer *, QgsFeature> item( representationalLayer, result.feature );
      if ( !mFeatures.contains( item ) )
      {
        newFeatures.append( item );
      }
    }
  }

  if ( !newFeatures.isEmpty() )
  {
    beginInsertRows( QModelIndex(), static_cast<int>( mFeatures.count() ), static_cast<int>( mFeatures.count() + newFeatures.count() ) - 1 );
    for ( const QPair<QgsMapLayer *, QgsFeature> &newFeature : newFeatures )
    {
      mFeatures.append( newFeature );
    }
    endInsertRows();
  }

  if ( !mSelectedFeatures.isEmpty() )
  {
    emit selectedCountChanged();
  }
}

void QfMultiFeatureListModelBase::clear( const bool keepSelected )
{
  // the model is already empty, no need to trigger "resetModel"
  if ( mFeatures.isEmpty() )
    return;

  beginResetModel();
  mFeatures.clear();

  if ( keepSelected && !mSelectedFeatures.isEmpty() )
  {
    mFeatures = mSelectedFeatures;

    // Selected features only ever contain one layer, clear all non-matching representational layers
    const QStringList keys = mRepresentationalLayers.keys();
    for ( const QString &key : keys )
    {
      if ( mRepresentationalLayers.value( key ) != mSelectedFeatures[0].first )
      {
        delete mRepresentationalLayers.take( key );
      }
    }
  }
  else
  {
    mFeaturesConditionalStyle.clear();
    mSelectedFeatures.clear();

    for ( QgsVectorLayer *representationalLayer : mRepresentationalLayers.values() )
    {
      delete representationalLayer;
    }
    mRepresentationalLayers.clear();
  }
  endResetModel();
}

void QfMultiFeatureListModelBase::selectAll()
{
  if ( mFeatures.isEmpty() )
  {
    return;
  }

  // Selected features only ever contain one layer, already selected features are kept first as merging relies on their order
  const QList<QPair<QgsMapLayer *, QgsFeature>> selectedFeatures = mSelectedFeatures;
  const QgsMapLayer *layer = !selectedFeatures.isEmpty() ? selectedFeatures[0].first : mFeatures[0].first;
  for ( const QPair<QgsMapLayer *, QgsFeature> &feature : std::as_const( mFeatures ) )
  {
    if ( feature.first == layer && !selectedFeatures.contains( feature ) )
    {
      mSelectedFeatures << feature;
    }
  }

  emit dataChanged( index( 0, 0 ), index( rowCount( QModelIndex() ) - 1, 0 ), QVector<int>() << QfMultiFeatureListModel::FeatureSelectedRole );
  emit selectedCountChanged();
}

void QfMultiFeatureListModelBase::clearSelection()
{
  if ( mSelectedFeatures.isEmpty() )
  {
    return;
  }

  mSelectedFeatures.clear();
  emit dataChanged( index( 0, 0 ), index( rowCount( QModelIndex() ) - 1, 0 ), QVector<int>() << QfMultiFeatureListModel::FeatureSelectedRole );
  emit selectedCountChanged();
}

void QfMultiFeatureListModelBase::toggleSelectedItem( int item )
{
  if ( !mSelectedFeatures.contains( mFeatures.at( item ) ) )
  {
    mSelectedFeatures << mFeatures.at( item );
  }
  else
  {
    mSelectedFeatures.removeAll( mFeatures.at( item ) );
  }

  QModelIndex modifiedIndex = index( item, 0 );
  emit dataChanged( modifiedIndex, modifiedIndex, QVector<int>() << QfMultiFeatureListModel::FeatureSelectedRole );
  emit selectedCountChanged();
}

QList<QgsFeature> QfMultiFeatureListModelBase::selectedFeatures() const
{
  QList<QgsFeature> features;
  for ( const QPair<QgsMapLayer *, QgsFeature> &pair : mSelectedFeatures )
  {
    features << pair.second;
  }
  return features;
}

QgsVectorLayer *QfMultiFeatureListModelBase::selectedLayer() const
{
  return mSelectedFeatures.size() > 0 ? qobject_cast<QgsVectorLayer *>( mSelectedFeatures[0].first ) : nullptr;
}

QHash<int, QByteArray> QfMultiFeatureListModelBase::roleNames() const
{
  QHash<int, QByteArray> roleNames;

  roleNames[Qt::DisplayRole] = "display";
  roleNames[QfMultiFeatureListModel::FeatureIdRole] = "featureId";
  roleNames[QfMultiFeatureListModel::FeatureSelectedRole] = "featureSelected";
  roleNames[QfMultiFeatureListModel::FeatureNameRole] = "featureName";
  roleNames[QfMultiFeatureListModel::FeatureRole] = "feature";
  roleNames[QfMultiFeatureListModel::LayerNameRole] = "layerName";
  roleNames[QfMultiFeatureListModel::LayerRole] = "currentLayer";
  roleNames[QfMultiFeatureListModel::GeometryRole] = "geometry";
  roleNames[QfMultiFeatureListModel::CrsRole] = "crs";
  roleNames[QfMultiFeatureListModel::DeleteFeatureRole] = "deleteFeatureCapability";
  roleNames[QfMultiFeatureListModel::EditGeometryRole] = "editGeometryCapability";
  roleNames[QfMultiFeatureListModel::ConditionalTextColorRole] = "conditionalTextColor";
  roleNames[QfMultiFeatureListModel::ConditionalBackgroundColorRole] = "conditionalBackgroundColor";
  roleNames[QfMultiFeatureListModel::ConditionalFontUnderlineRole] = "conditionalFontUnderline";
  roleNames[QfMultiFeatureListModel::ConditionalFontStrikeOutRole] = "conditionalFontStrikeOut";
  roleNames[QfMultiFeatureListModel::ConditionalFontItalicRole] = "conditionalFontItalic";
  roleNames[QfMultiFeatureListModel::ConditionalFontBoldRole] = "conditionalFontBold";
  roleNames[QfMultiFeatureListModel::ExtrusionRole] = "extrusion";

  return roleNames;
}

QModelIndex QfMultiFeatureListModelBase::index( int row, int column, const QModelIndex &parent ) const
{
  Q_UNUSED( parent )

  if ( row < 0 || row >= mFeatures.size() || column != 0 )
    return QModelIndex();

  return createIndex( row, column, const_cast<QPair<QgsMapLayer *, QgsFeature> *>( &mFeatures.at( row ) ) );
}

QModelIndex QfMultiFeatureListModelBase::parent( const QModelIndex &child ) const
{
  Q_UNUSED( child )
  return QModelIndex();
}

int QfMultiFeatureListModelBase::rowCount( const QModelIndex &parent ) const
{
  if ( parent.isValid() )
    return 0;
  else
    return static_cast<int>( mFeatures.count() );
}

int QfMultiFeatureListModelBase::columnCount( const QModelIndex &parent ) const
{
  Q_UNUSED( parent )
  return 1;
}

QVariant QfMultiFeatureListModelBase::data( const QModelIndex &index, int role ) const
{
  QPair<QgsMapLayer *, QgsFeature> *feature = toFeature( index );
  if ( !feature )
    return QVariant();

  QgsVectorLayer *vlayer = qobject_cast<QgsVectorLayer *>( feature->first );
  if ( !vlayer )
    return QVariant();

  switch ( role )
  {
    case QfMultiFeatureListModel::FeatureIdRole:
      return feature->second.id();

    case QfMultiFeatureListModel::FeatureSelectedRole:
      for ( auto &pair : mSelectedFeatures )
      {
        if ( pair.first == mFeatures.at( index.row() ).first
             && pair.second.id() == mFeatures.at( index.row() ).second.id() )
        {
          return true;
        }
      }
      return false;

    case QfMultiFeatureListModel::FeatureRole:
      return feature->second;

    case Qt::DisplayRole:
    case QfMultiFeatureListModel::FeatureNameRole:
    {
      return vlayer ? QfFeatureUtils::displayName( vlayer, feature->second ) : "xxx";
    }

    case QfMultiFeatureListModel::LayerNameRole:
      return feature->first->name();

    case QfMultiFeatureListModel::LayerRole:
      return QVariant::fromValue<QgsMapLayer *>( feature->first );

    case QfMultiFeatureListModel::GeometryRole:
    {
      QgsGeometry geometry = feature->second.geometry();
      if ( QgsWkbTypes::flatType( geometry.wkbType() ) == Qgis::WkbType::GeometryCollection )
      {
        const QgsGeometryCollection *geometryCollection = qgsgeometry_cast<const QgsGeometryCollection *>( geometry.constGet() );
        if ( !geometryCollection->isEmpty() )
        {
          geometry = QgsGeometry( geometryCollection->geometryN( 0 )->clone() );
        }
      }
      return QVariant::fromValue<QgsGeometry>( geometry );
    }

    case QfMultiFeatureListModel::CrsRole:
    {
      if ( vlayer && vlayer->dataProvider() && QgsWkbTypes::flatType( vlayer->wkbType() ) == Qgis::WkbType::GeometryCollection )
      {
        // QGIS invalidates the CRS when the WKB type is GeometryCollection, fetch the CRS from the data provider
        return QVariant::fromValue<QgsCoordinateReferenceSystem>( vlayer->dataProvider()->crs() );
      }
      return QVariant::fromValue<QgsCoordinateReferenceSystem>( feature->first->crs() );
    }

    case QfMultiFeatureListModel::DeleteFeatureRole:
      if ( vlayer )
      {
        return !vlayer->readOnly()
               && ( vlayer->dataProvider()->capabilities() & Qgis::VectorProviderCapability::DeleteFeatures )
               && !vlayer->customProperty( QStringLiteral( "QFieldSync/is_geometry_locked" ), false ).toBool()
               && !vlayer->customProperty( QStringLiteral( "QFieldSync/is_feature_deletion_locked" ), false ).toBool();
      }
      return false;

    case QfMultiFeatureListModel::EditGeometryRole:
      if ( vlayer )
      {
        return !vlayer->readOnly()
               && ( vlayer->dataProvider()->capabilities() & Qgis::VectorProviderCapability::ChangeGeometries )
               && !vlayer->customProperty( QStringLiteral( "QFieldSync/is_geometry_locked" ), false ).toBool()
               && !vlayer->customProperty( QStringLiteral( "QFieldSync/is_geometry_editing_locked" ), false ).toBool();
      }
      return false;

    case QfMultiFeatureListModel::ConditionalBackgroundColorRole:
      if ( vlayer )
      {
        const QString featureUniqueKey = QStringLiteral( "%1:%2" ).arg( vlayer->id(), QString::number( feature->second.id() ) );
        if ( mFeaturesConditionalStyle.contains( featureUniqueKey ) && mFeaturesConditionalStyle[featureUniqueKey].validBackgroundColor() )
        {
          return mFeaturesConditionalStyle[featureUniqueKey].backgroundColor();
        }
      }

      return QVariant();
      break;

    case QfMultiFeatureListModel::ConditionalTextColorRole:
      if ( vlayer )
      {
        const QString featureUniqueKey = QStringLiteral( "%1:%2" ).arg( vlayer->id(), QString::number( feature->second.id() ) );
        if ( mFeaturesConditionalStyle.contains( featureUniqueKey ) && mFeaturesConditionalStyle[featureUniqueKey].validTextColor() )
        {
          return mFeaturesConditionalStyle[featureUniqueKey].textColor();
        }
      }

      return QVariant();
      break;

    case QfMultiFeatureListModel::ConditionalFontBoldRole:
      if ( vlayer )
      {
        const QString featureUniqueKey = QStringLiteral( "%1:%2" ).arg( vlayer->id(), QString::number( feature->second.id() ) );
        if ( mFeaturesConditionalStyle.contains( featureUniqueKey ) )
        {
          return mFeaturesConditionalStyle[featureUniqueKey].font().bold();
        }
      }

      return false;
      break;

    case QfMultiFeatureListModel::ConditionalFontItalicRole:
      if ( vlayer )
      {
        const QString featureUniqueKey = QStringLiteral( "%1:%2" ).arg( vlayer->id(), QString::number( feature->second.id() ) );
        if ( mFeaturesConditionalStyle.contains( featureUniqueKey ) )
        {
          return mFeaturesConditionalStyle[featureUniqueKey].font().italic();
        }
      }

      return false;
      break;

    case QfMultiFeatureListModel::ConditionalFontUnderlineRole:
      if ( vlayer )
      {
        const QString featureUniqueKey = QStringLiteral( "%1:%2" ).arg( vlayer->id(), QString::number( feature->second.id() ) );
        if ( mFeaturesConditionalStyle.contains( featureUniqueKey ) )
        {
          return mFeaturesConditionalStyle[featureUniqueKey].font().underline();
        }
      }

      return false;
      break;

    case QfMultiFeatureListModel::ConditionalFontStrikeOutRole:
      if ( vlayer )
      {
        const QString featureUniqueKey = QStringLiteral( "%1:%2" ).arg( vlayer->id(), QString::number( feature->second.id() ) );
        if ( mFeaturesConditionalStyle.contains( featureUniqueKey ) )
        {
          return mFeaturesConditionalStyle[featureUniqueKey].font().strikeOut();
        }
      }

      return false;
      break;

    case QfMultiFeatureListModel::ExtrusionRole:
    {
      if ( vlayer )
      {
        const QString heightField = QfLayerUtils::guessFriendlyHeightField( vlayer );
        if ( !heightField.isEmpty() )
        {
          return feature->second.attribute( heightField ).toDouble();
        }
      }
      return 0.0;
    }
  }

  return QVariant();
}

bool QfMultiFeatureListModelBase::removeRows( int row, int count, const QModelIndex &parent = QModelIndex() )
{
  if ( !count )
    return true;

  int i = 0;
  QMutableListIterator<QPair<QgsMapLayer *, QgsFeature>> it( mFeatures );
  while ( i < row )
  {
    it.next();
    i++;
  }

  int last = row + count - 1;

  beginRemoveRows( parent, row, last );
  while ( i <= last )
  {
    it.next();
    it.remove();
    i++;
  }
  endRemoveRows();
  emit countChanged();

  return true;
}

int QfMultiFeatureListModelBase::count() const
{
  return static_cast<int>( mFeatures.size() );
}

int QfMultiFeatureListModelBase::selectedCount() const
{
  return static_cast<int>( mSelectedFeatures.size() );
}

bool QfMultiFeatureListModelBase::canEditAttributesSelection() const
{
  if ( mSelectedFeatures.isEmpty() )
    return false;

  QgsVectorLayer *vlayer = qobject_cast<QgsVectorLayer *>( mSelectedFeatures[0].first );
  if ( !vlayer )
  {
    return false;
  }

  const bool isCapable = vlayer->dataProvider()->capabilities() & Qgis::VectorProviderCapability::ChangeAttributeValues;
  if ( !isCapable )
  {
    return false;
  }

  const bool isLocked = vlayer->readOnly() || vlayer->customProperty( QStringLiteral( "QFieldSync/is_attribute_editing_locked" ), false ).toBool();
  return !isLocked;
}

bool QfMultiFeatureListModelBase::canMergeSelection() const
{
  if ( mSelectedFeatures.isEmpty() )
    return false;

  QgsVectorLayer *vlayer = qobject_cast<QgsVectorLayer *>( mSelectedFeatures[0].first );
  if ( !vlayer )
  {
    return false;
  }

  const bool isCapable = ( vlayer->dataProvider()->capabilities() & Qgis::VectorProviderCapability::DeleteFeatures ) && ( vlayer->dataProvider()->capabilities() & Qgis::VectorProviderCapability::ChangeGeometries );
  if ( !isCapable )
  {
    return false;
  }

  const bool isLocked = vlayer->readOnly() || vlayer->customProperty( QStringLiteral( "QFieldSync/is_geometry_locked" ), false ).toBool() || vlayer->customProperty( QStringLiteral( "QFieldSync/is_geometry_editing_locked" ), false ).toBool() || vlayer->customProperty( QStringLiteral( "QFieldSync/is_feature_deletion_locked" ), false ).toBool() || vlayer->customProperty( QStringLiteral( "QField/is_markup_collection" ), false ).toBool();
  return !isLocked;
}

bool QfMultiFeatureListModelBase::canDeleteSelection() const
{
  if ( mSelectedFeatures.isEmpty() )
    return false;

  QgsVectorLayer *vlayer = qobject_cast<QgsVectorLayer *>( mSelectedFeatures[0].first );
  if ( !vlayer )
  {
    return false;
  }

  const bool isCapable = vlayer->dataProvider()->capabilities() & Qgis::VectorProviderCapability::DeleteFeatures;
  if ( !isCapable )
  {
    return false;
  }

  const bool isMarkupCollection = vlayer->customProperty( QStringLiteral( "QField/is_markup_collection" ), false ).toBool();
  const bool isLocked = vlayer->readOnly() || vlayer->customProperty( QStringLiteral( "QFieldSync/is_geometry_locked" ), false ).toBool() || vlayer->customProperty( QStringLiteral( "QFieldSync/is_feature_deletion_locked" ), false ).toBool();
  return isMarkupCollection || !isLocked;
}

bool QfMultiFeatureListModelBase::canDuplicateSelection() const
{
  if ( mSelectedFeatures.isEmpty() )
    return false;

  QgsVectorLayer *vlayer = qobject_cast<QgsVectorLayer *>( mSelectedFeatures[0].first );
  if ( !vlayer )
  {
    return false;
  }

  const bool isCapable = vlayer->dataProvider()->capabilities() & Qgis::VectorProviderCapability::AddFeatures;
  if ( !isCapable )
  {
    return false;
  }

  const bool isMarkupCollection = vlayer->customProperty( QStringLiteral( "QField/is_markup_collection" ), false ).toBool();
  const bool isLocked = vlayer->readOnly() || vlayer->customProperty( QStringLiteral( "QFieldSync/is_geometry_locked" ), false ).toBool() || vlayer->customProperty( QStringLiteral( "QFieldSync/is_feature_addition_locked" ), false ).toBool() || vlayer->customProperty( QStringLiteral( "QField/is_markup_collection" ), false ).toBool();
  return isMarkupCollection || !isLocked;
}

bool QfMultiFeatureListModelBase::canMoveSelection() const
{
  if ( mSelectedFeatures.isEmpty() )
  {
    return false;
  }

  QgsVectorLayer *vlayer = qobject_cast<QgsVectorLayer *>( mSelectedFeatures[0].first );
  if ( !vlayer )
  {
    return false;
  }

  const bool isCapable = vlayer->dataProvider()->capabilities() & Qgis::VectorProviderCapability::ChangeGeometries;
  if ( !isCapable )
  {
    return false;
  }

  const bool isDeprecadedGeometryLock = vlayer->customPropertyKeys().contains( QStringLiteral( "QFieldSync/is_geometry_locked_expression_active" ) );
  const bool geometryEditingLockedExpressionActive = vlayer->customProperty( !isDeprecadedGeometryLock ? QStringLiteral( "QFieldSync/is_geometry_editing_locked_expression_active" ) : QStringLiteral( "QFieldSync/is_geometry_locked_expression_active" ), false ).toBool();
  const bool geometryEditingLocked = vlayer->readOnly() || vlayer->customProperty( !isDeprecadedGeometryLock ? QStringLiteral( "QFieldSync/is_geometry_editing_locked" ) : QStringLiteral( "QFieldSync/is_geometry_locked" ), false ).toBool();
  if ( geometryEditingLocked && !geometryEditingLockedExpressionActive )
  {
    return false;
  }

  if ( geometryEditingLockedExpressionActive )
  {
    const QString geometryEditingLockedExpression = vlayer->customProperty( !isDeprecadedGeometryLock ? QStringLiteral( "QFieldSync/geometry_editing_locked_expression" ) : QStringLiteral( "QFieldSync/geometry_locked_expression" ), QString() ).toString().trimmed();
    if ( !geometryEditingLockedExpression.isEmpty() )
    {
      QgsExpressionContext expressionContext = vlayer->createExpressionContext();
      for ( const QPair<QgsMapLayer *, QgsFeature> &selectedFeature : std::as_const( mSelectedFeatures ) )
      {
        expressionContext.setFeature( selectedFeature.second );
        QgsExpression expression( geometryEditingLockedExpression );
        expression.prepare( &expressionContext );
        if ( expression.evaluate( &expressionContext ).toBool() )
        {
          return false;
        }
      }
    }
  }

  return true;
}

bool QfMultiFeatureListModelBase::canRotateSelection() const
{
  if ( mSelectedFeatures.isEmpty() )
  {
    return false;
  }

  QgsVectorLayer *vlayer = qobject_cast<QgsVectorLayer *>( mSelectedFeatures[0].first );
  if ( !vlayer )
  {
    return false;
  }

  const bool isCapable = vlayer->dataProvider()->capabilities() & Qgis::VectorProviderCapability::ChangeGeometries;
  if ( !isCapable )
    return false;

  const bool isDeprecadedGeometryLock = vlayer->customPropertyKeys().contains( QStringLiteral( "QFieldSync/is_geometry_locked_expression_active" ) );
  const bool geometryEditingLockedExpressionActive = vlayer->customProperty( !isDeprecadedGeometryLock ? QStringLiteral( "QFieldSync/is_geometry_editing_locked_expression_active" ) : QStringLiteral( "QFieldSync/is_geometry_locked_expression_active" ), false ).toBool();
  const bool geometryEditingLocked = vlayer->readOnly() || vlayer->customProperty( !isDeprecadedGeometryLock ? QStringLiteral( "QFieldSync/is_geometry_editing_locked" ) : QStringLiteral( "QFieldSync/is_geometry_locked" ), false ).toBool();
  if ( geometryEditingLocked && !geometryEditingLockedExpressionActive )
  {
    return false;
  }

  if ( geometryEditingLockedExpressionActive )
  {
    const QString geometryEditingLockedExpression = vlayer->customProperty( !isDeprecadedGeometryLock ? QStringLiteral( "QFieldSync/geometry_editing_locked_expression" ) : QStringLiteral( "QFieldSync/geometry_locked_expression" ), QString() ).toString().trimmed();
    if ( !geometryEditingLockedExpression.isEmpty() )
    {
      QgsExpressionContext expressionContext = vlayer->createExpressionContext();
      for ( const QPair<QgsMapLayer *, QgsFeature> &selectedFeature : std::as_const( mSelectedFeatures ) )
      {
        expressionContext.setFeature( selectedFeature.second );
        QgsExpression expression( geometryEditingLockedExpression );
        expression.prepare( &expressionContext );
        if ( expression.evaluate( &expressionContext ).toBool() )
        {
          return false;
        }
      }
    }
  }

  return true;
}

bool QfMultiFeatureListModelBase::canProcessSelection() const
{
  if ( mSelectedFeatures.isEmpty() )
  {
    return false;
  }

  QgsVectorLayer *vlayer = qobject_cast<QgsVectorLayer *>( mSelectedFeatures[0].first );
  if ( !vlayer )
  {
    return false;
  }

  const bool isCapable = vlayer->dataProvider()->capabilities() & Qgis::VectorProviderCapability::ChangeGeometries;
  if ( !isCapable )
  {
    return false;
  }

  const bool isMarkupCollection = vlayer->customProperty( QStringLiteral( "QField/is_markup_collection" ), false ).toBool();
  if ( isMarkupCollection )
  {
    return false;
  }

  const bool isDeprecadedGeometryLock = vlayer->customPropertyKeys().contains( QStringLiteral( "QFieldSync/is_geometry_locked_expression_active" ) );
  const bool geometryEditingLockedExpressionActive = vlayer->customProperty( !isDeprecadedGeometryLock ? QStringLiteral( "QFieldSync/is_geometry_editing_locked_expression_active" ) : QStringLiteral( "QFieldSync/is_geometry_locked_expression_active" ), false ).toBool();
  const bool geometryEditingLocked = vlayer->readOnly() || vlayer->customProperty( !isDeprecadedGeometryLock ? QStringLiteral( "QFieldSync/is_geometry_editing_locked" ) : QStringLiteral( "QFieldSync/is_geometry_locked" ), false ).toBool();
  if ( geometryEditingLocked && !geometryEditingLockedExpressionActive )
  {
    return false;
  }

  if ( geometryEditingLockedExpressionActive )
  {
    const QString geometryEditingLockedExpression = vlayer->customProperty( !isDeprecadedGeometryLock ? QStringLiteral( "QFieldSync/geometry_editing_locked_expression" ) : QStringLiteral( "QFieldSync/geometry_locked_expression" ), QString() ).toString().trimmed();
    if ( !geometryEditingLockedExpression.isEmpty() )
    {
      QgsExpressionContext expressionContext = vlayer->createExpressionContext();
      for ( const QPair<QgsMapLayer *, QgsFeature> &selectedFeature : std::as_const( mSelectedFeatures ) )
      {
        expressionContext.setFeature( selectedFeature.second );
        QgsExpression expression( geometryEditingLockedExpression );
        expression.prepare( &expressionContext );
        if ( expression.evaluate( &expressionContext ).toBool() )
        {
          return false;
        }
      }
    }
  }

  return true;
}

bool QfMultiFeatureListModelBase::mergeSelection()
{
  if ( !canMergeSelection() )
  {
    return false;
  }

  QgsVectorLayer *vlayer = selectedLayer();
  QList<QPair<QgsMapLayer *, QgsFeature>> selectedFeatures = mSelectedFeatures;
  bool isSuccess = true;
  QgsGeometry combinedGeometry;
  for ( const auto &pair : selectedFeatures )
  {
    if ( combinedGeometry.isEmpty() )
    {
      combinedGeometry = pair.second.geometry();
      continue;
    }

    QgsGeometry geom = combinedGeometry.combine( pair.second.geometry() );
    if ( combinedGeometry.lastError().isEmpty() )
    {
      combinedGeometry = geom;
    }
    else
    {
      isSuccess = false;
      break;
    }
  }

  if ( QgsWkbTypes::isMultiType( vlayer->wkbType() ) )
  {
    // Attempt to fix merged geometries resulting in a GeometryCollection of mixed geometries
    if ( QgsWkbTypes::flatType( combinedGeometry.wkbType() ) == Qgis::WkbType::GeometryCollection )
    {
      const QgsGeometryCollection *geometryCollection = qgsgeometry_cast<const QgsGeometryCollection *>( combinedGeometry.constGet() );
      QgsGeometry fixedGeometry = QgsGeometry( geometryCollection->extractPartsByType( QgsWkbTypes::singleType( vlayer->wkbType() ) ) );
      if ( combinedGeometry.isEmpty() )
      {
        isSuccess = false;
      }
    }
  }
  else
  {
    const QgsGeometryCollection *geometryCollection = qgsgeometry_cast<const QgsGeometryCollection *>( combinedGeometry.constGet() );
    if ( ( geometryCollection && geometryCollection->partCount() > 1 ) || !combinedGeometry.convertToSingleType() )
    {
      isSuccess = false;
    }
  }

  if ( isSuccess )
  {
    const bool wasEditing = vlayer->editBuffer();
    if ( !wasEditing && !vlayer->startEditing() )
    {
      QgsMessageLog::logMessage( tr( "Cannot start editing" ), "QField", Qgis::Warning );
      return false;
    }

    QgsFeature mergedFeature = selectedFeatures[0].second;
    mergedFeature.setGeometry( combinedGeometry );
    isSuccess = vlayer->updateFeature( mergedFeature );

    if ( isSuccess )
    {
      selectedFeatures.removeFirst();
      for ( const auto &pair : std::as_const( selectedFeatures ) )
      {
        isSuccess = deleteFeature( vlayer, pair.second.id(), true );
        if ( !isSuccess )
        {
          break;
        }
      }
    }

    if ( isSuccess )
    {
      // commit changes
      isSuccess = vlayer->commitChanges( !wasEditing );
      mSelectedFeatures.clear();
      emit dataChanged( index( 0, 0 ), index( rowCount( QModelIndex() ) - 1, 0 ), QVector<int>() << QfMultiFeatureListModel::FeatureSelectedRole );
      emit selectedCountChanged();
    }
    else
    {
      if ( !vlayer->rollBack() )
      {
        QgsMessageLog::logMessage( tr( "Cannot rollback layer changes in layer %1" ).arg( vlayer->name() ), "QField", Qgis::Critical );
      }
    }
  }

  return isSuccess;
}

bool QfMultiFeatureListModelBase::deleteFeature( QgsVectorLayer *layer, QgsFeatureId fid, bool selectionAction )
{
  return QfLayerUtils::deleteFeature( QgsProject::instance(), layer, fid, selectionAction );
}

bool QfMultiFeatureListModelBase::deleteSelection()
{
  if ( !canDeleteSelection() )
  {
    return false;
  }

  QgsVectorLayer *vlayer = selectedLayer();
  const bool wasEditing = vlayer->editBuffer();
  if ( !wasEditing && !vlayer->startEditing() )
  {
    QgsMessageLog::logMessage( tr( "Cannot start editing" ), "QField", Qgis::Warning );
    return false;
  }

  const QList<QPair<QgsMapLayer *, QgsFeature>> selectedFeatures = mSelectedFeatures;
  bool isSuccess = false;
  for ( const auto &pair : selectedFeatures )
  {
    isSuccess = deleteFeature( vlayer, pair.second.id(), true );
    if ( !isSuccess )
      break;
  }

  if ( isSuccess )
  {
    // commit changes
    isSuccess = vlayer->commitChanges( !wasEditing );
  }

  if ( !isSuccess )
  {
    if ( !vlayer->rollBack() )
    {
      QgsMessageLog::logMessage( tr( "Cannot rollback layer changes in layer %1" ).arg( vlayer->name() ), "QField", Qgis::Critical );
    }
  }

  return isSuccess;
}

bool QfMultiFeatureListModelBase::duplicateFeature( QgsVectorLayer *layer, const QgsFeature &feature )
{
  if ( !feature.isValid() )
  {
    return false;
  }

  QgsFeature duplicatedFeature;
  bool isSuccess = false;

  const bool isMarkupCollection = layer->customProperty( QStringLiteral( "QField/is_markup_collection" ), false ).toBool();
  if ( isMarkupCollection )
  {
    duplicatedFeature = QgsFeature( feature.fields() );
    duplicatedFeature.setAttributes( feature.attributes() );
    duplicatedFeature.setGeometry( feature.geometry() );

    isSuccess = layer->dataProvider()->addFeature( duplicatedFeature );
    if ( isSuccess )
    {
      emit layer->featureAdded( duplicatedFeature.id() );
    }
  }
  else
  {
    duplicatedFeature = QfLayerUtils::duplicateFeature( layer, feature );
    isSuccess = duplicatedFeature.isValid();
  }

  if ( isSuccess )
  {
    QList<QPair<QgsMapLayer *, QgsFeature>> duplicatedFeatures;
    duplicatedFeatures << QPair<QgsMapLayer *, QgsFeature>( layer, duplicatedFeature );

    beginResetModel();
    mFeatures = duplicatedFeatures;
    mSelectedFeatures = duplicatedFeatures;
    endResetModel();

    emit selectedCountChanged();
  }

  return isSuccess;
}

bool QfMultiFeatureListModelBase::duplicateSelection()
{
  if ( !canDuplicateSelection() )
  {
    return false;
  }

  QgsVectorLayer *vlayer = selectedLayer();
  const QList<QPair<QgsMapLayer *, QgsFeature>> selectedFeatures = mSelectedFeatures;
  QList<QPair<QgsMapLayer *, QgsFeature>> duplicatedFeatures;
  bool isSuccess = false;

  const bool isMarkupCollection = vlayer->customProperty( QStringLiteral( "QField/is_markup_collection" ), false ).toBool();
  if ( isMarkupCollection )
  {
    for ( const auto &pair : selectedFeatures )
    {
      QgsFeature duplicatedFeature( pair.second.fields() );
      duplicatedFeature.setAttributes( pair.second.attributes() );
      duplicatedFeature.setGeometry( pair.second.geometry() );

      isSuccess = vlayer->dataProvider()->addFeature( duplicatedFeature );
      if ( isSuccess )
      {
        duplicatedFeatures << QPair<QgsVectorLayer *, QgsFeature>( vlayer, duplicatedFeature );
        emit vlayer->featureAdded( duplicatedFeature.id() );
      }
      else
      {
        break;
      }
    }
  }
  else
  {
    for ( const auto &pair : selectedFeatures )
    {
      QgsFeature duplicatedFeature = QfLayerUtils::duplicateFeature( vlayer, pair.second );
      isSuccess = duplicatedFeature.isValid();
      if ( isSuccess )
      {
        duplicatedFeatures << QPair<QgsVectorLayer *, QgsFeature>( vlayer, duplicatedFeature );
      }
      else
      {
        break;
      }
    }
  }

  if ( isSuccess )
  {
    beginResetModel();
    mFeatures = duplicatedFeatures;
    mSelectedFeatures = duplicatedFeatures;
    endResetModel();
    emit selectedCountChanged();
  }

  return isSuccess;
}

bool QfMultiFeatureListModelBase::moveSelection( const double x, const double y, const QgsPoint &destinationPoint )
{
  if ( !canMoveSelection() )
    return false;

  QgsVectorLayer *vlayer = selectedLayer();
  const bool wasEditing = vlayer->editBuffer();
  if ( !wasEditing && !vlayer->startEditing() )
  {
    QgsMessageLog::logMessage( tr( "Cannot start editing" ), "QField", Qgis::Warning );
    return false;
  }

  bool isSuccess = false;
  bool isSingleSelection = mSelectedFeatures.size() == 1;
  bool isSingleSelectionProcessed = false;
  for ( auto &pair : mSelectedFeatures )
  {
    QgsGeometry geom = pair.second.geometry();
    if ( isSingleSelection && vlayer->geometryType() == Qgis::GeometryType::Point && !destinationPoint.isEmpty() )
    {
      if ( geom.constGet() && geom.constGet()->partCount() == 1 )
      {
        QgsPoint *point = nullptr;
        if ( QgsPoint *singlePoint = dynamic_cast<QgsPoint *>( geom.get() ) )
        {
          point = singlePoint;
        }
        else if ( QgsMultiPoint *multiPoint = dynamic_cast<QgsMultiPoint *>( geom.get() ) )
        {
          point = multiPoint->pointN( 0 );
        }

        if ( point )
        {
          point->setX( destinationPoint.x() );
          point->setY( destinationPoint.y() );
          if ( QgsWkbTypes::hasZ( vlayer->wkbType() ) && !std::isnan( destinationPoint.z() ) )
          {
            point->setZ( destinationPoint.z() );
          }
          if ( QgsWkbTypes::hasZ( vlayer->wkbType() ) && !std::isnan( destinationPoint.m() ) )
          {
            point->setM( destinationPoint.m() );
          }
          isSingleSelectionProcessed = true;
        }
      }
    }

    if ( !isSingleSelectionProcessed )
    {
      geom.translate( x, y );
    }
    if ( vlayer->dataProvider() && QgsWkbTypes::flatType( vlayer->wkbType() ) == Qgis::WkbType::GeometryCollection )
    {
      // QGIS threats a geometry collection is non-spatial, which in turn prohibits geometry changes via edit buffer
      QgsGeometryMap geometryMap;
      geometryMap[pair.second.id()] = geom;
      isSuccess = vlayer->dataProvider()->changeGeometryValues( geometryMap );
      if ( isSuccess )
      {
        emit vlayer->geometryChanged( pair.second.id(), geom );
      }
    }
    else
    {
      isSuccess = vlayer->changeGeometry( pair.second.id(), geom );
    }
    if ( !isSuccess )
    {
      QgsMessageLog::logMessage( tr( "Cannot change geometry of feature %1 in %2" ).arg( pair.second.id() ).arg( vlayer->name() ), "QField", Qgis::Critical );
      break;
    }
    pair.second.setGeometry( geom );
  }

  if ( isSuccess )
  {
    // commit changes
    isSuccess = vlayer->commitChanges( !wasEditing );
  }

  if ( !isSuccess )
  {
    if ( !vlayer->rollBack() )
    {
      QgsMessageLog::logMessage( tr( "Cannot rollback layer changes in layer %1" ).arg( vlayer->name() ), "QField", Qgis::Critical );
    }
  }

  return isSuccess;
}

bool QfMultiFeatureListModelBase::rotateSelection( const double angle )
{
  if ( !canRotateSelection() )
  {
    return false;
  }

  QgsVectorLayer *vlayer = selectedLayer();
  const bool wasEditing = vlayer->editBuffer();
  if ( !wasEditing && !vlayer->startEditing() )
  {
    QgsMessageLog::logMessage( tr( "Cannot start editing" ), "QField", Qgis::Warning );
    return false;
  }

  bool isSuccess = false;
  for ( auto &pair : mSelectedFeatures )
  {
    QgsGeometry geom = pair.second.geometry();
    geom.rotate( angle, geom.centroid().asPoint() );
    pair.second.setGeometry( geom );

    if ( vlayer->dataProvider() && QgsWkbTypes::flatType( vlayer->wkbType() ) == Qgis::WkbType::GeometryCollection )
    {
      // QGIS threats a geometry collection is non-spatial, which in turn prohibits geometry changes via edit buffer
      QgsGeometryMap geometryMap;
      geometryMap[pair.second.id()] = geom;
      isSuccess = vlayer->dataProvider()->changeGeometryValues( geometryMap );
      if ( isSuccess )
      {
        emit vlayer->geometryChanged( pair.second.id(), geom );
      }
    }
    else
    {
      isSuccess = vlayer->changeGeometry( pair.second.id(), geom );
    }

    if ( !isSuccess )
    {
      QgsMessageLog::logMessage( tr( "Cannot change geometry of feature %1 in %2" ).arg( pair.second.id() ).arg( vlayer->name() ), "QField", Qgis::Critical );
      break;
    }
  }

  if ( isSuccess )
  {
    // commit changes
    isSuccess = vlayer->commitChanges( !wasEditing );
  }
  else
  {
    if ( !vlayer->rollBack() )
    {
      QgsMessageLog::logMessage( tr( "Cannot rollback layer changes in layer %1" ).arg( vlayer->name() ), "QField", Qgis::Critical );
    }
  }

  return isSuccess;
}

void QfMultiFeatureListModelBase::layerDeleted( QObject *object )
{
  int firstRowToRemove = -1;
  int count = 0;
  int currentRow = 0;

  /*
   * Features on the same layer are always subsequent.
   * We therefore can search for the first feature and
   * count all subsequent ones.
   * Once there is a feature of a different layer found
   * we can stop searching.
   */
  for ( auto it = mFeatures.constBegin(); it != mFeatures.constEnd(); it++ )
  {
    if ( it->first == object )
    {
      if ( firstRowToRemove == -1 )
        firstRowToRemove = currentRow;

      count++;
    }
    else if ( firstRowToRemove != -1 )
    {
      break;
    }
    currentRow++;
  }

  removeRows( firstRowToRemove, count );

  mSelectedFeatures.clear();
  emit selectedCountChanged();
}

void QfMultiFeatureListModelBase::featureDeleted( QgsFeatureId fid )
{
  QgsVectorLayer *l = qobject_cast<QgsVectorLayer *>( sender() );
  Q_ASSERT( l );

  mSelectedFeatures.clear();
  emit selectedCountChanged();

  int i = 0;
  for ( auto it = mFeatures.constBegin(); it != mFeatures.constEnd(); it++ )
  {
    if ( it->first == l && it->second.id() == fid )
    {
      removeRows( i, 1 );
      break;
    }
    ++i;
  }

  mFeaturesConditionalStyle.remove( QStringLiteral( "%1:%2" ).arg( l->id(), QString::number( fid ) ) );
}

void QfMultiFeatureListModelBase::attributeValueChanged( QgsFeatureId fid, int idx, const QVariant &value )
{
  QgsVectorLayer *l = qobject_cast<QgsVectorLayer *>( sender() );
  Q_ASSERT( l );

  QgsExpressionContext expressionContext = l->createExpressionContext();
  int i = 0;
  for ( auto &pair : mFeatures )
  {
    if ( pair.first == l && pair.second.id() == fid )
    {
      pair.second.setAttribute( idx, value );

      QList<int> rolesChanged = QVector<int>() << Qt::DisplayRole
                                               << QfMultiFeatureListModel::FeatureRole
                                               << QfMultiFeatureListModel::FeatureNameRole
                                               << QfMultiFeatureListModel::DeleteFeatureRole
                                               << QfMultiFeatureListModel::EditGeometryRole;

      if ( updateConditionalStylingDetails( l, pair.second, expressionContext ) )
      {
        rolesChanged << QfMultiFeatureListModel::ConditionalBackgroundColorRole
                     << QfMultiFeatureListModel::ConditionalTextColorRole
                     << QfMultiFeatureListModel::ConditionalFontBoldRole
                     << QfMultiFeatureListModel::ConditionalFontItalicRole
                     << QfMultiFeatureListModel::ConditionalFontUnderlineRole
                     << QfMultiFeatureListModel::ConditionalFontStrikeOutRole;
      }

      QModelIndex indexChanged = createIndex( i, 0 );
      emit dataChanged( indexChanged, indexChanged, rolesChanged );

      break;
    }
    i++;
  }

  for ( auto &pair : mSelectedFeatures )
  {
    if ( pair.first == l && pair.second.id() == fid )
    {
      pair.second.setAttribute( idx, value );

      emit selectedCountChanged();

      break;
    }
  }
}

void QfMultiFeatureListModelBase::geometryChanged( QgsFeatureId fid, const QgsGeometry &geometry )
{
  QgsVectorLayer *l = qobject_cast<QgsVectorLayer *>( sender() );
  Q_ASSERT( l );

  QgsExpressionContext expressionContext = l->createExpressionContext();
  int i = 0;
  for ( auto &pair : mFeatures )
  {
    if ( pair.first == l && pair.second.id() == fid )
    {
      pair.second.setGeometry( geometry );
      QList<int> rolesChanged = QVector<int>() << Qt::DisplayRole
                                               << QfMultiFeatureListModel::FeatureRole
                                               << QfMultiFeatureListModel::FeatureNameRole
                                               << QfMultiFeatureListModel::GeometryRole
                                               << QfMultiFeatureListModel::DeleteFeatureRole
                                               << QfMultiFeatureListModel::EditGeometryRole;

      if ( updateConditionalStylingDetails( l, pair.second, expressionContext ) )
      {
        rolesChanged << QfMultiFeatureListModel::ConditionalBackgroundColorRole
                     << QfMultiFeatureListModel::ConditionalTextColorRole
                     << QfMultiFeatureListModel::ConditionalFontBoldRole
                     << QfMultiFeatureListModel::ConditionalFontItalicRole
                     << QfMultiFeatureListModel::ConditionalFontUnderlineRole
                     << QfMultiFeatureListModel::ConditionalFontStrikeOutRole;
      }

      QModelIndex indexChanged = createIndex( i, 0 );
      emit dataChanged( indexChanged, indexChanged, rolesChanged );

      break;
    }
    i++;
  }

  for ( auto &pair : mSelectedFeatures )
  {
    if ( pair.first == l && pair.second.id() == fid )
    {
      pair.second.setGeometry( geometry );

      emit selectedCountChanged();

      break;
    }
  }
}

bool QfMultiFeatureListModelBase::updateConditionalStylingDetails( QgsVectorLayer *vectorLayer, const QgsFeature &feature, QgsExpressionContext &expressionContext )
{
  if ( !vectorLayer->conditionalStyles()->rowStyles().isEmpty() )
  {
    const QString featureUniqueKey = QStringLiteral( "%1:%2" ).arg( vectorLayer->id(), QString::number( feature.id() ) );

    expressionContext.setFeature( feature );
    const QList<QgsConditionalStyle> styles = QgsConditionalStyle::matchingConditionalStyles( vectorLayer->conditionalStyles()->rowStyles(), QVariant(), expressionContext );
    if ( !styles.isEmpty() )
    {
      QgsConditionalStyle rowStyle = QgsConditionalStyle::compressStyles( styles );
      mFeaturesConditionalStyle[featureUniqueKey] = rowStyle;
    }
    else
    {
      mFeaturesConditionalStyle.remove( featureUniqueKey );
    }

    return true;
  }

  return false;
}
```


