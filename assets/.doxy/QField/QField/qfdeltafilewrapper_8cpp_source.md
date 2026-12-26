

# File qfdeltafilewrapper.cpp

[**File List**](files.md) **>** [**core**](dir_aebb8dcc11953d78e620bbef0b9e2183.md) **>** [**qfieldcloud**](dir_d27ac98b23548f5810403c734ce9817b.md) **>** [**qfdeltafilewrapper.cpp**](qfdeltafilewrapper_8cpp.md)

[Go to the documentation of this file](qfdeltafilewrapper_8cpp.md)


```C++
/***************************************************************************
                        qfdeltafilewrapper.cpp
                        --------------------
  begin                : Apr 2020
  copyright            : (C) 2020 by Ivan Ivanov
  email                : ivan@opengis.ch
***************************************************************************/

/***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qfdeltafilewrapper.h"
#include "qfield.h"
#include "utils/qfcloudutils.h"
#include "utils/qffileutils.h"

#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QUuid>
#include <qgsmessagelog.h>
#include <qgsproject.h>
#include <qgsvectorlayerutils.h>

#include <algorithm>


typedef QMap<QString, QStringList> CacheAttachmentFieldNamesMap;
Q_GLOBAL_STATIC( CacheAttachmentFieldNamesMap, sCacheAttachmentFieldNames );

Q_GLOBAL_STATIC( QSet<QString>, sFileLocks );


QfDeltaFileWrapper::QfDeltaFileWrapper( const QString &projectId, const QString &fileName )
{
  QFileInfo fileInfo = QFileInfo( fileName );

  // we need to resolve all symbolic links are relative paths, so we produce a unique file path to the file.
  // Because the file may not exist yet, we cannot use QFileInfo::canonicalFilePath() as it returns an empty string if it fails to resolve.
  // However, we assume that the parent directory exists.
  mFileName = fileInfo.canonicalFilePath().isEmpty() ? fileInfo.absoluteFilePath() : fileInfo.canonicalFilePath();

#if 0
//  TODO enable this code once we have a single delta pointer stored per project and passed to the layer observer.
//  Now both the qfieldcloudprojects model (Read only) and the layer observer (Read/Write) create their pointers to the deltafilewrapper
  if ( mErrorType == QfDeltaFileWrapper::ErrorType::NoError && sFileLocks()->contains( mFileName ) )
  {
    setError( QfDeltaFileWrapper::LockError );
  }
#endif

  if ( mErrorType == QfDeltaFileWrapper::ErrorType::NoError )
    mCloudProjectId = projectId;

  if ( mErrorType == QfDeltaFileWrapper::ErrorType::NoError && mCloudProjectId.isNull() )
    setError( QfDeltaFileWrapper::ErrorType::NotCloudProjectError );

  QFile deltaFile( mFileName );

  if ( mErrorType == QfDeltaFileWrapper::ErrorType::NoError && QFileInfo::exists( mFileName ) )
  {
    qInfo() << QStringLiteral( "Loading deltas from file at %1" ).arg( mFileName );

    QJsonParseError jsonError;

    if ( !deltaFile.open( QIODevice::ReadWrite ) )
    {
      setError( QfDeltaFileWrapper::ErrorType::IOError, deltaFile.errorString() );
    }

    if ( mErrorType == QfDeltaFileWrapper::ErrorType::NoError )
    {
      mJsonRoot = QJsonDocument::fromJson( deltaFile.readAll(), &jsonError ).object();
    }

    if ( mErrorType == QfDeltaFileWrapper::ErrorType::NoError && ( jsonError.error != QJsonParseError::NoError ) )
    {
      setError( QfDeltaFileWrapper::ErrorType::JsonParseError, jsonError.errorString() );
    }

    if ( mErrorType == QfDeltaFileWrapper::ErrorType::NoError && ( !mJsonRoot.value( QStringLiteral( "id" ) ).isString() || mJsonRoot.value( QStringLiteral( "id" ) ).toString().isEmpty() ) )
    {
      setError( QfDeltaFileWrapper::ErrorType::JsonFormatIdError );
    }

    if ( mErrorType == QfDeltaFileWrapper::ErrorType::NoError && ( !mJsonRoot.value( QStringLiteral( "project" ) ).isString() || mJsonRoot.value( QStringLiteral( "project" ) ).toString().isEmpty() ) )
    {
      setError( QfDeltaFileWrapper::ErrorType::JsonFormatProjectIdError );
    }

    if ( mErrorType == QfDeltaFileWrapper::ErrorType::NoError && !mJsonRoot.value( QStringLiteral( "deltas" ) ).isArray() )
    {
      setError( QfDeltaFileWrapper::ErrorType::JsonFormatDeltasError );
    }

    if ( mErrorType == QfDeltaFileWrapper::ErrorType::NoError && ( !mJsonRoot.value( QStringLiteral( "version" ) ).isString() || mJsonRoot.value( QStringLiteral( "version" ) ).toString().isEmpty() ) )
    {
      setError( QfDeltaFileWrapper::ErrorType::JsonFormatVersionError );
    }

    if ( mErrorType == QfDeltaFileWrapper::ErrorType::NoError && mJsonRoot.value( QStringLiteral( "version" ) ) != DeltaFormatVersion )
    {
      setError( QfDeltaFileWrapper::ErrorType::JsonIncompatibleVersionError );
    }

    if ( mErrorType == QfDeltaFileWrapper::ErrorType::NoError )
    {
      const QJsonArray deltasJsonArray = mJsonRoot.value( QStringLiteral( "deltas" ) ).toArray();

      for ( const QJsonValue &v : deltasJsonArray )
      {
        if ( !v.isObject() )
        {
          setError( QfDeltaFileWrapper::ErrorType::JsonFormatDeltaItemError );
          continue;
        }
        // TODO validate delta item properties

        QVariantMap delta = v.toObject().toVariantMap();
        const QString method = delta.value( QStringLiteral( "method" ) ).toString();
        const QString localLayerId = delta.value( QStringLiteral( "localLayerId" ) ).toString();
        const QString localPk = delta.value( QStringLiteral( "localPk" ) ).toString();
        if ( method == QStringLiteral( "create" ) )
        {
          mLocalPkToDeltaUuid[localLayerId][localPk] = delta.value( QStringLiteral( "uuid" ) ).toString();
        }

        mDeltas.append( v );
      }
    }
  }
  else if ( mErrorType == QfDeltaFileWrapper::ErrorType::NoError )
  {
    qInfo() << QStringLiteral( "Creating deltas file at %1" ).arg( mFileName );

    mJsonRoot = QJsonObject( { { "version", DeltaFormatVersion },
                               { "id", QUuid::createUuidV7().toString( QUuid::WithoutBraces ) },
                               { "project", mCloudProjectId },
                               { "deltas", mDeltas } } );

    if ( !deltaFile.open( QIODevice::ReadWrite ) )
    {
      setError( QfDeltaFileWrapper::ErrorType::IOError, deltaFile.errorString() );
    }

    // toFile() modifies mErrorType and mErrorDetails, that's why we ignore the boolean return
    toFile();
  }
  else
  {
    return;
  }

  sFileLocks()->insert( mFileName );
}


QfDeltaFileWrapper::~QfDeltaFileWrapper()
{
  sFileLocks()->remove( mFileName );
}


QString QfDeltaFileWrapper::id() const
{
  return mJsonRoot.value( QStringLiteral( "id" ) ).toString();
}


QString QfDeltaFileWrapper::fileName() const
{
  return mFileName;
}


QString QfDeltaFileWrapper::projectId() const
{
  return mCloudProjectId;
}


void QfDeltaFileWrapper::reset()
{
  if ( !mIsDirty && mDeltas.size() == 0 )
    return;

  mIsDirty = true;
  mDeltas = QJsonArray();
  mLocalPkToDeltaUuid.clear();

  emit countChanged();
}


void QfDeltaFileWrapper::resetId()
{
  mJsonRoot.insert( QStringLiteral( "id" ), QUuid::createUuidV7().toString( QUuid::WithoutBraces ) );
}


bool QfDeltaFileWrapper::hasError() const
{
  return mErrorType != QfDeltaFileWrapper::ErrorType::NoError;
}


bool QfDeltaFileWrapper::isDirty() const
{
  return mIsDirty;
}


int QfDeltaFileWrapper::count() const
{
  return static_cast<int>( mDeltas.size() );
}


int QfDeltaFileWrapper::countByMethod( const QString &method ) const
{
  return static_cast<int>( std::count_if( mDeltas.begin(), mDeltas.end(), [&method]( const QJsonValue &deltaJson ) {
    return deltaJson.toObject().value( QStringLiteral( "method" ) ).toString() == method;
  } ) );
}


int QfDeltaFileWrapper::addedCount() const
{
  return countByMethod( QStringLiteral( "create" ) );
}


int QfDeltaFileWrapper::editedCount() const
{
  return countByMethod( QStringLiteral( "patch" ) );
}


int QfDeltaFileWrapper::deletedCount() const
{
  return countByMethod( QStringLiteral( "delete" ) );
}


QJsonArray QfDeltaFileWrapper::deltas() const
{
  return mDeltas;
}


void QfDeltaFileWrapper::setError( const ErrorType &type, const QString &details )
{
  mErrorType = type;
  mErrorDetails = details;
  emit errorChanged();
}


QfDeltaFileWrapper::ErrorType QfDeltaFileWrapper::errorType() const
{
  return mErrorType;
}


QString QfDeltaFileWrapper::errorString() const
{
  const QMap<QfDeltaFileWrapper::ErrorType, QString> errorMessages(
    { { QfDeltaFileWrapper::ErrorType::NoError, QString() },
      { QfDeltaFileWrapper::ErrorType::LockError, QStringLiteral( "Delta file is already opened" ) },
      { QfDeltaFileWrapper::ErrorType::NotCloudProjectError, QStringLiteral( "The current project is not a cloud project" ) },
      { QfDeltaFileWrapper::ErrorType::IOError, QStringLiteral( "Cannot open file for read and write" ) },
      { QfDeltaFileWrapper::ErrorType::JsonParseError, QStringLiteral( "Unable to parse JSON" ) },
      { QfDeltaFileWrapper::ErrorType::JsonFormatIdError, QStringLiteral( "Delta file is missing a valid id" ) },
      { QfDeltaFileWrapper::ErrorType::JsonFormatProjectIdError, QStringLiteral( "Delta file is missing a valid project id" ) },
      { QfDeltaFileWrapper::ErrorType::JsonFormatVersionError, QStringLiteral( "Delta file is missing a valid version" ) },
      { QfDeltaFileWrapper::ErrorType::JsonFormatDeltasError, QStringLiteral( "Delta file is missing a valid deltas" ) },
      { QfDeltaFileWrapper::ErrorType::JsonFormatDeltaItemError, QStringLiteral( "Delta file is missing a valid delta item" ) },
      { QfDeltaFileWrapper::ErrorType::JsonIncompatibleVersionError, QStringLiteral( "Delta file has incompatible version" ) } } );

  Q_ASSERT( errorMessages.contains( mErrorType ) );

  return QStringLiteral( "%1\n%2" ).arg( errorMessages.value( mErrorType ), mErrorDetails );
}


QByteArray QfDeltaFileWrapper::toJson( QJsonDocument::JsonFormat jsonFormat ) const
{
  QJsonObject jsonRoot( mJsonRoot );
  jsonRoot.insert( QStringLiteral( "version" ), DeltaFormatVersion );
  jsonRoot.insert( QStringLiteral( "id" ), id() );
  jsonRoot.insert( QStringLiteral( "project" ), mCloudProjectId );
  jsonRoot.insert( QStringLiteral( "deltas" ), mDeltas );
  jsonRoot.insert( QStringLiteral( "files" ), QJsonArray() );

  return QJsonDocument( jsonRoot ).toJson( jsonFormat );
}


QString QfDeltaFileWrapper::toString() const
{
  return QString::fromStdString( toJson().toStdString() );
}


bool QfDeltaFileWrapper::toFile()
{
  QFile deltaFile( mFileName );

  if ( !deltaFile.open( QIODevice::WriteOnly | QIODevice::Unbuffered ) )
  {
    setError( QfDeltaFileWrapper::ErrorType::IOError, deltaFile.errorString() );
    QgsMessageLog::logMessage( QStringLiteral( "File %1 cannot be open for writing. Reason: %2" ).arg( mFileName, mErrorDetails ) );
    return false;
  }

  if ( deltaFile.write( toJson() ) == -1 )
  {
    setError( QfDeltaFileWrapper::ErrorType::IOError, deltaFile.errorString() );
    QgsMessageLog::logMessage( QStringLiteral( "Contents of the file %1 has not been written. Reason %2" ).arg( mFileName, mErrorDetails ) );
    return false;
  }

  deltaFile.close();
  mIsDirty = false;
  // QgsLogger::debug( "Finished writing deltas JSON" );

  emit savedToFile();

  return true;
}


QString QfDeltaFileWrapper::toFileForPush( const QString &outFileName ) const
{
  QString fileName;
  if ( outFileName.isEmpty() )
  {
    QTemporaryFile tempFile;
    if ( !tempFile.open() )
    {
      return QString();
    }

    fileName = tempFile.fileName();
  }
  else
  {
    QFileInfo fi( outFileName );
    if ( !fi.exists() )
    {
      const QDir dir( fi.absolutePath() );
      if ( !dir.mkpath( "." ) )
      {
        return QString();
      }
    }
    else
    {
      if ( !QFile::remove( fi.absoluteFilePath() ) )
      {
        return QString();
      }
    }

    fileName = fi.absoluteFilePath();
  }

  QJsonObject jsonRoot( mJsonRoot );
  jsonRoot.insert( QStringLiteral( "deltas" ), deltas() );
  jsonRoot.insert( QStringLiteral( "files" ), QJsonArray() );

  QFile deltaFile( fileName );

  if ( !deltaFile.open( QIODevice::WriteOnly | QIODevice::Unbuffered ) )
  {
    return QString();
  }

  if ( deltaFile.write( QJsonDocument( jsonRoot ).toJson( QJsonDocument::Indented ) ) == -1 )
  {
    return QString();
  }

  return fileName;
}


bool QfDeltaFileWrapper::append( const QfDeltaFileWrapper *deltaFileWrapper )
{
  if ( !deltaFileWrapper )
    return false;

  if ( deltaFileWrapper->hasError() )
    return false;

  const QJsonArray constDeltas = deltaFileWrapper->deltas();

  for ( const QJsonValue &delta : constDeltas )
    mDeltas.append( delta );

  emit countChanged();

  return true;
}


QStringList QfDeltaFileWrapper::attachmentFieldNames( const QgsProject *project, const QString &layerId )
{
  QStringList attachmentFieldNames;

  if ( !project )
    return attachmentFieldNames;

  if ( sCacheAttachmentFieldNames()->contains( layerId ) )
    return sCacheAttachmentFieldNames()->value( layerId );

  const QgsVectorLayer *vl = static_cast<QgsVectorLayer *>( project->mapLayer( layerId ) );

  if ( !vl )
    return attachmentFieldNames;

  const QgsFields fields = vl->fields();

  for ( const QgsField &field : fields )
  {
    if ( field.editorWidgetSetup().type() == QStringLiteral( "ExternalResource" ) )
      attachmentFieldNames.append( field.name() );
  }

  sCacheAttachmentFieldNames()->insert( layerId, attachmentFieldNames );

  return attachmentFieldNames;
}

QString QfDeltaFileWrapper::crsByLayerId( const QgsProject *project, const QString &layerId )
{
  if ( project && project->mapLayer( layerId ) )
  {
    const QString authid = project->mapLayer( layerId )->crs().authid();
    if ( authid.isEmpty() )
    {
      return QString();
    }

    if ( authid.startsWith( QStringLiteral( "EPSG:" ) ) )
    {
      return authid;
    }

    return project->mapLayer( layerId )->crs().toWkt( Qgis::CrsWktVariant::Preferred );
  }

  return QString();
}


QString QfDeltaFileWrapper::nameByLayerId( const QgsProject *project, const QString &layerId )
{
  if ( project && project->mapLayer( layerId ) )
  {
    return project->mapLayer( layerId )->name();
  }

  return QString();
}


QVariantMap QfDeltaFileWrapper::attachmentFileNames() const
{
  // NOTE represents { layerId: { featureId: { attributeName: fileName } } }
  // We store all the changes in such mapping that we can return only the last attachment file name that is associated with a feature.
  // E.g. for given feature we start with attachment A.jpg, then we update to B.jpg. Later we change our mind and we apply C.jpg. In this case we only care about C.jpg.
  QMap<QString, QString> fileNames;
  QMap<QString, QString> fileChecksums;

  for ( const QJsonValue &deltaJson : std::as_const( mDeltas ) )
  {
    QVariantMap delta = deltaJson.toObject().toVariantMap();
    const QString localLayerId = delta.value( QStringLiteral( "localLayerId" ) ).toString();
    const QString method = delta.value( QStringLiteral( "method" ) ).toString();
    const QString localPk = delta.value( QStringLiteral( "localPk" ) ).toString();

    if ( method == QStringLiteral( "delete" ) || method == QStringLiteral( "patch" ) )
    {
      const QVariantMap oldData = delta.value( QStringLiteral( "old" ) ).toMap();

      Q_ASSERT( !oldData.isEmpty() );
    }

    if ( method == QStringLiteral( "create" ) || method == QStringLiteral( "patch" ) )
    {
      const QVariantMap newData = delta.value( QStringLiteral( "new" ) ).toMap();

      Q_ASSERT( !newData.isEmpty() );

      if ( newData.contains( QStringLiteral( "files_sha256" ) ) )
      {
        const QVariantMap filesChecksum = newData.value( QStringLiteral( "files_sha256" ) ).toMap();

        Q_ASSERT( !filesChecksum.isEmpty() );

        const QVariantMap attributes = newData.value( QStringLiteral( "attributes" ) ).toMap();
        const QStringList attributeNames = attributes.keys();

        for ( const QString &fieldName : attributeNames )
        {
          const QString fileName = attributes.value( fieldName ).toString();
          if ( !filesChecksum.contains( fileName ) )
          {
            // Not a file attachment, skip ahead
            continue;
          }

          const QString key = QStringLiteral( "%1//%2//%3" ).arg( localLayerId, localPk, fieldName );
          const QString fileChecksum = filesChecksum.value( fileName ).toString();

          fileNames.insert( key, fileName );
          fileChecksums.insert( fileName, fileChecksum );
        }
      }
    }

    if ( method != QStringLiteral( "create" ) && method != QStringLiteral( "delete" ) && method != QStringLiteral( "patch" ) )
    {
      QgsLogger::debug( QStringLiteral( "File `%1` contains unknown method `%2`" ).arg( mFileName, method ) );
      Q_ASSERT( 0 );
    }
  }

  QVariantMap fileNameChecksum;
  const QStringList fileNamesList = fileNames.values();

  for ( const QString &fileName : fileNamesList )
  {
    fileNameChecksum.insert( fileName, fileChecksums.value( fileName ) );
  }

  return fileNameChecksum;
}

void QfDeltaFileWrapper::addPatch( const QgsProject *project, const QString &localLayerId, const QString &sourceLayerId, const QString &localPkAttrName, const QString &sourcePkAttrName, const QgsFeature &oldFeature, const QgsFeature &newFeature, bool storeSnapshot )
{
  QVariant localPk = oldFeature.attribute( localPkAttrName );
  QVariant sourcePk = oldFeature.attribute( sourcePkAttrName );
  QJsonObject delta(
    {
      { "localPk", QgsVariantUtils::isNull( localPk ) ? QString() : localPk.toString() },
      { "localLayerId", localLayerId },
      { "localLayerCrs", crsByLayerId( project, localLayerId ) },
      { "localLayerName", nameByLayerId( project, localLayerId ) },
      { "method", "patch" },
      { "sourcePk", QgsVariantUtils::isNull( sourcePk ) ? QString() : sourcePk.toString() },
      { "sourceLayerId", sourceLayerId },
      { "uuid", QUuid::createUuidV7().toString( QUuid::WithoutBraces ) },
      { "exportId", QfCloudUtils::projectSetting( mCloudProjectId, QStringLiteral( "lastExportId" ) ).toString() },
      { "clientId", QfCloudUtils::projectSetting( mCloudProjectId, QStringLiteral( "lastLocalExportId" ) ).toString() },
    } );

  const QgsGeometry oldGeom = oldFeature.geometry();
  const QgsGeometry newGeom = newFeature.geometry();
  const QgsAttributes oldAttrs = oldFeature.attributes();
  const QgsAttributes newAttrs = newFeature.attributes();
  QJsonObject oldData;
  QJsonObject newData;
  bool hasFeatureChanged = false;

  if ( !oldGeom.isExactlyEqual( newGeom ) )
  {
    oldData.insert( QStringLiteral( "geometry" ), geometryToJsonValue( oldGeom ) );
    newData.insert( QStringLiteral( "geometry" ), geometryToJsonValue( newGeom ) );
    hasFeatureChanged = true;
  }
  else if ( storeSnapshot )
  {
    oldData.insert( QStringLiteral( "geometry" ), geometryToJsonValue( oldGeom ) );
  }

  QgsFields fields;
  QgsFields oldFields = oldFeature.fields();
  QgsFields newFields = newFeature.fields();
  int ignoredFields = 0;

  const int fieldCount = newFields.count();
  for ( int idx = 0; idx < fieldCount; idx++ )
  {
    const QgsField newField = newFields.at( idx );
    const int oldFieldIdx = oldFields.indexFromName( newField.name() );

    switch ( newFields.fieldOrigin( idx ) )
    {
      case Qgis::FieldOrigin::Expression:
      case Qgis::FieldOrigin::Edit:
      // TODO probably one day when QField supports editable joins we need to change that, if the other feature change is not a separate delta.
      case Qgis::FieldOrigin::Join:
        ignoredFields++;
        continue;

      case Qgis::FieldOrigin::Provider:
      case Qgis::FieldOrigin::Unknown:
        break;
    }

    Q_ASSERT( oldFieldIdx != -1 );

    // Check if the new field is present in the fields of the old feature.
    // This would happen when there are calculated or joined fields. However, they should be already filtered out.
    if ( oldFieldIdx == -1 )
    {
      QgsLogger::warning( QStringLiteral( "Unable to find field \"%1\" in the fields of the old feature." ).arg( newField.name() ) );
      ignoredFields++;
      continue;
    }

    QgsField oldField = oldFields.at( oldFieldIdx );

    // check if types do match, but remember the delta anyways.
    // NOTE there is no known situation when it is expected to happen.
    if ( oldField.type() != newField.type() )
    {
      QgsLogger::warning( QStringLiteral( "Field \"%1\" has field types mismatch: %2 and %3." ).arg( oldField.name() ).arg( oldField.type() ).arg( newField.type() ) );
    }

    fields.append( newField );
  }

  Q_ASSERT( fields.count() == newFields.count() - ignoredFields );

  QJsonObject tmpOldAttrs;
  QJsonObject tmpNewAttrs;
  for ( const QgsField &field : fields )
  {
    const QString name = field.name();
    const int oldFieldIdx = oldFields.indexFromName( name );
    const int newFieldIdx = newFields.indexFromName( name );

    Q_ASSERT( oldFieldIdx != -1 );
    Q_ASSERT( newFieldIdx != -1 );

    const QVariant oldVal = oldAttrs.at( oldFieldIdx );
    const QVariant newVal = newAttrs.at( newFieldIdx );

    // if the values are different OR one is null and the other has nullable value (e.g. integers: NULL and 0)
    if ( newVal != oldVal || QgsVariantUtils::isNull( oldVal ) != QgsVariantUtils::isNull( newVal ) )
    {
      tmpOldAttrs.insert( name, attributeToJsonValue( oldVal ) );
      tmpNewAttrs.insert( name, attributeToJsonValue( newVal ) );

      hasFeatureChanged = true;
    }
    else if ( storeSnapshot )
    {
      tmpOldAttrs.insert( name, attributeToJsonValue( oldVal ) );
    }
  }

  // if features are completely equal, there is no need to change the JSON
  if ( !hasFeatureChanged )
    return;

  if ( !tmpOldAttrs.isEmpty() || !tmpNewAttrs.isEmpty() )
  {
    oldData.insert( QStringLiteral( "attributes" ), tmpOldAttrs );
    newData.insert( QStringLiteral( "attributes" ), tmpNewAttrs );

    QJsonObject oldFileChecksums;
    QJsonObject newFileChecksums;
    std::tie( newFileChecksums, oldFileChecksums ) = addAttachments( project, localLayerId, tmpNewAttrs, tmpOldAttrs );
    if ( !oldFileChecksums.isEmpty() )
    {
      oldData.insert( QStringLiteral( "files_sha256" ), oldFileChecksums );
    }

    if ( !newFileChecksums.isEmpty() )
    {
      newData.insert( QStringLiteral( "files_sha256" ), newFileChecksums );
    }
  }

  newData.insert( QStringLiteral( "is_snapshot" ), false );
  oldData.insert( QStringLiteral( "is_snapshot" ), storeSnapshot );

  delta.insert( QStringLiteral( "old" ), oldData );
  delta.insert( QStringLiteral( "new" ), newData );
  appendDelta( delta );
}

std::tuple<QJsonObject, QJsonObject> QfDeltaFileWrapper::addAttachments( const QgsProject *project, const QString &localLayerId, const QJsonObject &newAttrs, const QJsonObject &oldAttrs )
{
  QJsonObject newFileChecksums;
  QJsonObject oldFileChecksums;

  const QStringList attachmentFieldsList = attachmentFieldNames( project, localLayerId );
  const QStringList newAttrNames = newAttrs.keys();
  for ( const QString &name : newAttrNames )
  {
    if ( attachmentFieldsList.contains( name ) )
    {
      const QString homeDir = project->homePath();
      const QString oldFileName = oldAttrs.value( name ).toString();
      const QString newFileName = newAttrs.value( name ).toString();

      // if the file name is an empty or null string, there is not much we can do
      if ( !oldFileName.isEmpty() )
      {
        const QString oldFullFileName = QFileInfo( oldFileName ).isAbsolute() ? oldFileName : QStringLiteral( "%1/%2" ).arg( homeDir, oldFileName );
        const QByteArray oldFileChecksum = QfFileUtils::fileChecksum( oldFullFileName, QCryptographicHash::Sha256 );
        const QJsonValue oldFileChecksumJson = oldFileChecksum.isEmpty() ? QJsonValue::Null : QJsonValue( QString( oldFileChecksum.toHex() ) );
        oldFileChecksums.insert( oldFileName, oldFileChecksumJson );
      }

      if ( !newFileName.isEmpty() )
      {
        const QString newFullFileName = QFileInfo( newFileName ).isAbsolute() ? newFileName : QStringLiteral( "%1/%2" ).arg( homeDir, newFileName );
        const QByteArray newFileChecksum = QfFileUtils::fileChecksum( newFullFileName, QCryptographicHash::Sha256 );
        const QJsonValue newFileChecksumJson = newFileChecksum.isEmpty() ? QJsonValue::Null : QJsonValue( QString( newFileChecksum.toHex() ) );
        newFileChecksums.insert( newFileName, newFileChecksumJson );
      }
    }
  }

  return std::make_tuple( newFileChecksums, oldFileChecksums );
}

void QfDeltaFileWrapper::addDelete( const QgsProject *project, const QString &localLayerId, const QString &sourceLayerId, const QString &localPkAttrName, const QString &sourcePkAttrName, const QgsFeature &oldFeature )
{
  QVariant localPk = oldFeature.attribute( localPkAttrName );
  QVariant sourcePk = oldFeature.attribute( sourcePkAttrName );
  QJsonObject delta(
    {
      { "localPk", QgsVariantUtils::isNull( localPk ) ? QString() : localPk.toString() },
      { "localLayerId", localLayerId },
      { "localLayerCrs", crsByLayerId( project, localLayerId ) },
      { "localLayerName", nameByLayerId( project, localLayerId ) },
      { "method", "delete" },
      { "sourcePk", QgsVariantUtils::isNull( sourcePk ) ? QString() : sourcePk.toString() },
      { "sourceLayerId", sourceLayerId },
      { "uuid", QUuid::createUuidV7().toString( QUuid::WithoutBraces ) },
      { "exportId", QfCloudUtils::projectSetting( mCloudProjectId, QStringLiteral( "lastExportId" ) ).toString() },
      { "clientId", QfCloudUtils::projectSetting( mCloudProjectId, QStringLiteral( "lastLocalExportId" ) ).toString() },
    } );

  const QStringList attachmentFieldsList = attachmentFieldNames( project, localLayerId );
  const QgsAttributes oldAttrs = oldFeature.attributes();
  QJsonObject oldData( { { "geometry", geometryToJsonValue( oldFeature.geometry() ) } } );
  QJsonObject tmpOldAttrs;
  QJsonObject tmpOldFileChecksums;

  for ( int idx = 0; idx < oldAttrs.count(); ++idx )
  {
    const QVariant oldVal = oldAttrs.at( idx );
    const QString name = oldFeature.fields().at( idx ).name();
    tmpOldAttrs.insert( name, attributeToJsonValue( oldVal ) );

    if ( attachmentFieldsList.contains( name ) && !oldVal.toString().isNull() )
    {
      const QString oldFileName = oldVal.toString();
      const QString oldFullFileName = QFileInfo( oldFileName ).isAbsolute() ? oldFileName : QStringLiteral( "%1/%2" ).arg( project->homePath(), oldFileName );
      const QByteArray oldFileChecksum = QfFileUtils::fileChecksum( oldFullFileName, QCryptographicHash::Sha256 );
      const QJsonValue oldFileChecksumJson = oldFileChecksum.isEmpty() ? QJsonValue::Null : QJsonValue( QString( oldFileChecksum.toHex() ) );

      tmpOldFileChecksums.insert( oldFileName, oldFileChecksumJson );
    }
  }

  if ( !tmpOldAttrs.isEmpty() )
  {
    oldData.insert( QStringLiteral( "attributes" ), tmpOldAttrs );

    if ( !tmpOldFileChecksums.isEmpty() )
    {
      oldData.insert( QStringLiteral( "files_sha256" ), tmpOldFileChecksums );
    }
  }
  else
  {
    Q_ASSERT( tmpOldFileChecksums.isEmpty() );
  }

  delta.insert( QStringLiteral( "old" ), oldData );
  appendDelta( delta );
}


void QfDeltaFileWrapper::addCreate( const QgsProject *project, const QString &localLayerId, const QString &sourceLayerId, const QString &localPkAttrName, const QString &sourcePkAttrName, const QgsFeature &newFeature )
{
  QVariant localPk = newFeature.attribute( localPkAttrName );
  QVariant sourcePk = newFeature.attribute( sourcePkAttrName );
  QJsonObject delta(
    {
      { "localPk", QgsVariantUtils::isNull( localPk ) ? QString() : localPk.toString() },
      { "localLayerId", localLayerId },
      { "localLayerCrs", crsByLayerId( project, localLayerId ) },
      { "localLayerName", nameByLayerId( project, localLayerId ) },
      { "method", "create" },
      { "sourcePk", QgsVariantUtils::isNull( sourcePk ) ? QString() : sourcePk.toString() },
      { "sourceLayerId", sourceLayerId },
      { "uuid", QUuid::createUuidV7().toString( QUuid::WithoutBraces ) },
      { "exportId", QfCloudUtils::projectSetting( mCloudProjectId, QStringLiteral( "lastExportId" ) ).toString() },
      { "clientId", QfCloudUtils::projectSetting( mCloudProjectId, QStringLiteral( "lastLocalExportId" ) ).toString() },
    } );
  const QgsAttributes newAttrs = newFeature.attributes();
  const QgsFields newFields = newFeature.fields();
  QJsonObject newData( { { "geometry", geometryToJsonValue( newFeature.geometry() ) } } );
  QJsonObject tmpNewAttrs;

  for ( int idx = 0; idx < newAttrs.count(); ++idx )
  {
    const QVariant newVal = newAttrs.at( idx );
    const QgsField newField = newFields.at( idx );
    const QString name = newField.name();

    switch ( newFields.fieldOrigin( idx ) )
    {
      case Qgis::FieldOrigin::Expression:
      case Qgis::FieldOrigin::Edit:
      // TODO probably one day when QField supports editable joins we need to change that, if the other feature change is not a separate delta.
      case Qgis::FieldOrigin::Join:
        continue;

      case Qgis::FieldOrigin::Provider:
      case Qgis::FieldOrigin::Unknown:
        break;
    }

    tmpNewAttrs.insert( name, attributeToJsonValue( newVal ) );
  }

  if ( !tmpNewAttrs.isEmpty() )
  {
    newData.insert( QStringLiteral( "attributes" ), tmpNewAttrs );

    QJsonObject dummyOldFileChecksums;
    QJsonObject newFileChecksums;
    std::tie( newFileChecksums, dummyOldFileChecksums ) = addAttachments( project, localLayerId, tmpNewAttrs );
    if ( !newFileChecksums.isEmpty() )
    {
      newData.insert( QStringLiteral( "files_sha256" ), newFileChecksums );
    }
  }

  delta.insert( QStringLiteral( "new" ), newData );

  appendDelta( delta );
}

void QfDeltaFileWrapper::appendDelta( const QJsonObject &delta )
{
  if ( mIsPushing )
  {
    mPendingDeltas << delta;
  }
  else
  {
    mergeDelta( delta );
  }
}

void QfDeltaFileWrapper::mergeCreateDelta( const QJsonObject &delta )
{
  Q_ASSERT( delta.value( QStringLiteral( "method" ) ) == "create" );

  QJsonObject newData = delta.value( QStringLiteral( "new" ) ).toObject();

  const QString localPk = delta.value( QStringLiteral( "localPk" ) ).toString();
  const QString localLayerId = delta.value( QStringLiteral( "localLayerId" ) ).toString();
  const QString existingDeltaUuid = mLocalPkToDeltaUuid[localLayerId].take( localPk );

  if ( !existingDeltaUuid.isEmpty() )
  {
    const int existingDeltaIdx = getDeltaIndexByUuid( existingDeltaUuid );

    Q_ASSERT( existingDeltaIdx >= 0 );

    const QJsonObject existingDelta = mDeltas.at( existingDeltaIdx ).toObject();
    const QString existingDeltaMethod = existingDelta.value( QStringLiteral( "method" ) ).toString();

    // There is a change that the current "create" delta is actually the "undo" of a "delete" delta from earlier.
    // In those cases we just discard both deltas like nothing happened
    if ( existingDeltaMethod == QStringLiteral( "delete" ) )
    {
      const QJsonObject existingDeltaOldData = existingDelta.value( QStringLiteral( "old" ) ).toObject();

      // the newly added "create" delta matches 1:1 with previously existing "delete" delta
      if ( existingDeltaOldData == newData )
      {
        Q_ASSERT( existingDelta.value( QStringLiteral( "localLayerId" ) ).toString() == localLayerId );
        Q_ASSERT( existingDelta.value( QStringLiteral( "localPk" ) ).toString() == localPk );

        mDeltas.removeAt( existingDeltaIdx );
        mIsDirty = true;

        emit countChanged();

        QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::mergeCreateDelta: removed delete delta instead of adding a create delta: %1" ).arg( existingDeltaIdx ), 3 );

        return;
      }
    }
  }

  mDeltas.append( delta );
  mIsDirty = true;

  QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::mergeCreateDelta: Added a new create delta: %1" ).arg( QJsonDocument( delta ).toJson( QJsonDocument::Compact ) ), 3 );

  mLocalPkToDeltaUuid[localLayerId][localPk] = delta.value( QStringLiteral( "uuid" ) ).toString();

  emit countChanged();
}

void QfDeltaFileWrapper::mergeDeleteDelta( const QJsonObject &delta )
{
  Q_ASSERT( delta.value( QStringLiteral( "method" ) ) == "delete" );

  const QString localLayerId = delta.value( QStringLiteral( "localLayerId" ) ).toString();
  QMap<QString, QString> layerPkDeltaIdx = mLocalPkToDeltaUuid.value( localLayerId );
  QString localPk = delta.value( QStringLiteral( "localPk" ) ).toString();

  if ( layerPkDeltaIdx.contains( localPk ) )
  {
    const QString existingDeltaUuid = layerPkDeltaIdx.take( localPk );
    const int existingDeltaIdx = getDeltaIndexByUuid( existingDeltaUuid );

    Q_ASSERT( existingDeltaIdx >= 0 );

    // Feature creation/deletion occurred in the same delta session, just remove as if nothing had ever occurred
    const QJsonObject existingDelta = mDeltas.at( existingDeltaIdx ).toObject();
    const QString existingDeltaMethod = existingDelta.value( QStringLiteral( "method" ) ).toString();

    Q_ASSERT( existingDeltaMethod == QStringLiteral( "create" ) || existingDeltaMethod == QStringLiteral( "patch" ) );

    // we should remove the "create" delta if it is for the same feature, but must keep the "patch" delta, because othrewise it will not work with the undo/redo feature.
    if ( existingDeltaMethod == QStringLiteral( "create" ) )
    {
      mDeltas.removeAt( existingDeltaIdx );
      mIsDirty = true;

      QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::mergeDeleteDelta: removed the create delta: %1" ).arg( QJsonDocument( delta ).toJson( QJsonDocument::Compact ) ), 3 );

      mLocalPkToDeltaUuid[localLayerId].remove( localPk );

      emit countChanged();

      return;
    }
  }

  mDeltas.append( delta );
  mIsDirty = true;

  QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::mergeDeleteDelta: Added a new delete delta: %1" ).arg( QJsonDocument( delta ).toJson( QJsonDocument::Compact ) ), 3 );

  mLocalPkToDeltaUuid[localLayerId][localPk] = delta.value( QStringLiteral( "uuid" ) ).toString();

  emit countChanged();
}

void QfDeltaFileWrapper::mergePatchDelta( const QJsonObject &delta )
{
  Q_ASSERT( delta.value( QStringLiteral( "method" ) ) == "patch" );

  QJsonObject oldData = delta.value( QStringLiteral( "old" ) ).toObject();
  QJsonObject newData = delta.value( QStringLiteral( "new" ) ).toObject();

  QJsonObject tmpOldAttrs;
  QJsonObject tmpOldFileChecksum;
  if ( oldData.contains( QStringLiteral( "attributes" ) ) )
  {
    tmpOldAttrs = oldData.value( QStringLiteral( "attributes" ) ).toObject();
  }
  if ( oldData.contains( QStringLiteral( "files_sha256" ) ) )
  {
    tmpOldFileChecksum = oldData.value( QStringLiteral( "files_sha256" ) ).toObject();
  }

  QString newGeomString;
  QJsonObject tmpNewAttrs;
  QJsonObject tmpNewFileChecksum;
  if ( newData.contains( QStringLiteral( "geometry" ) ) )
  {
    newGeomString = newData.value( QStringLiteral( "geometry" ) ).toString();
  }
  if ( newData.contains( QStringLiteral( "attributes" ) ) )
  {
    tmpNewAttrs = newData.value( QStringLiteral( "attributes" ) ).toObject();
  }
  if ( newData.contains( QStringLiteral( "attributes" ) ) )
  {
    tmpNewAttrs = newData.value( QStringLiteral( "attributes" ) ).toObject();
  }
  if ( newData.contains( QStringLiteral( "files_sha256" ) ) )
  {
    tmpNewFileChecksum = newData.value( QStringLiteral( "files_sha256" ) ).toObject();
  }

  mIsDirty = true;

  const QString localPk = delta.value( QStringLiteral( "localPk" ) ).toString();
  const QString localLayerId = delta.value( QStringLiteral( "localLayerId" ) ).toString();
  QMap<QString, QString> layerPkDeltaIdx = mLocalPkToDeltaUuid.value( localLayerId );

#ifdef QFIELDDEBUG
  {
    QStringList layerPkDeltaIdxDetails;
    for ( auto [key, value] : layerPkDeltaIdx.asKeyValueRange() )
    {
      layerPkDeltaIdxDetails << QStringLiteral( "%1 => %2" ).arg( key, value );
    }
    QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::mergePatchDelta: localPk= %1 layerPkDeltaIdx= %2" ).arg( localPk, layerPkDeltaIdxDetails.join( "," ) ), 3 );
  }
#endif

  // check if there is a patch delta that refers to the same `localLayerId` and `localPk`
  // we might get here if we did 0) existing f1 1) modify f1 2) delete f1 3) undo 4) undo
  if ( !layerPkDeltaIdx.contains( localPk ) )
  {
    QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::mergePatchDelta: does not contain PK, trying to find a patch delta..." ), 3 );

    for ( qsizetype i = mDeltas.size() - 1; i >= 0; i-- )
    {
      const QJsonObject existingDelta = mDeltas[i].toObject();

      const QString existingLayerId = existingDelta.value( QStringLiteral( "localLayerId" ) ).toString();
      const QString existingLocalPk = existingDelta.value( QStringLiteral( "localPk" ) ).toString();
      const QString existingMethod = existingDelta.value( QStringLiteral( "method" ) ).toString();

      if ( existingLayerId == localLayerId && existingLocalPk == localPk && existingMethod == "patch" )
      {
        QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::mergePatchDelta: patch delta found!" ), 3 );

        layerPkDeltaIdx[localPk] = existingDelta.value( "uuid" ).toString();
        break;
      }
    }
  }

#ifdef QFIELDDEBUG
  {
    QStringList layerPkDeltaIdxDetails;
    for ( auto [key, value] : layerPkDeltaIdx.asKeyValueRange() )
    {
      layerPkDeltaIdxDetails << QStringLiteral( "%1 => %2" ).arg( key, value );
    }
    QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::mergePatchDelta: localPk= %1 layerPkDeltaIdx= %2" ).arg( localPk, layerPkDeltaIdxDetails.join( "," ) ), 3 );
  }
#endif

  if ( layerPkDeltaIdx.contains( localPk ) )
  {
    const QString existingDeltaUuid = layerPkDeltaIdx.take( localPk );
    const int existingDeltaIdx = getDeltaIndexByUuid( existingDeltaUuid );

    Q_ASSERT( existingDeltaIdx >= 0 );

    QJsonObject existingDelta = mDeltas.at( existingDeltaIdx ).toObject();
    const QString existingDeltaMethod = existingDelta.value( QStringLiteral( "method" ) ).toString();
    QJsonObject existingDeltaNewData = existingDelta.value( QStringLiteral( "new" ) ).toObject();
    QJsonObject existingDeltaOldData = existingDelta.value( QStringLiteral( "old" ) ).toObject();
    QJsonObject existingDeltaNewAttrs = existingDeltaNewData.value( QStringLiteral( "attributes" ) ).toObject();
    QJsonObject existingDeltaOldAttrs = existingDeltaOldData.value( QStringLiteral( "attributes" ) ).toObject();

    // add the attributes of the current delta in the old delta
    const QStringList attributeNames = tmpNewAttrs.keys();
    for ( const QString &attributeName : attributeNames )
    {
      existingDeltaNewAttrs.insert( attributeName, tmpNewAttrs.value( attributeName ) );

      // previous patch did not contain this attribute change, add old attribute value
      if ( !existingDeltaOldAttrs.contains( attributeName ) )
      {
        existingDeltaOldAttrs.insert( attributeName, tmpOldAttrs.value( attributeName ) );
      }
    }
    existingDeltaOldData.insert( QStringLiteral( "attributes" ), existingDeltaOldAttrs );
    existingDeltaNewData.insert( QStringLiteral( "attributes" ), existingDeltaNewAttrs );

    // if the current delta has a geometry, replace in the old delta
    if ( !newGeomString.isEmpty() )
    {
      existingDeltaNewData.insert( QStringLiteral( "geometry" ), newGeomString );

      if ( !existingDeltaOldData.contains( "geometry" ) )
      {
        // Previous patch did not contain a geometry change, add old geometry data
        existingDeltaOldData.insert( "geometry", oldData.value( QStringLiteral( "geometry" ) ) );
      }
    }


    // add new file addition / deletion of the current delta in the old delta
    QJsonObject existingDeltaOldFileChecksums = existingDeltaOldData.value( QStringLiteral( "files_sha256" ) ).toObject();
    const QStringList oldFileChecksums = tmpOldFileChecksum.keys();
    for ( const QString &oldFileChecksum : oldFileChecksums )
    {
      if ( !existingDeltaOldFileChecksums.contains( oldFileChecksum ) )
      {
        existingDeltaOldFileChecksums.insert( oldFileChecksum, tmpOldFileChecksum.value( oldFileChecksum ) );
      }
    }

    QJsonObject existingDeltaNewFileChecksums = existingDeltaNewData.value( QStringLiteral( "files_sha256" ) ).toObject();
    const QStringList newFileChecksums = tmpNewFileChecksum.keys();
    for ( const QString &newFileChecksum : newFileChecksums )
    {
      if ( !existingDeltaNewFileChecksums.contains( newFileChecksum ) )
      {
        existingDeltaNewFileChecksums.insert( newFileChecksum, tmpNewFileChecksum.value( newFileChecksum ) );
      }
      else
      {
        existingDeltaNewFileChecksums[newFileChecksum] = tmpNewFileChecksum.value( newFileChecksum );
      }
    }

    if ( !existingDeltaOldFileChecksums.isEmpty() )
    {
      const QVariantList oldAttributes = existingDeltaOldAttrs.toVariantMap().values();
      QJsonObject refreshedDeltaOldFileChecksums;
      QJsonObject::const_iterator it = existingDeltaOldFileChecksums.constBegin();
      while ( it != existingDeltaOldFileChecksums.constEnd() )
      {
        if ( oldAttributes.contains( it.key() ) )
        {
          refreshedDeltaOldFileChecksums.insert( it.key(), it.value() );
        }
        ++it;
      }

      if ( !refreshedDeltaOldFileChecksums.isEmpty() )
      {
        existingDeltaOldData.insert( "files_sha256", refreshedDeltaOldFileChecksums );
      }
    }

    if ( !existingDeltaNewFileChecksums.isEmpty() )
    {
      const QVariantList newAttributes = existingDeltaNewAttrs.toVariantMap().values();
      QJsonObject refreshedDeltaNewFileChecksums;
      QJsonObject::const_iterator it = existingDeltaNewFileChecksums.constBegin();
      while ( it != existingDeltaNewFileChecksums.constEnd() )
      {
        if ( newAttributes.contains( it.key() ) )
        {
          refreshedDeltaNewFileChecksums.insert( it.key(), it.value() );
        }
        ++it;
      }

      if ( !refreshedDeltaNewFileChecksums.isEmpty() )
      {
        existingDeltaNewData.insert( "files_sha256", refreshedDeltaNewFileChecksums );
      }
    }

    // now patch `existingDelta` with the changes from above
    existingDelta.insert( QStringLiteral( "new" ), existingDeltaNewData );
    existingDelta.insert( QStringLiteral( "sourcePk" ), delta.value( QStringLiteral( "sourcePk" ) ) );

    if ( existingDeltaMethod == QStringLiteral( "create" ) )
    {
      mDeltas.replace( existingDeltaIdx, existingDelta );
      mIsDirty = true;

      QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::mergePatchDelta: replaced an existing create delta: %1" ).arg( QJsonDocument( existingDelta ).toJson( QJsonDocument::Compact ) ), 3 );

      mLocalPkToDeltaUuid[localLayerId][localPk] = existingDelta.value( QStringLiteral( "uuid" ) ).toString();

      return;
    }
    else if ( existingDeltaMethod == QStringLiteral( "patch" ) )
    {
      // only "patch" deltas have "old" value
      existingDelta.insert( QStringLiteral( "old" ), existingDeltaOldData );

      // remove the existing delta
      mDeltas.removeAt( existingDeltaIdx );

      // and only re-add it if there is actual change between the `old` and `new` data in the delta
      if ( deltaContainsActualChange( existingDelta ) )
      {
        mDeltas.append( existingDelta );

        mLocalPkToDeltaUuid[localLayerId][localPk] = existingDelta.value( QStringLiteral( "uuid" ) ).toString();

        QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::mergePatchDelta: re-added a patch delta: %1 " ).arg( QJsonDocument( existingDelta ).toJson( QJsonDocument::Compact ) ), 3 );
      }
      else
      {
        mLocalPkToDeltaUuid[localLayerId].remove( localPk );

        QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::mergePatchDelta: removed a patch delta: %1" ).arg( QJsonDocument( existingDelta ).toJson( QJsonDocument::Compact ) ), 3 );
      }

      mIsDirty = true;

      emit countChanged();

      return;
    }
    else
    {
      // cannot be a delete delta, nor it can be any unknown delta method
      Q_ASSERT( false );
    }
  }
  else
  {
    mDeltas.append( delta );
    mIsDirty = true;

    QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::mergePatchDelta: added a new patch delta: %1" ).arg( QJsonDocument( delta ).toJson( QJsonDocument::Compact ) ), 3 );

    mLocalPkToDeltaUuid[localLayerId][localPk] = delta.value( QStringLiteral( "uuid" ) ).toString();

    emit countChanged();
  }
}

void QfDeltaFileWrapper::mergeDelta( const QJsonObject &delta )
{
  const QString deltaMethod = delta.value( "method" ).toString();
  if ( deltaMethod == "create" )
  {
    mergeCreateDelta( delta );
  }
  else if ( deltaMethod == "delete" )
  {
    mergeDeleteDelta( delta );
  }
  else if ( deltaMethod == "patch" )
  {
    mergePatchDelta( delta );
  }
  else
  {
    qWarning() << QStringLiteral( "Unknown delta method: %s" ).arg( deltaMethod );
    Q_ASSERT( 0 );
  }
}

void QfDeltaFileWrapper::setIsPushing( bool isPushing )
{
  if ( mIsPushing == isPushing )
    return;

  mIsPushing = isPushing;
  emit isPushingChanged();

  if ( !mIsPushing && !mPendingDeltas.isEmpty() )
  {
    for ( const QJsonObject &delta : std::as_const( mPendingDeltas ) )
    {
      mergeDelta( delta );
    }
    mPendingDeltas.clear();
  }
}

QJsonValue QfDeltaFileWrapper::geometryToJsonValue( const QgsGeometry &geom ) const
{
  if ( geom.isNull() )
  {
    return QJsonValue::Null;
  }

  QString wkt = geom.asWkt();

  if ( wkt.trimmed().isEmpty() )
  {
    return QJsonValue::Null;
  }

  return QJsonValue( wkt );
}


QStringList QfDeltaFileWrapper::deltaLayerIds() const
{
  QStringList layerIds;

  for ( const QJsonValue &v : std::as_const( mDeltas ) )
  {
    QJsonObject deltaItem = v.toObject();
    const QString layerId = deltaItem.value( QStringLiteral( "layerId" ) ).toString();

    if ( !layerIds.contains( layerId ) )
      layerIds.append( layerId );
  }

  return layerIds;
}


bool QfDeltaFileWrapper::isDeltaBeingApplied() const
{
  return mIsDeltaFileBeingApplied;
}


bool QfDeltaFileWrapper::apply( const QgsProject *project )
{
  return applyInternal( project, QJsonArray( mDeltas ), false );
}


bool QfDeltaFileWrapper::applyReversed( const QgsProject *project )
{
  return applyInternal( project, QJsonArray( mDeltas ), true );
}


bool QfDeltaFileWrapper::applyInternal( const QgsProject *project, const QJsonArray &deltasToApply, bool shouldApplyInReverse )
{
  if ( !toFile() )
    return false;

  bool isSuccess = true;

  // 1) get all vector layers referenced in the delta file and make them editable
  QHash<QString, QgsVectorLayer *> vectorLayers;
  QSet<QString> editingLayerIds;
  for ( const QJsonValueConstRef &deltaJson : deltasToApply )
  {
    const QVariantMap delta = deltaJson.toObject().toVariantMap();
    const QString layerId = delta.value( QStringLiteral( "localLayerId" ) ).toString();

    if ( vectorLayers.contains( layerId ) )
    {
      continue;
    }

    QgsVectorLayer *vl = static_cast<QgsVectorLayer *>( project->mapLayer( layerId ) );

    if ( !vl )
    {
      isSuccess = false;
      break;
    }

    if ( vl->isEditable() )
    {
      if ( !vl->commitChanges( false ) )
      {
        isSuccess = false;
        break;
      }

      editingLayerIds.insert( layerId );
    }
    else if ( !vl->startEditing() )
    {
      isSuccess = false;
      break;
    }

    vectorLayers.insert( vl->id(), vl );
  }

  mIsDeltaFileBeingApplied = true;

  // 2) actual application of the delta contents
  if ( isSuccess )
  {
    isSuccess = applyDeltasOnLayers( vectorLayers, deltasToApply, shouldApplyInReverse );
  }

  // 3) commit the changes, if fails, revert the rest of the layers
  if ( isSuccess )
  {
    for ( auto [layerId, vl] : vectorLayers.asKeyValueRange() )
    {
      if ( vl->commitChanges( !editingLayerIds.contains( layerId ) ) )
      {
        vectorLayers[layerId] = nullptr;
      }
      else
      {
        QgsMessageLog::logMessage( QStringLiteral( "Failed to commit layer with id \"%1\", all the rest layers will be rolled back" ).arg( layerId ) );
        isSuccess = false;
        break;
      }
    }
  }

  // 4) revert the changes that didn't manage to be applied
  if ( !isSuccess )
  {
    for ( auto [layerId, vl] : vectorLayers.asKeyValueRange() )
    {
      // the layer has already been committed
      if ( !vl )
      {
        continue;
      }

      // despite the error, try to rollback all the changes so far
      if ( !vl->rollBack( !editingLayerIds.contains( layerId ) ) )
      {
        QgsMessageLog::logMessage( QStringLiteral( "Failed to rollback layer with id \"%1\"" ).arg( layerId ) );
      }
    }
  }

  mIsDeltaFileBeingApplied = false;

  return isSuccess;
}


bool QfDeltaFileWrapper::applyDeltasOnLayers( QHash<QString, QgsVectorLayer *> &vectorLayers, const QJsonArray &deltasToApply, bool shouldApplyInReverse )
{
  QJsonArray deltas;

  if ( shouldApplyInReverse )
  {
    // not the most optimal solution, but at least the QJsonValues are not copied
    for ( qsizetype i = deltasToApply.size(); i > 0; )
    {
      deltas.append( deltasToApply[--i] );
    }
  }
  else
  {
    deltas = QJsonArray( deltasToApply );
  }

  for ( const QJsonValue &deltaJson : std::as_const( deltas ) )
  {
    const QVariantMap delta = deltaJson.toObject().toVariantMap();
    const QString layerId = delta.value( QStringLiteral( "localLayerId" ) ).toString();
    const QString localPk = delta.value( QStringLiteral( "localPk" ) ).toString();
    const QgsFields fields = vectorLayers[layerId]->fields();

    QString method = delta.value( QStringLiteral( "method" ) ).toString();
    QVariantMap oldValues = delta.value( QStringLiteral( "old" ) ).toMap();
    QVariantMap newValues = delta.value( QStringLiteral( "new" ) ).toMap();
    QgsFeature f;

    if ( shouldApplyInReverse )
    {
      if ( method == QStringLiteral( "create" ) )
      {
        method = QStringLiteral( "delete" );
      }
      else if ( method == QStringLiteral( "delete" ) )
      {
        method = QStringLiteral( "create" );
      }

      std::swap( oldValues, newValues );
    }

    Q_ASSERT( vectorLayers[layerId] );

    if ( !vectorLayers[layerId] )
    {
      return false;
    }

    if ( method != QStringLiteral( "create" ) )
    {
      QgsFeatureIterator it = vectorLayers[layerId]->getFeatures( localPkRequest( vectorLayers[layerId], { localPk } ) );

      if ( !it.nextFeature( f ) )
      {
        return false;
      }

      QgsFeature tempFeature;
      if ( it.nextFeature( tempFeature ) )
      {
        return false;
      }

      if ( !f.isValid() )
      {
        return false;
      }
    }

    if ( method == QStringLiteral( "create" ) )
    {
      Q_ASSERT( oldValues.isEmpty() );
      Q_ASSERT( !newValues.isEmpty() );

      const QString geomWkt = newValues.value( QStringLiteral( "geometry" ) ).toString();
      const QVariantMap attributes = newValues.value( QStringLiteral( "attributes" ) ).toMap();

      QgsGeometry geom;
      QgsAttributeMap qgsAttributeMap;

      if ( !geomWkt.isEmpty() )
      {
        geom = QgsGeometry::fromWkt( geomWkt );
      }

      for ( auto [attrName, attrValue] : attributes.asKeyValueRange() )
      {
        qgsAttributeMap.insert( fields.indexFromName( attrName ), attrValue );
      }

      QgsFeature createdFeature = QgsVectorLayerUtils::createFeature( vectorLayers[layerId], geom, qgsAttributeMap );

      Q_ASSERT( createdFeature.isValid() );

      if ( !vectorLayers[layerId]->addFeature( createdFeature ) )
      {
        return false;
      }
    }
    else if ( method == QStringLiteral( "delete" ) )
    {
      Q_ASSERT( newValues.isEmpty() );
      Q_ASSERT( !oldValues.isEmpty() );
      Q_ASSERT( f.isValid() );

      if ( !vectorLayers[layerId]->deleteFeature( f.id() ) )
      {
        return false;
      }
    }
    else if ( method == QStringLiteral( "patch" ) )
    {
      Q_ASSERT( !newValues.isEmpty() );
      Q_ASSERT( !oldValues.isEmpty() );
      Q_ASSERT( f.isValid() );

      const QString geomWkt = newValues.value( QStringLiteral( "geometry" ) ).toString();
      const QVariantMap attributes = newValues.value( QStringLiteral( "attributes" ) ).toMap();

      if ( !geomWkt.isEmpty() )
      {
        QgsGeometry geom = QgsGeometry::fromWkt( geomWkt );
        vectorLayers[layerId]->changeGeometry( f.id(), geom );
      }

      for ( auto [attrName, attrValue] : attributes.asKeyValueRange() )
      {
        if ( !vectorLayers[layerId]->changeAttributeValue( f.id(), fields.indexOf( attrName ), attrValue ) )
        {
          return false;
        }
      }
    }
    else
    {
      Q_ASSERT( 0 );
    }
  }

  return true;
}

bool QfDeltaFileWrapper::revertDelta( const QgsProject *project, const QString &uuid )
{
  const int deltaIndex = getDeltaIndexByUuid( uuid );
  if ( mIsPushing || deltaIndex < 0 )
  {
    return false;
  }

  const QJsonObject delta = mDeltas.at( deltaIndex ).toObject();
  const QString localLayerId = delta.value( QStringLiteral( "localLayerId" ) ).toString();
  const QString localPk = delta.value( QStringLiteral( "localPk" ) ).toString();

  QJsonArray deltasToRevert;
  QSet<QString> revertedUuids;
  for ( int i = deltaIndex; i < mDeltas.size(); i++ )
  {
    const QJsonObject otherDelta = mDeltas.at( i ).toObject();
    if ( otherDelta.value( QStringLiteral( "localLayerId" ) ).toString() == localLayerId && otherDelta.value( QStringLiteral( "localPk" ) ).toString() == localPk )
    {
      deltasToRevert.append( otherDelta );
      revertedUuids.insert( otherDelta.value( QStringLiteral( "uuid" ) ).toString() );
    }
  }

  if ( !applyInternal( project, deltasToRevert, true ) )
  {
    return false;
  }

  QJsonArray remainingDeltas;
  QString latestRemainingUuid;
  for ( const QJsonValueConstRef &deltaJson : std::as_const( mDeltas ) )
  {
    const QJsonObject otherDelta = deltaJson.toObject();
    const QString otherUuid = otherDelta.value( QStringLiteral( "uuid" ) ).toString();
    if ( revertedUuids.contains( otherUuid ) )
    {
      continue;
    }

    if ( otherDelta.value( QStringLiteral( "localLayerId" ) ).toString() == localLayerId && otherDelta.value( QStringLiteral( "localPk" ) ).toString() == localPk )
    {
      latestRemainingUuid = otherUuid;
    }

    remainingDeltas.append( otherDelta );
  }

  mDeltas = remainingDeltas;
  mIsDirty = true;

  if ( latestRemainingUuid.isEmpty() )
  {
    mLocalPkToDeltaUuid[localLayerId].remove( localPk );
  }
  else
  {
    mLocalPkToDeltaUuid[localLayerId][localPk] = latestRemainingUuid;
  }

  emit countChanged();

  return toFile();
}

QJsonValue QfDeltaFileWrapper::attributeToJsonValue( const QVariant &value )
{
  return QgsVariantUtils::isNull( value ) ? QJsonValue::Null : QJsonValue::fromVariant( value );
}

bool QfDeltaFileWrapper::isCreatedFeature( QgsVectorLayer *vl, QgsFeature feature )
{
  if ( !vl )
    return false;

  const QPair<int, QString> localPkAttrPair = getLocalPkAttribute( vl );
  // no local primary key, we can't assess state
  if ( localPkAttrPair.first == -1 )
  {
    return false;
  }

  const QString pk = feature.attribute( localPkAttrPair.second ).toString();
  const QString layerId = vl->id();

  return std::any_of( mDeltas.begin(), mDeltas.end(), [&layerId, &pk]( const QJsonValue &deltaJson ) {
    QVariantMap delta = deltaJson.toObject().toVariantMap();
    const QString method = delta.value( QStringLiteral( "method" ) ).toString();
    if ( method == QStringLiteral( "create" ) )
    {
      const QString localLayerId = delta.value( QStringLiteral( "localLayerId" ) ).toString();
      const QString localPk = delta.value( QStringLiteral( "localPk" ) ).toString();
      if ( localLayerId == layerId && localPk == pk )
      {
        return true;
      }
    }
    return false;
  } );
}


QPair<int, QString> QfDeltaFileWrapper::getLocalPkAttribute( const QgsVectorLayer *vl )
{
  const QgsFields fields = vl->fields();
  const QList<int> pkAttrs = vl->primaryKeyAttributes() << fields.indexFromName( QStringLiteral( "fid" ) );
  // we assume the first index to be the primary key index... kinda stupid, but memory layers don't have primary key at all, but we use it on geopackages, but... snap!
  const int pkAttrIdx = pkAttrs[0];

#ifdef QFIELDDEBUG
  {
    const QgsAttributeList primaryKeyAttributes = vl->primaryKeyAttributes();
    QStringList primaryKeyAttributesDetails;
    for ( const int &primaryKeyAttribute : primaryKeyAttributes )
    {
      primaryKeyAttributesDetails << QString::number( primaryKeyAttribute );
    }
    QStringList pkAttrsDetails;
    for ( const int &pkAttr : pkAttrs )
    {
      pkAttrsDetails << QString::number( pkAttr );
    }
    QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::getLocalPkAttribute: vl->primaryKeyglAttributes()= %1 pkAttrs= %2" ).arg( primaryKeyAttributesDetails.join( "," ), pkAttrsDetails.join( "," ) ), 3 );
  }
#endif

  if ( pkAttrIdx == -1 )
    return QPair<int, QString>( -1, QString() );

  const QString pkAttrName = fields.at( pkAttrIdx ).name();

  QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::getLocalPkAttribute: pkAttrName= %1 pkAttrIdx= %2" ).arg( pkAttrName, pkAttrIdx ), 3 );

  return QPair<int, QString>( pkAttrIdx, pkAttrName );
}


QgsFeatureRequest QfDeltaFileWrapper::localPkRequest( const QgsVectorLayer *vl, const QStringList &localPks )
{
  const QPair<int, QString> pkAttribute = getLocalPkAttribute( vl );
  if ( pkAttribute.second.isEmpty() || localPks.isEmpty() )
  {
    return QgsFeatureRequest().setFilterFid( FID_NULL );
  }

  QStringList quotedLocalPks;
  quotedLocalPks.reserve( localPks.size() );
  for ( const QString &localPk : localPks )
  {
    quotedLocalPks << QgsExpression::quotedString( localPk );
  }

  return QgsFeatureRequest( QgsExpression( QStringLiteral( "%1 IN (%2)" ).arg( QgsExpression::quotedColumnRef( pkAttribute.second ), quotedLocalPks.join( QLatin1String( ", " ) ) ) ) );
}


QPair<int, QString> QfDeltaFileWrapper::getSourcePkAttribute( const QgsVectorLayer *vl )
{
  QString pkAttrNamesAggr = vl->customProperty( QStringLiteral( "QFieldSync/sourceDataPrimaryKeys" ) ).toString();

  QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::getSourcePkAttribute: getting pkAttrNamesAggr= %1 with type= %2" ).arg( pkAttrNamesAggr, vl->customProperty( QStringLiteral( "QFieldSync/sourceDataPrimaryKeys" ) ).typeName() ), 3 );

  if ( pkAttrNamesAggr.isEmpty() )
  {
    QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::getSourcePkAttribute: empty pkAttrNamesAggr, gotcha!" ), 2 );

    return getLocalPkAttribute( vl );
  }

  QStringList pkAttrNames = pkAttrNamesAggr.split( QStringLiteral( "," ) );

  QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::getSourcePkAttribute: pk attrs pkAttrNames= %1" ).arg( pkAttrNames.size() ), 3 );

  if ( pkAttrNames.size() > 1 )
    return QPair<int, QString>( -1, QString() );

  const QString pkAttrName = pkAttrNames[0];
  const QgsFields fields = vl->fields();
  const int pkAttrIdx = fields.indexFromName( pkAttrName );

  QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::getSourcePkAttribute: pk pkAttrName= %1 with index= %2" ).arg( pkAttrName, pkAttrIdx ), 3 );

  if ( pkAttrIdx == -1 )
    return QPair<int, QString>( -1, QString() );

  return QPair<int, QString>( pkAttrIdx, pkAttrName );
}

QString QfDeltaFileWrapper::getSourceLayerId( const QgsVectorLayer *vl )
{
  QgsDebugMsgLevel( QStringLiteral( "DeltaFileWrapper::getSourceLayerId: remoteLayerId= %1" ).arg( vl ? vl->customProperty( QStringLiteral( "remoteLayerId" ) ).toString() : QString() ), 3 );

  return vl ? vl->customProperty( QStringLiteral( "remoteLayerId" ) ).toString() : QString();
}


int QfDeltaFileWrapper::getDeltaIndexByUuid( const QString &uuid ) const
{
  int idx = 0;

  for ( const QJsonValueConstRef &deltaJson : std::as_const( mDeltas ) )
  {
    Q_ASSERT( deltaJson.isObject() );

    const QVariantMap delta = deltaJson.toObject().toVariantMap();

    if ( delta.value( QStringLiteral( "uuid" ) ) == uuid )
    {
      return idx;
    }

    idx++;
  }

  return -1;
}

bool QfDeltaFileWrapper::deltaContainsActualChange( const QJsonObject &delta ) const
{
  const QJsonObject oldData = delta.value( QStringLiteral( "old" ) ).toObject();
  const QJsonObject newData = delta.value( QStringLiteral( "new" ) ).toObject();
  const QJsonObject newDataAttrs = newData.value( QStringLiteral( "attributes" ) ).toObject();
  const QJsonObject oldDataAttrs = oldData.value( QStringLiteral( "attributes" ) ).toObject();
  const QStringList newDataAttrNames = newData.value( QStringLiteral( "attributes" ) ).toObject().keys();

  // the attributes in the `newData` are always going to be a (full) subset of `oldData`
  if ( std::any_of( newDataAttrNames.begin(), newDataAttrNames.end(), [&newDataAttrs, &oldDataAttrs]( const QString &name ) { return newDataAttrs.value( name ) != oldDataAttrs.value( name ); } ) )
  {
    return true;
  }

  // no "geometry" in `newData` indicates there was no change in geometry
  if ( newData.value( QStringLiteral( "geometry" ) ).isUndefined() )
  {
    return false;
  }

  // when the "geometry" value differs, then it means the delta makes sense
  if ( newData.value( QStringLiteral( "geometry" ) ) != oldData.value( QStringLiteral( "geometry" ) ) )
  {
    return true;
  }

  return false;
}
```


