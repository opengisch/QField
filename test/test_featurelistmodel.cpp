/***************************************************************************
                        test_featurelistmodel
                        --------------------
  begin                : January 2026
  copyright            : (C) 2026 by Kaustuv Pokharel
  email                : kaustuv@opengis.ch
***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/


#include "catch2.h"
#include "qffeaturelistmodel.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <qgsfeature.h>
#include <qgsgeometry.h>
#include <qgsproject.h>
#include <qgsvectorlayer.h>

#include <memory>


TEST_CASE( "FeatureListModel validation checks" )
{
  QfFeatureListModel featureListModel;

  REQUIRE( featureListModel.rowCount() == 0 );
  REQUIRE_FALSE( featureListModel.getFeatureFromKeyValue( QVariant( 1 ) ).isValid() );
  REQUIRE_FALSE( featureListModel.getFeatureById( 1 ).isValid() );
  REQUIRE( featureListModel.findKey( QVariant( 1 ) ) == -1 );
  REQUIRE( featureListModel.findDisplayValueMatches( QStringLiteral( "t" ) ).isEmpty() );
}

TEST_CASE( "FeatureListModel accent-insensitive search" )
{
  if ( !QCoreApplication::instance() )
  {
    static int applicationArgumentCount = 1;
    static char applicationArgumentZero[] = "qfield-tests";
    static char *applicationArgumentValues[] = { applicationArgumentZero, nullptr };
    static QCoreApplication coreApplication( applicationArgumentCount, applicationArgumentValues );
    Q_UNUSED( coreApplication );
  }

  static const int maximumWaitTimeMilliseconds = 5000;

  std::unique_ptr<QgsVectorLayer> vectorLayerDummy(
    new QgsVectorLayer(
      "Point?crs=epsg:4326&field=key:integer&field=name:string",
      "test",
      "memory" ) );

  REQUIRE( vectorLayerDummy->isValid() );

  QgsFeature accentedFeature( vectorLayerDummy->fields() );
  accentedFeature.setAttribute( "key", 1 );
  accentedFeature.setAttribute( "name", QString::fromUtf8( "Béziers" ) );
  accentedFeature.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( 0, 0 ) ) );

  QgsFeature otherFeature( vectorLayerDummy->fields() );
  otherFeature.setAttribute( "key", 2 );
  otherFeature.setAttribute( "name", QStringLiteral( "Bricks" ) );
  otherFeature.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( 1, 1 ) ) );

  vectorLayerDummy->startEditing();
  vectorLayerDummy->addFeature( accentedFeature );
  vectorLayerDummy->addFeature( otherFeature );
  vectorLayerDummy->commitChanges();

  QfFeatureListModel featureListModel;
  featureListModel.setKeyField( QStringLiteral( "key" ) );
  featureListModel.setDisplayValueField( QStringLiteral( "name" ) );
  featureListModel.setCurrentLayer( vectorLayerDummy.get() );

  // Wait for initial population (timer and gatherer thread)
  {
    QElapsedTimer waitForPopulationTimer;
    waitForPopulationTimer.start();
    while ( featureListModel.rowCount() != 2 && waitForPopulationTimer.elapsed() < maximumWaitTimeMilliseconds )
    {
      QCoreApplication::processEvents( QEventLoop::AllEvents, 50 );
    }
    REQUIRE( featureListModel.rowCount() == 2 );
  }

  // Searching without the accent still matches the accented value ("bez" -> "Béziers")
  {
    featureListModel.setSearchTerm( QStringLiteral( "bez" ) );

    QElapsedTimer waitForSearchTimer;
    waitForSearchTimer.start();
    while ( featureListModel.rowCount() != 1 && waitForSearchTimer.elapsed() < maximumWaitTimeMilliseconds )
    {
      QCoreApplication::processEvents( QEventLoop::AllEvents, 50 );
    }

    REQUIRE( featureListModel.rowCount() == 1 );
    REQUIRE( featureListModel.dataFromRowIndex( 0, QfFeatureListModel::DisplayStringRole ).toString() == QString::fromUtf8( "Béziers" ) );
    REQUIRE( featureListModel.findKey( QVariant( 1 ) ) >= 0 );
  }
}

TEST_CASE( "FeatureListModel behaviours" )
{
  if ( !QCoreApplication::instance() )
  {
    static int applicationArgumentCount = 1;
    static char applicationArgumentZero[] = "qfield-tests";
    static char *applicationArgumentValues[] = { applicationArgumentZero, nullptr };
    static QCoreApplication coreApplication( applicationArgumentCount, applicationArgumentValues );
    Q_UNUSED( coreApplication );
  }

  static const int maximumWaitTimeMilliseconds = 5000;

  std::unique_ptr<QgsVectorLayer> vectorLayerDummy(
    new QgsVectorLayer(
      "Point?crs=epsg:4326&field=key:integer&field=name:string&field=grp:string",
      "test",
      "memory" ) );

  REQUIRE( vectorLayerDummy->isValid() );

  QgsFeature featureOne( vectorLayerDummy->fields() );
  featureOne.setAttribute( "key", 2 );
  featureOne.setAttribute( "name", "One" );
  featureOne.setAttribute( "grp", "B" );
  featureOne.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( 0, 0 ) ) );

  QgsFeature featureTwo( vectorLayerDummy->fields() );
  featureTwo.setAttribute( "key", 1 );
  featureTwo.setAttribute( "name", "Two" );
  featureTwo.setAttribute( "grp", "A" );
  featureTwo.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( 1, 1 ) ) );

  QgsFeature featureThree( vectorLayerDummy->fields() );
  featureThree.setAttribute( "key", 3 );
  featureThree.setAttribute( "name", "Three" );
  featureThree.setAttribute( "grp", "A" );
  featureThree.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( 2, 2 ) ) );

  vectorLayerDummy->startEditing();
  vectorLayerDummy->addFeature( featureOne );
  vectorLayerDummy->addFeature( featureTwo );
  vectorLayerDummy->addFeature( featureThree );
  vectorLayerDummy->commitChanges();

  QfFeatureListModel featureListModel;
  featureListModel.setKeyField( QStringLiteral( "key" ) );
  featureListModel.setDisplayValueField( QStringLiteral( "name" ) );
  featureListModel.setGroupField( QStringLiteral( "grp" ) );
  featureListModel.setCurrentLayer( vectorLayerDummy.get() );

  // Wait for initial population (timer and gatherer thread)
  {
    QElapsedTimer waitForPopulationTimer;
    waitForPopulationTimer.start();
    while ( featureListModel.rowCount() != 3 && waitForPopulationTimer.elapsed() < maximumWaitTimeMilliseconds )
    {
      QCoreApplication::processEvents( QEventLoop::AllEvents, 50 );
    }
    REQUIRE( featureListModel.rowCount() == 3 );
  }

  // Roles and lookups
  {
    const int rowIndexForKeyOne = featureListModel.findKey( QVariant( 1 ) );
    REQUIRE( rowIndexForKeyOne >= 0 );

    REQUIRE( featureListModel.dataFromRowIndex( rowIndexForKeyOne, QfFeatureListModel::KeyFieldRole ).toInt() == 1 );
    REQUIRE( featureListModel.dataFromRowIndex( rowIndexForKeyOne, QfFeatureListModel::DisplayStringRole ).toString() == QStringLiteral( "Two" ) );
    REQUIRE( featureListModel.dataFromRowIndex( rowIndexForKeyOne, QfFeatureListModel::GroupFieldRole ).toString() == QStringLiteral( "A" ) );

    const QgsFeature featureFetchedByKeyValue = featureListModel.getFeatureFromKeyValue( QVariant( 3 ) );
    REQUIRE( featureFetchedByKeyValue.isValid() );
    REQUIRE( featureFetchedByKeyValue.attribute( "name" ).toString() == QStringLiteral( "Three" ) );

    const QgsFeatureId featureIdForKeyOne = featureListModel.dataFromRowIndex( rowIndexForKeyOne, QfFeatureListModel::FeatureIdRole ).value<QgsFeatureId>();

    const QgsFeature featureFetchedById = featureListModel.getFeatureById( featureIdForKeyOne );
    REQUIRE( featureFetchedById.isValid() );
    REQUIRE( featureFetchedById.attribute( "key" ).toInt() == 1 );
  }

  // Prefix matching behaviour
  {
    const QList<int> matchedRowIndices = featureListModel.findDisplayValueMatches( QStringLiteral( " t " ) );
    REQUIRE( matchedRowIndices.size() == 2 );

    const QString firstMatchLower = featureListModel.dataFromRowIndex( matchedRowIndices.at( 0 ), QfFeatureListModel::DisplayStringRole ).toString().trimmed().toLower();
    const QString secondMatchLower = featureListModel.dataFromRowIndex( matchedRowIndices.at( 1 ), QfFeatureListModel::DisplayStringRole ).toString().trimmed().toLower();

    REQUIRE( firstMatchLower.startsWith( QStringLiteral( "t" ) ) );
    REQUIRE( secondMatchLower.startsWith( QStringLiteral( "t" ) ) );
  }

  // addNull behaviour
  {
    featureListModel.setAddNull( true );

    QElapsedTimer waitForNullTimer;
    waitForNullTimer.start();
    while ( featureListModel.rowCount() != 4 && waitForNullTimer.elapsed() < maximumWaitTimeMilliseconds )
    {
      QCoreApplication::processEvents( QEventLoop::AllEvents, 50 );
    }

    REQUIRE( featureListModel.rowCount() == 4 );
    REQUIRE( featureListModel.dataFromRowIndex( 0, QfFeatureListModel::DisplayStringRole ).toString() == QStringLiteral( "NULL" ) );

    // Current implementation, if key not found and addNull enabled -> returns 0
    REQUIRE( featureListModel.findKey( QVariant( 999 ) ) == 0 );

    featureListModel.setAddNull( false );
  }

  // filterExpression behaviour
  {
    featureListModel.setFilterExpression( QStringLiteral( "\"grp\" = 'A'" ) );

    QElapsedTimer waitForFilterTimer;
    waitForFilterTimer.start();
    while ( featureListModel.rowCount() != 2 && waitForFilterTimer.elapsed() < maximumWaitTimeMilliseconds )
    {
      QCoreApplication::processEvents( QEventLoop::AllEvents, 50 );
    }

    REQUIRE( featureListModel.rowCount() == 2 );
    REQUIRE( featureListModel.findKey( QVariant( 1 ) ) >= 0 );
    REQUIRE( featureListModel.findKey( QVariant( 3 ) ) >= 0 );
    REQUIRE( featureListModel.findKey( QVariant( 2 ) ) == -1 );

    featureListModel.setFilterExpression( QString() );

    QElapsedTimer waitForUnfilterTimer;
    waitForUnfilterTimer.start();
    while ( featureListModel.rowCount() != 3 && waitForUnfilterTimer.elapsed() < maximumWaitTimeMilliseconds )
    {
      QCoreApplication::processEvents( QEventLoop::AllEvents, 50 );
    }

    REQUIRE( featureListModel.rowCount() == 3 );
  }

  // orderByValue behaviour (wait for sorted first item, not rowCount)
  {
    featureListModel.setOrderByValue( true );

    QElapsedTimer waitForSortTimer;
    waitForSortTimer.start();
    while ( waitForSortTimer.elapsed() < maximumWaitTimeMilliseconds )
    {
      const QString firstRowDisplayLower = featureListModel.dataFromRowIndex( 0, QfFeatureListModel::DisplayStringRole ).toString().toLower();
      if ( firstRowDisplayLower == QStringLiteral( "three" ) )
      {
        break;
      }

      QCoreApplication::processEvents( QEventLoop::AllEvents, 50 );
    }

    REQUIRE( featureListModel.dataFromRowIndex( 0, QfFeatureListModel::DisplayStringRole ).toString().toLower() == QStringLiteral( "three" ) );
  }

  // orderByField behaviour (wait for sorted first item, not rowCount)
  {
    featureListModel.setOrderByField( true );
    featureListModel.setOrderByFieldName( QStringLiteral( "name" ) );
    featureListModel.setGroupField( "" );

    QElapsedTimer waitForSortTimer;
    waitForSortTimer.start();
    while ( waitForSortTimer.elapsed() < maximumWaitTimeMilliseconds )
    {
      const QString firstRowDisplayLower = featureListModel.dataFromRowIndex( 0, QfFeatureListModel::DisplayStringRole ).toString();
      if ( firstRowDisplayLower == QStringLiteral( "one" ) )
      {
        break;
      }

      QCoreApplication::processEvents( QEventLoop::AllEvents, 50 );
    }

    featureListModel.setGroupField( "grp" );

    REQUIRE( featureListModel.dataFromRowIndex( 0, QfFeatureListModel::DisplayStringRole ).toString().toLower() == QStringLiteral( "one" ) );
    REQUIRE( featureListModel.dataFromRowIndex( 1, QfFeatureListModel::DisplayStringRole ).toString().toLower() == QStringLiteral( "three" ) );
    REQUIRE( featureListModel.dataFromRowIndex( 2, QfFeatureListModel::DisplayStringRole ).toString().toLower() == QStringLiteral( "two" ) );
  }

  // Layer change triggers reload (featureAdded gives reload)
  {
    QgsFeature featureFour( vectorLayerDummy->fields() );
    featureFour.setAttribute( "key", 4 );
    featureFour.setAttribute( "name", "Four" );
    featureFour.setAttribute( "grp", "C" );
    featureFour.setGeometry( QgsGeometry::fromPointXY( QgsPointXY( 3, 3 ) ) );

    vectorLayerDummy->startEditing();
    vectorLayerDummy->addFeature( featureFour );
    vectorLayerDummy->commitChanges();

    QElapsedTimer waitForAddTimer;
    waitForAddTimer.start();
    while ( featureListModel.rowCount() != 4 && waitForAddTimer.elapsed() < maximumWaitTimeMilliseconds )
    {
      QCoreApplication::processEvents( QEventLoop::AllEvents, 50 );
    }

    REQUIRE( featureListModel.rowCount() == 4 );
    REQUIRE( featureListModel.findKey( QVariant( 4 ) ) >= 0 );
  }
}

TEST_CASE( "FeatureListModel unique values" )
{
  if ( !QCoreApplication::instance() )
  {
    static int applicationArgumentCount = 1;
    static char applicationArgumentZero[] = "qfield-tests";
    static char *applicationArgumentValues[] = { applicationArgumentZero, nullptr };
    static QCoreApplication coreApplication( applicationArgumentCount, applicationArgumentValues );
    Q_UNUSED( coreApplication );
  }

  static const int maximumWaitTimeMilliseconds = 5000;

  std::unique_ptr<QgsVectorLayer> vectorLayerDummy(
    new QgsVectorLayer(
      "Point?crs=epsg:4326&field=species:string",
      "test",
      "memory" ) );

  REQUIRE( vectorLayerDummy->isValid() );

  vectorLayerDummy->startEditing();
  for ( const QVariant &species : { QVariant( "oak" ), QVariant( "pine" ), QVariant( "oak" ), QVariant( "birch" ), QVariant( "pine" ), QVariant() } )
  {
    QgsFeature feature( vectorLayerDummy->fields() );
    feature.setAttribute( "species", species );
    vectorLayerDummy->addFeature( feature );
  }
  vectorLayerDummy->commitChanges();

  QfFeatureListModel featureListModel;
  featureListModel.setKeyField( QStringLiteral( "species" ) );
  featureListModel.setDisplayValueField( QStringLiteral( "species" ) );
  featureListModel.setOrderByValue( true );
  featureListModel.setUniqueValues( true );
  featureListModel.setCurrentLayer( vectorLayerDummy.get() );

  QElapsedTimer waitForPopulationTimer;
  waitForPopulationTimer.start();
  while ( featureListModel.rowCount() != 3 && waitForPopulationTimer.elapsed() < maximumWaitTimeMilliseconds )
  {
    QCoreApplication::processEvents( QEventLoop::AllEvents, 50 );
  }

  // Duplicated values are only listed once and NULL values are skipped
  REQUIRE( featureListModel.rowCount() == 3 );
  REQUIRE( featureListModel.dataFromRowIndex( 0, QfFeatureListModel::DisplayStringRole ).toString() == QStringLiteral( "birch" ) );
  REQUIRE( featureListModel.dataFromRowIndex( 1, QfFeatureListModel::DisplayStringRole ).toString() == QStringLiteral( "oak" ) );
  REQUIRE( featureListModel.dataFromRowIndex( 2, QfFeatureListModel::DisplayStringRole ).toString() == QStringLiteral( "pine" ) );
  REQUIRE( featureListModel.findKey( QStringLiteral( "oak" ) ) == 1 );
}

TEST_CASE( "FeatureListModel reload picks up changes in layers read by the filter expression" )
{
  if ( !QCoreApplication::instance() )
  {
    static int applicationArgumentCount = 1;
    static char applicationArgumentZero[] = "qfield-tests";
    static char *applicationArgumentValues[] = { applicationArgumentZero, nullptr };
    static QCoreApplication coreApplication( applicationArgumentCount, applicationArgumentValues );
    Q_UNUSED( coreApplication );
  }

  static const int maximumWaitTimeMilliseconds = 5000;

  QgsVectorLayer *listLayer = new QgsVectorLayer( "None?field=key:integer&field=name:string", "list", "memory" );
  QgsVectorLayer *parentLayer = new QgsVectorLayer( "None?field=uuid:string&field=allowed:integer", "parent", "memory" );
  REQUIRE( listLayer->isValid() );
  REQUIRE( parentLayer->isValid() );

  QgsFeature red( listLayer->fields() );
  red.setAttribute( "key", 1 );
  red.setAttribute( "name", "red" );
  QgsFeature green( listLayer->fields() );
  green.setAttribute( "key", 2 );
  green.setAttribute( "name", "green" );
  listLayer->startEditing();
  listLayer->addFeature( red );
  listLayer->addFeature( green );
  listLayer->commitChanges();

  QgsFeature parent( parentLayer->fields() );
  parent.setAttribute( "uuid", "b1" );
  parent.setAttribute( "allowed", 1 );
  parentLayer->startEditing();
  parentLayer->addFeature( parent );
  parentLayer->commitChanges();

  QgsProject::instance()->addMapLayers( { listLayer, parentLayer } );

  std::unique_ptr<QgsVectorLayer> childLayer( new QgsVectorLayer( "None?field=parent_uuid:string", "child", "memory" ) );
  QgsFeature child( childLayer->fields() );
  child.setAttribute( "parent_uuid", "b1" );

  QfFeatureListModel featureListModel;
  featureListModel.setKeyField( QStringLiteral( "key" ) );
  featureListModel.setDisplayValueField( QStringLiteral( "name" ) );
  featureListModel.setFilterExpression( QStringLiteral( "\"key\" = attribute(get_feature('parent', 'uuid', current_value('parent_uuid')), 'allowed')" ) );
  featureListModel.setCurrentFormFeature( child );
  featureListModel.setCurrentLayer( listLayer );

  {
    QElapsedTimer waitForPopulationTimer;
    waitForPopulationTimer.start();
    while ( featureListModel.findKey( QVariant( 1 ) ) == -1 && waitForPopulationTimer.elapsed() < maximumWaitTimeMilliseconds )
    {
      QCoreApplication::processEvents( QEventLoop::AllEvents, 50 );
    }
    REQUIRE( featureListModel.rowCount() == 1 );
    REQUIRE( featureListModel.findKey( QVariant( 1 ) ) == 0 );
  }

  QgsFeature savedParent;
  REQUIRE( parentLayer->getFeatures().nextFeature( savedParent ) );
  parentLayer->startEditing();
  REQUIRE( parentLayer->changeAttributeValue( savedParent.id(), parentLayer->fields().indexOf( "allowed" ), 2 ) );
  REQUIRE( parentLayer->commitChanges() );

  featureListModel.reload();

  {
    QElapsedTimer waitForReloadTimer;
    waitForReloadTimer.start();
    while ( featureListModel.findKey( QVariant( 2 ) ) == -1 && waitForReloadTimer.elapsed() < maximumWaitTimeMilliseconds )
    {
      QCoreApplication::processEvents( QEventLoop::AllEvents, 50 );
    }
    REQUIRE( featureListModel.rowCount() == 1 );
    REQUIRE( featureListModel.findKey( QVariant( 2 ) ) == 0 );
    REQUIRE( featureListModel.findKey( QVariant( 1 ) ) == -1 );
  }

  QgsProject::instance()->removeMapLayers( QStringList() << listLayer->id() << parentLayer->id() );
}
