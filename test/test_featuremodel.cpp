/***************************************************************************
                        test_featuremodel.h
                        --------------------
  begin                : Oct 2022
  copyright            : (C) 2022 by Mathieu Pellerin
  email                : mathieu@opengis.ch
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
#include "qfappexpressioncontextscopesgenerator.h"
#include "qffeaturemodel.h"
#include "qfgnsspositioninformation.h"

#include <QAbstractItemModelTester>
#include <QThread>
#include <qgsvectorlayer.h>

/*TEST_CASE( "FeatureModel GNSS position default value" )
{
  std::unique_ptr<QgsVectorLayer> layer = std::make_unique<QgsVectorLayer>( QStringLiteral( "Point?crs=EPSG:4326&field=name:text&field=horizontal_accuracy:double(12,6)&field=vertical_accuracy:double(12,6)" ), QStringLiteral( "vl" ), QStringLiteral( "memory" ) );
  layer->setDefaultValueDefinition( 1, QgsDefaultValue( QStringLiteral( "@position_horizontal_accuracy" ), true ) );
  layer->setDefaultValueDefinition( 2, QgsDefaultValue( QStringLiteral( "@position_vertical_accuracy" ), true ) );
  std::unique_ptr<QfFeatureModel> featureModel = std::make_unique<QfFeatureModel>();

  std::unique_ptr<QfAppExpressionContextScopesGenerator> appExpressionContextScopesGenerator = std::make_unique<QfAppExpressionContextScopesGenerator>();
  featureModel->setAppExpressionContextScopesGenerator( appExpressionContextScopesGenerator.get() );

  QfGnssPositionInformation position( 1.1, 2.2, 50.0, 50.0, 0.0, QList<QgsSatelliteInfo>(), 0, 0, 0, 5.5, 10.5, QDateTime(), QChar(), 0, 100 );

  featureModel->setCurrentLayer( layer.get() );
  featureModel->appExpressionContextScopesGenerator()->setPositionInformation( position );
  featureModel->appExpressionContextScopesGenerator()->setPositionLocked( true );
  featureModel->resetFeature();
  featureModel->resetAttributes();
  featureModel->setData( featureModel->index( 0, 0 ), QStringLiteral( "created" ), QfFeatureModel::AttributeValue );
  featureModel->create();

  QgsFeature feature = featureModel->feature();
  REQUIRE( feature.attribute( 0 ).toString() == QStringLiteral( "created" ) );
  REQUIRE( feature.attribute( 1 ).toDouble() == 5.5 );
  REQUIRE( feature.attribute( 2 ).toDouble() == 10.5 );

  featureModel->setData( featureModel->index( 0, 0 ), QStringLiteral( "updated" ), QfFeatureModel::AttributeValue );
  featureModel->save();

  feature = featureModel->feature();
  REQUIRE( feature.attribute( 0 ).toString() == QStringLiteral( "updated" ) );
  REQUIRE( feature.attribute( 1 ).toDouble() == 5.5 );
  REQUIRE( feature.attribute( 2 ).toDouble() == 10.5 );

  std::unique_ptr<QfFeatureModel> modelTest = std::make_unique<QfFeatureModel>();
  std::unique_ptr<QAbstractItemModelTester> modelTester = std::make_unique<QAbstractItemModelTester>( modelTest.get(), QAbstractItemModelTester::FailureReportingMode::Fatal );
}*/

TEST_CASE( "FeatureModel default value field compatibility" )
{
  std::unique_ptr<QgsVectorLayer> layer = std::make_unique<QgsVectorLayer>( QStringLiteral( "Point?crs=EPSG:4326&field=inputtext:text&field=nbtext:text&field=nbdouble:double(12,6)" ), QStringLiteral( "vl" ), QStringLiteral( "memory" ) );
  layer->setDefaultValueDefinition( 1, QgsDefaultValue( QStringLiteral( "coalesce(\"inputtext\", '0') + 123" ), true ) );
  layer->setDefaultValueDefinition( 2, QgsDefaultValue( QStringLiteral( "coalesce(\"inputtext\", '0') || '123'" ), true ) );
  std::unique_ptr<QfFeatureModel> featureModel = std::make_unique<QfFeatureModel>();

  featureModel->setCurrentLayer( layer.get() );
  featureModel->resetFeature();
  featureModel->resetAttributes();
  featureModel->setData( featureModel->index( 0, 0 ), QStringLiteral( "0" ), QfFeatureModel::AttributeValue );
  featureModel->create();

  QgsFeature feature = featureModel->feature();
  REQUIRE( feature.attribute( 1 ).userType() == layer->fields().at( 1 ).type() );
  REQUIRE( feature.attribute( 1 ).toString() == QStringLiteral( "123" ) );
  REQUIRE( feature.attribute( 2 ).userType() == layer->fields().at( 2 ).type() );
  REQUIRE( feature.attribute( 2 ).toDouble() == 123.0 );

  featureModel->setData( featureModel->index( 0, 0 ), QStringLiteral( "123" ), QfFeatureModel::AttributeValue );

  // Start editing outside of the model and do not flush buffer to get updated default value attribute type
  layer->startEditing();
  featureModel->save( false );
  feature = featureModel->feature();
  REQUIRE( feature.attribute( 1 ).userType() == layer->fields().at( 1 ).type() );
  REQUIRE( feature.attribute( 1 ).toString() == QStringLiteral( "246" ) );
  REQUIRE( feature.attribute( 2 ).userType() == layer->fields().at( 2 ).type() );
  REQUIRE( feature.attribute( 2 ).toDouble() == 123123.0 );
  layer->commitChanges();
}

TEST_CASE( "FeatureModel up-to-date default value on create()" )
{
  std::unique_ptr<QgsVectorLayer> layer = std::make_unique<QgsVectorLayer>( QStringLiteral( "Point?crs=EPSG:4326&field=nbdouble:double(12,6)" ), QStringLiteral( "vl" ), QStringLiteral( "memory" ) );
  layer->setDefaultValueDefinition( 0, QgsDefaultValue( QStringLiteral( "epoch(now())" ), true ) );
  std::unique_ptr<QfFeatureModel> featureModel = std::make_unique<QfFeatureModel>();

  featureModel->setCurrentLayer( layer.get() );
  featureModel->resetFeature();
  featureModel->resetAttributes();
  QgsFeature feature = featureModel->feature();
  const double attributeValue = feature.attribute( 0 ).toDouble();
  REQUIRE( attributeValue > 0 );

  QThread::msleep( 1000 );

  featureModel->create();
  feature = featureModel->feature();
  const double createdAttributeValue = feature.attribute( 0 ).toDouble();
  REQUIRE( createdAttributeValue > attributeValue );
}
