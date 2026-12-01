/***************************************************************************
                        test_distancearea.cpp
                        --------------------
  begin                : November 2026
  copyright            : (C) 2026 by Mohsen Dehghanzadeh
  email                : mohsen@opengis.ch
***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#define QFIELDTEST_MAIN
#include "catch2.h"
#include "qfdistancearea.h"
#include "qfrubberbandmodel.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <qgis.h>
#include <qgscoordinatereferencesystem.h>
#include <qgspoint.h>
#include <qgsproject.h>

#include <cmath>

TEST_CASE( "DistanceArea" )
{
  QfRubberbandModel model;
  QfDistanceArea distanceArea;
  distanceArea.setRubberbandModel( &model );

  SECTION( "Length" )
  {
    model.setGeometryType( Qgis::GeometryType::Line );
    model.addVertexFromPoint( QgsPoint( 0, 0, 0 ) );
    model.setCurrentCoordinate( QgsPoint( 10, 0, 10 ) );

    REQUIRE( distanceArea.length() == Catch::Approx( 10.0 ) );
    REQUIRE( distanceArea.segmentLength() == Catch::Approx( 10.0 ) );

    distanceArea.setUseZValues( true );

    REQUIRE( distanceArea.length() == Catch::Approx( std::sqrt( 200.0 ) ) );
    REQUIRE( distanceArea.segmentLength() == Catch::Approx( std::sqrt( 200.0 ) ) );
  }

  SECTION( "Area" )
  {
    model.setGeometryType( Qgis::GeometryType::Polygon );
    model.addVertexFromPoint( QgsPoint( 0, 0, 0 ) );
    model.addVertexFromPoint( QgsPoint( 10, 0, 0 ) );
    model.setCurrentCoordinate( QgsPoint( 0, 10, 10 ) );

    REQUIRE( distanceArea.area() == Catch::Approx( 50.0 ) );
    REQUIRE( distanceArea.perimeter() == Catch::Approx( 20.0 + std::sqrt( 200.0 ) ) );

    distanceArea.setUseZValues( true );

    REQUIRE( distanceArea.area() == Catch::Approx( 50.0 * std::sqrt( 2.0 ) ) );
    REQUIRE( distanceArea.perimeter() == Catch::Approx( 10.0 + std::sqrt( 300.0 ) + std::sqrt( 200.0 ) ) );
  }
}

TEST_CASE( "DistanceArea Validity" )
{
  QfRubberbandModel model;
  QfDistanceArea distanceArea;
  distanceArea.setRubberbandModel( &model );

  SECTION( "WithoutRubberbandModel" )
  {
    const QfDistanceArea unboundDistanceArea;
    REQUIRE_FALSE( unboundDistanceArea.lengthValid() );
    REQUIRE_FALSE( unboundDistanceArea.perimeterValid() );
    REQUIRE_FALSE( unboundDistanceArea.areaValid() );
    REQUIRE( std::isnan( unboundDistanceArea.length() ) );
    REQUIRE( std::isnan( unboundDistanceArea.perimeter() ) );
    REQUIRE( std::isnan( unboundDistanceArea.area() ) );
    REQUIRE( std::isnan( unboundDistanceArea.segmentLength() ) );
    REQUIRE( std::isnan( unboundDistanceArea.azimuth() ) );
  }

  SECTION( "LineNeedsTwoVertices" )
  {
    REQUIRE( model.vertexCount() == 1 );
    REQUIRE_FALSE( distanceArea.lengthValid() );
    REQUIRE( std::isnan( distanceArea.segmentLength() ) );
    REQUIRE( std::isnan( distanceArea.azimuth() ) );

    model.addVertexFromPoint( QgsPoint( 0, 0 ) );

    REQUIRE( model.vertexCount() == 2 );
    REQUIRE( distanceArea.lengthValid() );
    REQUIRE_FALSE( distanceArea.perimeterValid() );
    REQUIRE_FALSE( distanceArea.areaValid() );
  }

  SECTION( "PolygonNeedsThreeVertices" )
  {
    model.setGeometryType( Qgis::GeometryType::Polygon );
    model.addVertexFromPoint( QgsPoint( 0, 0 ) );
    model.setCurrentCoordinate( QgsPoint( 30, 0 ) );

    REQUIRE( distanceArea.lengthValid() );
    REQUIRE_FALSE( distanceArea.perimeterValid() );
    REQUIRE_FALSE( distanceArea.areaValid() );

    model.addVertex();
    model.setCurrentCoordinate( QgsPoint( 30, 40 ) );

    REQUIRE( model.vertexCount() == 3 );
    REQUIRE( distanceArea.perimeterValid() );
    REQUIRE( distanceArea.areaValid() );
  }

  SECTION( "PointIsNeverMeasured" )
  {
    model.setGeometryType( Qgis::GeometryType::Point );
    model.addVertexFromPoint( QgsPoint( 0, 0 ) );
    model.addVertexFromPoint( QgsPoint( 30, 0 ) );
    model.setCurrentCoordinate( QgsPoint( 30, 40 ) );

    REQUIRE_FALSE( distanceArea.lengthValid() );
    REQUIRE_FALSE( distanceArea.perimeterValid() );
    REQUIRE_FALSE( distanceArea.areaValid() );
  }
}

TEST_CASE( "DistanceArea Segments" )
{
  QfRubberbandModel model;
  QfDistanceArea distanceArea;
  distanceArea.setRubberbandModel( &model );

  model.addVertexFromPoint( QgsPoint( 0, 0, 0 ) );
  model.addVertexFromPoint( QgsPoint( 30, 0, 0 ) );
  model.setCurrentCoordinate( QgsPoint( 30, 40, 30 ) );

  SECTION( "SegmentLengthIsTheLastSegmentOnly" )
  {
    REQUIRE( distanceArea.length() == Catch::Approx( 70.0 ) );
    REQUIRE( distanceArea.segmentLength() == Catch::Approx( 40.0 ) );

    distanceArea.setUseZValues( true );

    REQUIRE( distanceArea.length() == Catch::Approx( 80.0 ) );
    REQUIRE( distanceArea.segmentLength() == Catch::Approx( 50.0 ) );
  }

  SECTION( "AzimuthOfTheLastSegment" )
  {
    REQUIRE( distanceArea.azimuth() == Catch::Approx( 0.0 ) );

    model.setCurrentCoordinate( QgsPoint( 70, 0 ) );
    REQUIRE( distanceArea.azimuth() == Catch::Approx( 90.0 ) );

    model.setCurrentCoordinate( QgsPoint( 30, -40 ) );
    REQUIRE( distanceArea.azimuth() == Catch::Approx( 180.0 ) );

    model.setCurrentCoordinate( QgsPoint( -10, 0 ) );
    REQUIRE( distanceArea.azimuth() == Catch::Approx( -90.0 ) );
  }

  SECTION( "AzimuthIgnoresZValues" )
  {
    distanceArea.setUseZValues( true );

    REQUIRE( distanceArea.azimuth() == Catch::Approx( 0.0 ) );
  }

  SECTION( "PerimeterClosesTheRing" )
  {
    model.setGeometryType( Qgis::GeometryType::Polygon );

    REQUIRE( distanceArea.perimeter() == Catch::Approx( 120.0 ) );
    REQUIRE( distanceArea.area() == Catch::Approx( 600.0 ) );
  }
}

TEST_CASE( "DistanceArea Ellipsoid" )
{
  const QgsCoordinateReferenceSystem mercator( QStringLiteral( "EPSG:3857" ) );
  const QgsCoordinateReferenceSystem wgs84( QStringLiteral( "EPSG:4326" ) );

  QgsProject project;
  project.setCrs( mercator );

  QfRubberbandModel model;
  model.setCrs( mercator );

  QfDistanceArea distanceArea;
  distanceArea.setRubberbandModel( &model );

  SECTION( "ProjectEllipsoidMeasuresOnTheGround" )
  {
    project.setEllipsoid( QStringLiteral( "EPSG:7030" ) );
    distanceArea.setProject( &project );
    distanceArea.setCrs( mercator );

    model.setGeometryType( Qgis::GeometryType::Polygon );
    model.addVertexFromPoint( QgsPoint( 1000000, 5860000 ) );
    model.setCurrentCoordinate( QgsPoint( 1000100, 5860000 ) );

    REQUIRE( distanceArea.lengthUnits() == Qgis::DistanceUnit::Meters );
    REQUIRE( distanceArea.areaUnits() == Qgis::AreaUnit::SquareMeters );
    REQUIRE( distanceArea.length() == Catch::Approx( 68.96357601104404 ) );

    model.addVertex();
    model.setCurrentCoordinate( QgsPoint( 1000100, 5860100 ) );
    model.addVertex();
    model.setCurrentCoordinate( QgsPoint( 1000000, 5860100 ) );

    REQUIRE( distanceArea.area() == Catch::Approx( 4740.7790311574936 ) );
    REQUIRE( distanceArea.perimeter() == Catch::Approx( 275.41361138063689 ) );
  }

  SECTION( "WithoutEllipsoidMeasuresOnTheMap" )
  {
    project.setEllipsoid( Qgis::geoNone() );
    distanceArea.setProject( &project );
    distanceArea.setCrs( mercator );

    model.setGeometryType( Qgis::GeometryType::Polygon );
    model.addVertexFromPoint( QgsPoint( 1000000, 5860000 ) );
    model.setCurrentCoordinate( QgsPoint( 1000100, 5860000 ) );

    REQUIRE( distanceArea.lengthUnits() == Qgis::DistanceUnit::Meters );
    REQUIRE( distanceArea.length() == Catch::Approx( 100.0 ) );

    model.addVertex();
    model.setCurrentCoordinate( QgsPoint( 1000100, 5860100 ) );
    model.addVertex();
    model.setCurrentCoordinate( QgsPoint( 1000000, 5860100 ) );

    REQUIRE( distanceArea.area() == Catch::Approx( 10000.0 ) );
    REQUIRE( distanceArea.perimeter() == Catch::Approx( 400.0 ) );
  }

  SECTION( "RubberbandIsReprojected" )
  {
    project.setEllipsoid( QStringLiteral( "EPSG:7030" ) );
    distanceArea.setProject( &project );
    distanceArea.setCrs( mercator );

    model.setCrs( wgs84 );
    model.addVertexFromPoint( QgsPoint( 0, 0 ) );
    model.setCurrentCoordinate( QgsPoint( 1, 0 ) );

    REQUIRE( distanceArea.length() == Catch::Approx( 111319.49079327357 ) );
  }

  SECTION( "ConvertsFromMeters" )
  {
    project.setEllipsoid( QStringLiteral( "EPSG:7030" ) );
    distanceArea.setProject( &project );
    distanceArea.setCrs( mercator );

    REQUIRE( distanceArea.convertLengthMeansurement( 1500, Qgis::DistanceUnit::Kilometers ) == Catch::Approx( 1.5 ) );
    REQUIRE( distanceArea.convertLengthMeansurement( 1500, Qgis::DistanceUnit::Feet ) == Catch::Approx( 4921.2598425196848 ) );
    REQUIRE( distanceArea.convertAreaMeansurement( 2500000, Qgis::AreaUnit::SquareKilometers ) == Catch::Approx( 2.5 ) );
    REQUIRE( distanceArea.convertAreaMeansurement( 2500000, Qgis::AreaUnit::Hectares ) == Catch::Approx( 250.0 ) );
  }

  SECTION( "ReadingProjectReloadsEllipsoid" )
  {
    QTemporaryDir dir;
    REQUIRE( dir.isValid() );
    const QString projectPath = dir.filePath( QStringLiteral( "project.qgs" ) );
    {
      QgsProject savedProject;
      savedProject.setCrs( mercator );
      savedProject.setEllipsoid( QStringLiteral( "EPSG:7030" ) );
      REQUIRE( savedProject.write( projectPath ) );
    }

    project.setEllipsoid( Qgis::geoNone() );
    distanceArea.setProject( &project );
    distanceArea.setCrs( mercator );

    model.addVertexFromPoint( QgsPoint( 1000000, 5860000 ) );
    model.setCurrentCoordinate( QgsPoint( 1000100, 5860000 ) );
    REQUIRE( distanceArea.length() == Catch::Approx( 100.0 ) );

    QSignalSpy lengthUnitsSpy( &distanceArea, &QfDistanceArea::lengthUnitsChanged );
    QSignalSpy areaUnitsSpy( &distanceArea, &QfDistanceArea::areaUnitsChanged );
    REQUIRE( project.read( projectPath ) );

    REQUIRE( distanceArea.length() == Catch::Approx( 68.96357601104404 ) );
    REQUIRE( lengthUnitsSpy.count() == 1 );
    REQUIRE( areaUnitsSpy.count() == 1 );
  }
}

TEST_CASE( "DistanceArea Signals" )
{
  QfRubberbandModel model;
  QfDistanceArea distanceArea;
  distanceArea.setRubberbandModel( &model );

  QSignalSpy lengthSpy( &distanceArea, &QfDistanceArea::lengthChanged );
  QSignalSpy perimeterSpy( &distanceArea, &QfDistanceArea::perimeterChanged );
  QSignalSpy areaSpy( &distanceArea, &QfDistanceArea::areaChanged );
  QSignalSpy segmentLengthSpy( &distanceArea, &QfDistanceArea::segmentLengthChanged );
  QSignalSpy azimuthSpy( &distanceArea, &QfDistanceArea::azimuthChanged );

  SECTION( "VertexChangeNotifiesMeasurements" )
  {
    model.setCurrentCoordinate( QgsPoint( 5, 5 ) );

    REQUIRE( lengthSpy.count() == 1 );
    REQUIRE( perimeterSpy.count() == 1 );
    REQUIRE( areaSpy.count() == 1 );
    REQUIRE( segmentLengthSpy.count() == 1 );
    REQUIRE( azimuthSpy.count() == 1 );
  }

  SECTION( "UseZValuesNotifiesDistancesOnlyOnChange" )
  {
    QSignalSpy useZValuesSpy( &distanceArea, &QfDistanceArea::useZValuesChanged );
    distanceArea.setUseZValues( true );
    distanceArea.setUseZValues( true );

    REQUIRE( useZValuesSpy.count() == 1 );
    REQUIRE( lengthSpy.count() == 1 );
    REQUIRE( perimeterSpy.count() == 1 );
    REQUIRE( areaSpy.count() == 1 );
    REQUIRE( segmentLengthSpy.count() == 1 );
    REQUIRE( azimuthSpy.count() == 0 );
  }

  SECTION( "CrsChangeNotifiesUnitsOnlyOnChange" )
  {
    QSignalSpy crsSpy( &distanceArea, &QfDistanceArea::crsChanged );
    QSignalSpy lengthUnitsSpy( &distanceArea, &QfDistanceArea::lengthUnitsChanged );
    QSignalSpy areaUnitsSpy( &distanceArea, &QfDistanceArea::areaUnitsChanged );
    distanceArea.setCrs( QgsCoordinateReferenceSystem( QStringLiteral( "EPSG:4326" ) ) );
    distanceArea.setCrs( QgsCoordinateReferenceSystem( QStringLiteral( "EPSG:4326" ) ) );

    REQUIRE( crsSpy.count() == 1 );
    REQUIRE( lengthUnitsSpy.count() == 1 );
    REQUIRE( areaUnitsSpy.count() == 1 );
  }

  SECTION( "ProjectChangeNotifiesOnlyOnChange" )
  {
    QgsProject project;
    QSignalSpy projectSpy( &distanceArea, &QfDistanceArea::projectChanged );
    QSignalSpy lengthUnitsSpy( &distanceArea, &QfDistanceArea::lengthUnitsChanged );
    distanceArea.setProject( &project );
    distanceArea.setProject( &project );

    REQUIRE( projectSpy.count() == 1 );
    REQUIRE( lengthUnitsSpy.count() == 1 );
  }

  SECTION( "ReplacedRubberbandModelIsDisconnected" )
  {
    QfRubberbandModel otherModel;
    QSignalSpy rubberbandModelSpy( &distanceArea, &QfDistanceArea::rubberbandModelChanged );
    distanceArea.setRubberbandModel( &otherModel );
    distanceArea.setRubberbandModel( &otherModel );
    REQUIRE( rubberbandModelSpy.count() == 1 );

    model.setCurrentCoordinate( QgsPoint( 5, 5 ) );
    REQUIRE( lengthSpy.count() == 0 );

    otherModel.setCurrentCoordinate( QgsPoint( 5, 5 ) );
    REQUIRE( lengthSpy.count() == 1 );
  }
}
