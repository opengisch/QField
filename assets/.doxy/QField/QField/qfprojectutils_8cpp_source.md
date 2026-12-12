

# File qfprojectutils.cpp

[**File List**](files.md) **>** [**core**](dir_aebb8dcc11953d78e620bbef0b9e2183.md) **>** [**utils**](dir_a8053b3d69cfefb2b2e6ec7bf9dd5c1a.md) **>** [**qfprojectutils.cpp**](qfprojectutils_8cpp.md)

[Go to the documentation of this file](qfprojectutils_8cpp.md)


```C++
/***************************************************************************
  qfprojectutils.cpp - QfProjectUtils

 ---------------------
 begin                : 19.04.2024
 copyright            : (C) 2024 by Mathieu Pellerin
 email                : mathieu@opengis.ch
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qflayerutils.h"
#include "qfplatformutilities.h"
#include "qfpositioningutils.h"
#include "qfprojectutils.h"

#include <qgsattributeeditorcontainer.h>
#include <qgsattributeeditorfield.h>
#include <qgsattributeeditorrelation.h>
#include <qgscolorutils.h>
#include <qgsfileutils.h>
#include <qgsmaplayer.h>
#include <qgsprojectdisplaysettings.h>
#include <qgsprovidermetadata.h>
#include <qgsproviderregistry.h>
#include <qgsrasterlayer.h>
#include <qgsrelationcontext.h>
#include <qgsvectorfilewriter.h>
#include <qgsvectorlayer.h>
#include <qgsvectortilelayer.h>
#include <qgsvectortileutils.h>

#include <algorithm>

QfProjectUtils::QfProjectUtils( QObject *parent )
  : QObject( parent )
{
}

QVariantMap QfProjectUtils::mapLayers( QgsProject *project )
{
  if ( !project )
    return QVariantMap();

  QVariantMap mapLayers;
  const QMap<QString, QgsMapLayer *> projectMapLayers = project->mapLayers();
  for ( const QString &layerId : projectMapLayers.keys() )
  {
    mapLayers.insert( layerId, QVariant::fromValue<QgsMapLayer *>( projectMapLayers[layerId] ) );
  }

  return mapLayers;
}

bool QfProjectUtils::addMapLayer( QgsProject *project, QgsMapLayer *layer )
{
  if ( !project )
    return false;

  return ( project->addMapLayer( layer ) );
}

void QfProjectUtils::removeMapLayer( QgsProject *project, QgsMapLayer *layer )
{
  if ( !project || !layer )
    return;

  project->removeMapLayer( layer );
}

void QfProjectUtils::removeMapLayer( QgsProject *project, const QString &layerId )
{
  if ( !project || layerId.isEmpty() )
    return;

  project->removeMapLayer( layerId );
}

Qgis::TransactionMode QfProjectUtils::transactionMode( QgsProject *project )
{
  if ( !project )
    return Qgis::TransactionMode::Disabled;

  return project->transactionMode();
}

QList<QColor> QfProjectUtils::colorPresets( QgsProject *project )
{
  QStringList colorStrings;
  if ( project )
  {
    colorStrings = QgsProject::instance()->readListEntry( QStringLiteral( "Palette" ), QStringLiteral( "/Colors" ) );
  }

  if ( colorStrings.isEmpty() )
  {
    colorStrings << QStringLiteral( "228,26,28" )
                 << QStringLiteral( "55,126,184" )
                 << QStringLiteral( "77,175,74" )
                 << QStringLiteral( "152,78,163" )
                 << QStringLiteral( "255,127,0" );
  }

  QList<QColor> colors;
  for ( const QString &colorString : std::as_const( colorStrings ) )
  {
    colors << QgsColorUtils::colorFromString( colorString );
  }
  return colors;
}

bool QfProjectUtils::isLayerDataset( QgsProject *project, const QString &path )
{
  if ( !project || path.isEmpty() )
  {
    return false;
  }

  const QString canonicalPath = QFileInfo( path ).canonicalFilePath();
  if ( canonicalPath.isEmpty() )
  {
    return false;
  }

  const QMap<QString, QgsMapLayer *> layers = project->mapLayers();
  for ( QgsMapLayer *layer : layers )
  {
    QgsProviderMetadata *metadata = QgsProviderRegistry::instance()->providerMetadata( layer->providerType() );
    if ( !metadata )
    {
      continue;
    }

    const QString layerPath = metadata->decodeUri( layer->source() ).value( QStringLiteral( "path" ) ).toString();
    if ( layerPath.isEmpty() )
    {
      continue;
    }

    QSet<QString> datasetFiles = QgsFileUtils::sidecarFilesForPath( layerPath );
    // Also exclude wal and shm files from SQLite-based datasets such as GeoPackage, spatialite, and mbtiles
    datasetFiles << layerPath << QStringLiteral( "%1-wal" ).arg( layerPath ) << QStringLiteral( "%1-shm" ).arg( layerPath );

    if ( std::any_of( datasetFiles.cbegin(), datasetFiles.cend(), [&canonicalPath]( const QString &datasetFile ) { return QFileInfo( datasetFile ).canonicalFilePath() == canonicalPath; } ) )
    {
      return true;
    }
  }

  return false;
}

QString QfProjectUtils::title( QgsProject *project )
{
  if ( !project )
    return QString();

  const QString title = project->title();
  return !title.isEmpty() ? title : QFileInfo( project->fileName() ).completeBaseName();
}

QString QfProjectUtils::createProject( const QVariantMap &options, const QfGnssPositionInformation &positionInformation )
{
  QString projectTitle = options.value( QStringLiteral( "title" ), tr( "Created Project" ) ).toString();
  QString projectFilename = QgsStringUtils::unaccent( projectTitle );
  projectFilename.replace( QRegularExpression( "[^A-Za-z0-9_]" ), QStringLiteral( "_" ) );

  QDir createdProjectsDir( QStringLiteral( "%1/Created Projects/" ).arg( QfPlatformUtilities::instance()->applicationDirectory() ) );
  QString createdProjectDir = createdProjectsDir.filePath( projectFilename );
  int uniqueSuffix = 2;
  while ( QFileInfo::exists( createdProjectDir ) )
  {
    createdProjectDir = QStringLiteral( "%1_%2" ).arg( createdProjectsDir.filePath( projectFilename ), QString::number( uniqueSuffix++ ) );
  }
  createdProjectDir = QDir::cleanPath( createdProjectDir );
  createdProjectsDir.mkpath( createdProjectDir );
  const QString projectFilepath = QStringLiteral( "%1/%2.qgz" ).arg( createdProjectDir, projectFilename );

  QList<QgsMapLayer *> createdProjectLayers;
  QgsProject *createdProject = new QgsProject();

#if _QGIS_VERSION_INT >= 40300
  std::unique_ptr<QgsVectorFileWriter> writer;
#else
  QgsVectorFileWriter *writer = nullptr;
#endif

  // Metadata
  QgsProjectMetadata projectMetadata = createdProject->metadata();
  projectMetadata.setTitle( projectTitle );
  createdProject->setMetadata( projectMetadata );

  // Basic project settings
  createdProject->setCrs( QgsCoordinateReferenceSystem( "EPSG:3857" ) );
  createdProject->displaySettings()->setCoordinateType( Qgis::CoordinateDisplayType::CustomCrs );
  createdProject->displaySettings()->setCoordinateCustomCrs( QgsCoordinateReferenceSystem( "EPSG:4326" ) );

  // Notes-related layers
  QgsVectorLayer *notesPointLayer = nullptr;
  QgsVectorLayer *notesLineLayer = nullptr;
  QgsVectorLayer *notesPolygonLayer = nullptr;
  QgsVectorLayer *attachmentsLayer = nullptr;
  if ( options.value( QStringLiteral( "notes" ) ).toBool() )
  {
    QList<QgsVectorLayer *> notesLayers;
    QgsVectorFileWriter::SaveVectorOptions writerOptions;

    createdProject->writeEntry( QStringLiteral( "qfieldsync" ), QStringLiteral( "initialMapMode" ), QStringLiteral( "digitize" ) );

    const QString notesFilepath = QStringLiteral( "%1/notes.gpkg" ).arg( createdProjectDir );
    const bool notesHasAdditionalGeometries = options.value( QStringLiteral( "notes_on_lines_polygons" ) ).toBool();
    const bool notesHasAttachments = options.value( QStringLiteral( "camera_capture" ) ).toBool();

    QgsFields notesFields;
    notesFields.append( QgsField( QStringLiteral( "uuid" ), QMetaType::QString ) );
    notesFields.append( QgsField( QStringLiteral( "color" ), QMetaType::QString ) );
    notesFields.append( QgsField( QStringLiteral( "title" ), QMetaType::QString ) );
    notesFields.append( QgsField( QStringLiteral( "note" ), QMetaType::QString ) );
    notesFields.append( QgsField( QStringLiteral( "timestamp" ), QMetaType::QDateTime ) );

    writerOptions.layerName = "notes_point";
    writer = QgsVectorFileWriter::create( notesFilepath, notesFields, Qgis::WkbType::PointZ, QgsCoordinateReferenceSystem( "EPSG:4326" ), createdProject->transformContext(), writerOptions );
    writer->finalize();
#if _QGIS_VERSION_INT >= 40300
    writer.reset();
#else
    delete writer;
#endif

    writerOptions.actionOnExistingFile = QgsVectorFileWriter::CreateOrOverwriteLayer;

    notesPointLayer = new QgsVectorLayer( QStringLiteral( "%1|layername=%2" ).arg( notesFilepath, writerOptions.layerName ), notesHasAdditionalGeometries ? QStringLiteral( "%1 — %2" ).arg( tr( "Notes" ), tr( "Point" ) ) : tr( "Notes" ) );
    notesLayers << notesPointLayer;

    QfLayerUtils::setDefaultRenderer( notesPointLayer, nullptr,
                                      options.value( QStringLiteral( "camera_capture" ) ).toBool() ? QStringLiteral( "relation_aggregate('notes_attachments_relation_%1', 'max', \"media\")" ).arg( notesPointLayer->id() ) : QString(),
                                      QStringLiteral( "color" ) );
    QfLayerUtils::setDefaultLabeling( notesPointLayer );

    if ( notesHasAdditionalGeometries )
    {
      writerOptions.layerName = "notes_line";
      writer = QgsVectorFileWriter::create( notesFilepath, notesFields, Qgis::WkbType::LineStringZ, QgsCoordinateReferenceSystem( "EPSG:4326" ), createdProject->transformContext(), writerOptions );
      writer->finalize();
#if _QGIS_VERSION_INT >= 40300
      writer.reset();
#else
      delete writer;
#endif

      notesLineLayer = new QgsVectorLayer( QStringLiteral( "%1|layername=%2" ).arg( notesFilepath, writerOptions.layerName ), QStringLiteral( "%1 — %2" ).arg( tr( "Notes" ), tr( "Line" ) ) );
      notesLayers << notesLineLayer;

      QfLayerUtils::setDefaultRenderer( notesLineLayer, nullptr, QString(), QStringLiteral( "color" ) );

      writerOptions.layerName = "notes_polygon";
      writer = QgsVectorFileWriter::create( notesFilepath, notesFields, Qgis::WkbType::PolygonZ, QgsCoordinateReferenceSystem( "EPSG:4326" ), createdProject->transformContext(), writerOptions );
      writer->finalize();
#if _QGIS_VERSION_INT >= 40300
      writer.reset();
#else
      delete writer;
#endif

      notesPolygonLayer = new QgsVectorLayer( QStringLiteral( "%1|layername=%2" ).arg( notesFilepath, writerOptions.layerName ), QStringLiteral( "%1 — %2" ).arg( tr( "Notes" ), tr( "Polygon" ) ) );
      notesLayers << notesPolygonLayer;

      QfLayerUtils::setDefaultRenderer( notesPolygonLayer, nullptr, QString(), QStringLiteral( "color" ) );
    }

    if ( notesHasAttachments )
    {
      // Second layer in the same notes.gpkg
      QgsFields attachFields;
      attachFields.append( QgsField( QStringLiteral( "note_layer" ), QMetaType::QString ) );
      attachFields.append( QgsField( QStringLiteral( "note_uuid" ), QMetaType::QString ) );
      attachFields.append( QgsField( QStringLiteral( "media" ), QMetaType::QString ) );
      attachFields.append( QgsField( QStringLiteral( "description" ), QMetaType::QString ) );
      attachFields.append( QgsField( QStringLiteral( "timestamp" ), QMetaType::QDateTime ) );

      writerOptions.layerName = QStringLiteral( "notes_attachments" );
      writer = QgsVectorFileWriter::create( notesFilepath, attachFields, Qgis::WkbType::NoGeometry, QgsCoordinateReferenceSystem(), createdProject->transformContext(), writerOptions );
      writer->finalize();
#if _QGIS_VERSION_INT >= 40300
      writer.reset();
#else
      delete writer;
#endif

      const QString attachUri = QStringLiteral( "%1|layername=%2" ).arg( notesFilepath, writerOptions.layerName );
      attachmentsLayer = new QgsVectorLayer( attachUri, tr( "Note attachments" ) );
      QgsFields liveAttachFields = attachmentsLayer->fields();

      int attachFieldIndex;
      QVariantMap attachWidgetOptions;
      QgsEditorWidgetSetup attachWidgetSetup;

      // Hide fid
      attachFieldIndex = liveAttachFields.indexOf( QStringLiteral( "fid" ) );
      if ( attachFieldIndex >= 0 )
      {
        attachWidgetSetup = QgsEditorWidgetSetup( QStringLiteral( "Hidden" ), QVariantMap() );
        attachmentsLayer->setEditorWidgetSetup( attachFieldIndex, attachWidgetSetup );
      }

      attachFieldIndex = liveAttachFields.indexOf( QStringLiteral( "note_layer" ) );
      if ( attachFieldIndex >= 0 )
      {
        attachWidgetSetup = QgsEditorWidgetSetup( QStringLiteral( "Hidden" ), QVariantMap() );
        attachmentsLayer->setEditorWidgetSetup( attachFieldIndex, attachWidgetSetup );
      }

      attachFieldIndex = liveAttachFields.indexOf( QStringLiteral( "note_uuid" ) );
      if ( attachFieldIndex >= 0 )
      {
        attachWidgetSetup = QgsEditorWidgetSetup( QStringLiteral( "Hidden" ), QVariantMap() );
        attachmentsLayer->setEditorWidgetSetup( attachFieldIndex, attachWidgetSetup );
      }
      attachFieldIndex = liveAttachFields.indexOf( QStringLiteral( "media" ) );
      if ( attachFieldIndex >= 0 )
      {
        attachWidgetOptions.clear();
        attachWidgetOptions[QStringLiteral( "DocumentViewer" )] = 1;
        attachWidgetOptions[QStringLiteral( "RelativeStorage" )] = 1;
        attachWidgetOptions[QStringLiteral( "FileWidget" )] = true;
        attachWidgetOptions[QStringLiteral( "FileWidgetButton" )] = true;
        attachWidgetSetup = QgsEditorWidgetSetup( QStringLiteral( "ExternalResource" ), attachWidgetOptions );
        attachmentsLayer->setEditorWidgetSetup( attachFieldIndex, attachWidgetSetup );
        attachmentsLayer->setFieldAlias( attachFieldIndex, tr( "Media" ) );
      }
      attachFieldIndex = liveAttachFields.indexOf( QStringLiteral( "description" ) );
      if ( attachFieldIndex >= 0 )
      {
        attachWidgetOptions.clear();
        attachWidgetOptions[QStringLiteral( "IsMultiline" )] = true;
        attachWidgetSetup = QgsEditorWidgetSetup( QStringLiteral( "TextEdit" ), attachWidgetOptions );
        attachmentsLayer->setEditorWidgetSetup( attachFieldIndex, attachWidgetSetup );
        attachmentsLayer->setFieldAlias( attachFieldIndex, tr( "Description" ) );
      }
      attachFieldIndex = liveAttachFields.indexOf( QStringLiteral( "timestamp" ) );
      if ( attachFieldIndex >= 0 )
      {
        attachWidgetOptions.clear();
        attachWidgetOptions[QStringLiteral( "display_format" )] = QStringLiteral( "yyyy-MM-dd HH:mm" );
        attachWidgetOptions[QStringLiteral( "field_format" )] = QStringLiteral( "yyyy-MM-dd HH:mm" );
        attachWidgetOptions[QStringLiteral( "field_format_overwrite" )] = true;
        attachWidgetOptions[QStringLiteral( "allow_null" )] = true;
        attachWidgetOptions[QStringLiteral( "calendar_popup" )] = true;
        attachWidgetSetup = QgsEditorWidgetSetup( QStringLiteral( "DateTime" ), attachWidgetOptions );
        attachmentsLayer->setEditorWidgetSetup( attachFieldIndex, attachWidgetSetup );
        attachmentsLayer->setDefaultValueDefinition( attachFieldIndex, QgsDefaultValue( QStringLiteral( "now()" ), false ) );
        attachmentsLayer->setFieldAlias( attachFieldIndex, tr( "Time" ) );
      }

      attachmentsLayer->setDisplayExpression( QStringLiteral( "COALESCE(\"media\", 'Attachment #' || fid)" ) );
      QgsEditFormConfig attachFormConfig = attachmentsLayer->editFormConfig();
      attachFormConfig.setSuppress( Qgis::AttributeFormSuppression::On );
      attachmentsLayer->setEditFormConfig( attachFormConfig );
      attachmentsLayer->setCustomProperty( QStringLiteral( "QFieldSync/cloud_action" ), QStringLiteral( "offline" ) );
      attachmentsLayer->setCustomProperty( QStringLiteral( "QFieldSync/action" ), QStringLiteral( "offline" ) );

      attachmentsLayer->setFlags( attachmentsLayer->flags() | QgsMapLayer::Private );

      createdProjectLayers << attachmentsLayer;
    }

    for ( QgsVectorLayer *notesLayer : notesLayers )
    {
      QgsFields fields = notesLayer->fields();
      // Set a nice display expression for the feature list
      notesLayer->setDisplayExpression( "COALESCE( title , 'Note #' || fid || ' from ' || format_date( timestamp, 'yyyy-MM-dd HH:mm' ) )" );

      int fieldIndex;
      QVariantMap widgetOptions;
      QgsEditorWidgetSetup widgetSetup;

      // Configure fid field
      fieldIndex = fields.indexOf( QStringLiteral( "fid" ) );
      if ( fieldIndex >= 0 )
      {
        widgetSetup = QgsEditorWidgetSetup( QStringLiteral( "Hidden" ), widgetOptions );
        notesLayer->setEditorWidgetSetup( fieldIndex, widgetSetup );
      }

      // Configure uuid field (referenced key for relations)
      fieldIndex = fields.indexOf( QStringLiteral( "uuid" ) );
      if ( fieldIndex >= 0 )
      {
        widgetOptions.clear();
        widgetSetup = QgsEditorWidgetSetup( QStringLiteral( "Hidden" ), widgetOptions );
        notesLayer->setEditorWidgetSetup( fieldIndex, widgetSetup );
        notesLayer->setDefaultValueDefinition( fieldIndex, QgsDefaultValue( QStringLiteral( "uuid()" ), false ) );
      }

      // Configure time field
      fieldIndex = fields.indexOf( QStringLiteral( "timestamp" ) );
      if ( fieldIndex >= 0 )
      {
        widgetOptions.clear();
        widgetOptions[QStringLiteral( "display_format" )] = QStringLiteral( "yyyy-MM-dd HH:mm" );
        widgetOptions[QStringLiteral( "field_format" )] = QStringLiteral( "yyyy-MM-dd HH:mm" );
        widgetOptions[QStringLiteral( "field_format_overwrite" )] = true;
        widgetOptions[QStringLiteral( "allow_null" )] = true;
        widgetOptions[QStringLiteral( "calendar_popup" )] = true;
        widgetSetup = QgsEditorWidgetSetup( QStringLiteral( "DateTime" ), widgetOptions );
        notesLayer->setEditorWidgetSetup( fieldIndex, widgetSetup );
        notesLayer->setDefaultValueDefinition( fieldIndex, QgsDefaultValue( QStringLiteral( "now()" ), false ) );
        notesLayer->setFieldAlias( fieldIndex, tr( "Time" ) );
      }

      // Configure color field
      fieldIndex = fields.indexOf( QStringLiteral( "color" ) );
      if ( fieldIndex >= 0 )
      {
        widgetOptions.clear();
        widgetSetup = QgsEditorWidgetSetup( QStringLiteral( "Color" ), widgetOptions );
        notesLayer->setEditorWidgetSetup( fieldIndex, widgetSetup );
        notesLayer->setDefaultValueDefinition( fieldIndex, QgsDefaultValue( QStringLiteral( "'#377eb8'" ), false ) );
        notesLayer->setFieldAlias( fieldIndex, tr( "Marker color" ) );
      }

      // Configure note field
      fieldIndex = fields.indexOf( QStringLiteral( "title" ) );
      if ( fieldIndex >= 0 )
      {
        widgetOptions.clear();
        widgetSetup = QgsEditorWidgetSetup( QStringLiteral( "TextEdit" ), widgetOptions );
        notesLayer->setEditorWidgetSetup( fieldIndex, widgetSetup );
        notesLayer->setFieldAlias( fieldIndex, tr( "Title" ) );
      }

      // Configure note field
      fieldIndex = fields.indexOf( QStringLiteral( "note" ) );
      if ( fieldIndex >= 0 )
      {
        widgetOptions.clear();
        widgetOptions[QStringLiteral( "IsMultiline" )] = true;
        widgetSetup = QgsEditorWidgetSetup( QStringLiteral( "TextEdit" ), widgetOptions );
        notesLayer->setEditorWidgetSetup( fieldIndex, widgetSetup );
        notesLayer->setFieldAlias( fieldIndex, tr( "Note" ) );
      }

      // Insure the layer is ready cloud-friendly
      notesLayer->setCustomProperty( QStringLiteral( "QFieldSync/cloud_action" ), QStringLiteral( "offline" ) );
      notesLayer->setCustomProperty( QStringLiteral( "QFieldSync/action" ), QStringLiteral( "offline" ) );

      notesLayer->setDisplayExpression( QStringLiteral( "\"title\"" ) );

      createdProjectLayers << notesLayer;

      if ( notesHasAttachments )
      {
        QgsEditFormConfig notesFormConfig = notesLayer->editFormConfig();
        notesFormConfig.clearTabs();
        notesFormConfig.setLayout( Qgis::AttributeFormLayout::DragAndDrop );
        QgsAttributeEditorContainer *root = notesFormConfig.invisibleRootContainer();
        QgsAttributeEditorRelation *relationElement = new QgsAttributeEditorRelation( QStringLiteral( "notes_attachments_relation_%1" ).arg( notesLayer->id() ), root );
        relationElement->setLabel( tr( "Attachments" ) );
        root->addChildElement( relationElement );
        const QStringList orderedFields = {
          QStringLiteral( "color" ),
          QStringLiteral( "title" ),
          QStringLiteral( "note" ),
          QStringLiteral( "timestamp" ) };
        for ( const QString &fieldName : orderedFields )
        {
          const int idx = notesLayer->fields().indexOf( fieldName );
          if ( idx >= 0 )
          {
            root->addChildElement( new QgsAttributeEditorField( fieldName, idx, root ) );
          }
        }

        notesLayer->setEditFormConfig( notesFormConfig );
      }
    }
  }

  // Tracks layer
  QgsVectorLayer *tracksLayer = nullptr;
  if ( options.value( QStringLiteral( "tracks" ) ).toBool() )
  {
    QgsVectorFileWriter::SaveVectorOptions writerOptions;

    const QString tracksFilepath = QStringLiteral( "%1/tracks.gpkg" ).arg( createdProjectDir );

    QgsFields tracksFields;
    tracksFields.append( QgsField( QStringLiteral( "color" ), QMetaType::QString ) );
    tracksFields.append( QgsField( QStringLiteral( "title" ), QMetaType::QString ) );
    tracksFields.append( QgsField( QStringLiteral( "timestamp" ), QMetaType::QDateTime ) );

    writerOptions.layerName = QStringLiteral( "tracks" );
    writer = QgsVectorFileWriter::create( tracksFilepath, tracksFields, Qgis::WkbType::LineStringZM, QgsCoordinateReferenceSystem( "EPSG:4326" ), createdProject->transformContext(), writerOptions );
    writer->finalize();
#if _QGIS_VERSION_INT >= 40300
    writer.reset();
#else
    delete writer;
#endif

    tracksLayer = new QgsVectorLayer( tracksFilepath, tr( "Tracks" ) );
    tracksFields = tracksLayer->fields();
    QfLayerUtils::setDefaultRenderer( tracksLayer, nullptr, QString(), QStringLiteral( "color" ) );

    // Set a nice display expression for the feature list
    tracksLayer->setDisplayExpression( "'Track #' || fid || ' from ' || format_date( timestamp, 'yyyy-MM-dd HH:mm' )" );

    int fieldIndex;
    QVariantMap widgetOptions;
    QgsEditorWidgetSetup widgetSetup;

    // Configure fid field
    fieldIndex = tracksFields.indexOf( QStringLiteral( "fid" ) );
    if ( fieldIndex >= 0 )
    {
      widgetSetup = QgsEditorWidgetSetup( QStringLiteral( "Hidden" ), widgetOptions );
      tracksLayer->setEditorWidgetSetup( fieldIndex, widgetSetup );
    }

    // Configure color field
    fieldIndex = tracksFields.indexOf( QStringLiteral( "color" ) );
    if ( fieldIndex >= 0 )
    {
      widgetOptions.clear();
      widgetSetup = QgsEditorWidgetSetup( QStringLiteral( "Color" ), widgetOptions );
      tracksLayer->setEditorWidgetSetup( fieldIndex, widgetSetup );
      tracksLayer->setDefaultValueDefinition( fieldIndex, QgsDefaultValue( QStringLiteral( "'#377eb8'" ), false ) );
      tracksLayer->setFieldAlias( fieldIndex, tr( "Track color" ) );
    }

    // Configure note field
    fieldIndex = tracksFields.indexOf( QStringLiteral( "title" ) );
    if ( fieldIndex >= 0 )
    {
      widgetOptions.clear();
      widgetSetup = QgsEditorWidgetSetup( QStringLiteral( "TextEdit" ), widgetOptions );
      tracksLayer->setEditorWidgetSetup( fieldIndex, widgetSetup );
      tracksLayer->setFieldAlias( fieldIndex, tr( "Title" ) );
    }

    // Configure time field
    fieldIndex = tracksFields.indexOf( QStringLiteral( "timestamp" ) );
    if ( fieldIndex >= 0 )
    {
      widgetOptions.clear();
      widgetOptions[QStringLiteral( "display_format" )] = QStringLiteral( "yyyy-MM-dd HH:mm" );
      widgetOptions[QStringLiteral( "field_format" )] = QStringLiteral( "yyyy-MM-dd HH:mm" );
      widgetOptions[QStringLiteral( "field_format_overwrite" )] = true;
      widgetOptions[QStringLiteral( "allow_null" )] = true;
      widgetOptions[QStringLiteral( "calendar_popup" )] = true;
      widgetSetup = QgsEditorWidgetSetup( QStringLiteral( "DateTime" ), widgetOptions );
      tracksLayer->setEditorWidgetSetup( fieldIndex, widgetSetup );
      tracksLayer->setDefaultValueDefinition( fieldIndex, QgsDefaultValue( QStringLiteral( "now()" ), false ) );
      tracksLayer->setFieldAlias( fieldIndex, tr( "Time" ) );
    }

    if ( options.value( QStringLiteral( "track_on_launch" ) ).toBool() )
    {
      // Skip feature form when launching tracks
      QgsEditFormConfig formConfig = tracksLayer->editFormConfig();
      formConfig.setSuppress( Qgis::AttributeFormSuppression::On );
      tracksLayer->setEditFormConfig( formConfig );

      // Launch tracks on project opening
      tracksLayer->setCustomProperty( QStringLiteral( "QFieldSync/tracking_session_active" ), true );
      tracksLayer->setCustomProperty( QStringLiteral( "QFieldSync/tracking_time_requirement_active" ), true );
      tracksLayer->setCustomProperty( QStringLiteral( "QFieldSync/tracking_time_requirement_interval_seconds" ), 2 );
      tracksLayer->setCustomProperty( QStringLiteral( "QFieldSync/tracking_erroneous_distance_safeguard_active" ), true );
      tracksLayer->setCustomProperty( QStringLiteral( "QFieldSync/tracking_erroneous_distance_safeguard_maximum_meters" ), 50 );
      tracksLayer->setCustomProperty( QStringLiteral( "QFieldSync/tracking_measurement_type" ), 1 ); // Attach epoch value to the M value
    }
    else
    {
      createdProject->writeEntry( QStringLiteral( "qfieldsync" ), QStringLiteral( "initialMapMode" ), QStringLiteral( "digitize" ) );
    }

    // Insure the layer is ready cloud-friendly
    tracksLayer->setCustomProperty( QStringLiteral( "QFieldSync/cloud_action" ), QStringLiteral( "offline" ) );
    tracksLayer->setCustomProperty( QStringLiteral( "QFieldSync/action" ), QStringLiteral( "offline" ) );

    createdProjectLayers << tracksLayer;
  }

  // Basemap
  QgsMapLayer *basemapLayer = nullptr;
  QgsRectangle basemapExtent;
  const QString basemap = options.value( QStringLiteral( "basemap" ), QStringLiteral( "color" ) ).toString();
  const QString basemapCustomProvider = options.value( QStringLiteral( "basemap_custom_provider" ) ).toString();
  const QString basemapCustomExtent = options.value( QStringLiteral( "basemap_custom_extent" ) ).toString();
  QString basemapCustomSource = options.value( QStringLiteral( "basemap_custom_source" ) ).toString();
  if ( basemap.compare( QStringLiteral( "colorful" ) ) == 0 || basemap.compare( QStringLiteral( "darkgray" ) ) == 0 || basemap.compare( QStringLiteral( "lightgray" ) ) == 0 )
  {
    basemapLayer = QfLayerUtils::createBasemap( basemap );
    if ( basemap.compare( QStringLiteral( "darkgray" ) ) == 0 )
    {
      createdProject->setBackgroundColor( QColor( 15, 15, 15 ) );
    }
    else if ( basemap.compare( QStringLiteral( "lightgray" ) ) == 0 )
    {
      createdProject->setBackgroundColor( QColor( 240, 240, 240 ) );
    }
    else
    {
      createdProject->setBackgroundColor( QColor( 242, 239, 233 ) );
    }
  }
  else if ( basemap.compare( QStringLiteral( "custom" ) ) == 0 || ( !basemapCustomSource.isEmpty() && !basemapCustomProvider.isEmpty() ) )
  {
    if ( basemapCustomProvider.toLower() == QStringLiteral( "vectortile" ) )
    {
      QgsVectorTileUtils::updateUriSources( basemapCustomSource );
      QgsVectorTileLayer *layer = new QgsVectorTileLayer( basemapCustomSource, tr( "Basemap" ) );
      QString error;
      QStringList warnings;
      QList<QgsMapLayer *> subLayers;
      layer->loadDefaultStyleAndSubLayers( error, warnings, subLayers );
      basemapLayer = layer;
    }
    else
    {
      basemapLayer = new QgsRasterLayer( basemapCustomSource, tr( "Basemap" ), basemapCustomProvider );
    }

    basemapExtent = basemapLayer->extent();
    if ( !basemapCustomExtent.isEmpty() )
    {
      const QgsRectangle customExtent = QgsRectangle::fromWkt( basemapCustomExtent );
      if ( !customExtent.isEmpty() )
      {
        basemapExtent = customExtent;
      }
    }
  }

  QgsRectangle createdProjectExtent;
  if ( basemapLayer && basemapLayer->isValid() )
  {
    createdProjectLayers << basemapLayer;
    createdProject->setCrs( basemapLayer->crs() );
    createdProjectExtent = basemapExtent;
  }

  // Insure attachment directories are populated in preparation for cloud project
  createdProject->writeEntry( QStringLiteral( "qfieldsync" ), QStringLiteral( "attachmentDirs" ), QStringList() << "DCIM"
                                                                                                                << "audio"
                                                                                                                << "video"
                                                                                                                << "files" );

  createdProject->addMapLayers( createdProjectLayers );

  // Register the notes
  if ( notesPointLayer && attachmentsLayer )
  {
    QgsRelationContext relationContext( createdProject );
    QgsPolymorphicRelation relation( relationContext );
    relation.setId( QStringLiteral( "notes_attachments_relation" ) );
    relation.setName( tr( "Attachments" ) );
    relation.setReferencingLayer( attachmentsLayer->id() );
    QStringList referencedLayerIds;
    referencedLayerIds << notesPointLayer->id();
    if ( notesLineLayer )
    {
      referencedLayerIds << notesLineLayer->id();
    }
    if ( notesPolygonLayer )
    {
      referencedLayerIds << notesPolygonLayer->id();
    }
    relation.setReferencedLayerIds( referencedLayerIds );
    relation.setReferencedLayerExpression( QStringLiteral( "@layer_id" ) );
    relation.setReferencedLayerField( QStringLiteral( "note_layer" ) );
    relation.addFieldPair( QStringLiteral( "note_uuid" ), QStringLiteral( "uuid" ) );
    relation.setRelationStrength( Qgis::RelationshipStrength::Association );
    if ( relation.isValid() )
    {
      createdProject->relationManager()->addPolymorphicRelation( relation );
    }
  }

  if ( options.value( QStringLiteral( "auto_push_to_cloud" ) ).toBool() )
  {
    createdProject->writeEntry( QStringLiteral( "qfieldsync" ), QStringLiteral( "forceAutoPush" ), true );
    createdProject->writeEntry( QStringLiteral( "qfieldsync" ), QStringLiteral( "forceAutoPushIntervalMins" ), 30 );
  }

  connect( createdProject, &QgsProject::writeProject, [createdProject, createdProjectExtent, positionInformation]( QDomDocument &document ) {
    QDomNodeList nodes = document.elementsByTagName( "qgis" );
    if ( !nodes.isEmpty() )
    {
      QDomNode node = nodes.item( 0 );
      QDomElement element = node.toElement();

      QDomElement canvasElement = document.createElement( QStringLiteral( "mapcanvas" ) );
      canvasElement.setAttribute( QStringLiteral( "name" ), QStringLiteral( "theMapCanvas" ) );

      node.appendChild( canvasElement );

      QgsRectangle extent = QfPositioningUtils::createExtentForDevice( positionInformation, createdProject->crs(), createdProjectExtent );
      if ( !extent.isEmpty() )
      {
        QgsMapSettings mapSettings;
        mapSettings.setDestinationCrs( createdProject->crs() );
        mapSettings.setOutputSize( QSize( 500, 500 ) );
        mapSettings.setExtent( extent );
        mapSettings.writeXml( canvasElement, document );
      }
    }
  } );

  const bool written = createdProject->write( projectFilepath );
  createdProject->clear();
  createdProject->deleteLater();

  // Remove any pre-existing settings
  QSettings().remove( QStringLiteral( "/qgis/projectInfo/%1" ).arg( projectFilepath ) );

  return written ? projectFilepath : QString();
}
```


