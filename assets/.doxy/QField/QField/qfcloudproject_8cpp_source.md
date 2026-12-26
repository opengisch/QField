

# File qfcloudproject.cpp

[**File List**](files.md) **>** [**core**](dir_aebb8dcc11953d78e620bbef0b9e2183.md) **>** [**qfieldcloud**](dir_d27ac98b23548f5810403c734ce9817b.md) **>** [**qfcloudproject.cpp**](qfcloudproject_8cpp.md)

[Go to the documentation of this file](qfcloudproject_8cpp.md)


```C++
/***************************************************************************
    qfcloudconnection.cpp
    ---------------------
    begin                : April 2025
    copyright            : (C) 2025 by Mathieu Pellerin
    email                : mathieu at opengis dot ch
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "qfappinterface.h"
#include "qfcloudconnection.h"
#include "qfcloudproject.h"
#include "qfcloudutils.h"
#include "qfdeltafilewrapper.h"
#include "qffileutils.h"
#include "qgsgpkgflusher.h"

#include <QDirIterator>
#include <QFileInfo>
#include <QQmlEngine>
#include <QTimer>
#include <qgsmessagelog.h>

#define MAX_REDIRECTS_ALLOWED 10
#define MAX_PARALLEL_REQUESTS 6
#define CACHE_PROJECT_DATA_SECS 1
#define QFIELDCLOUD_MINIMUM_RANGE_HEADER_LENGTH 1000000

QfCloudProject::QfCloudProject( const QString &id, QfCloudConnection *connection, QgsGpkgFlusher *gpkgFlusher )
  : mId( id ), mCloudConnection( connection ), mGpkgFlusher( gpkgFlusher )
{
  QQmlEngine::setObjectOwnership( this, QQmlEngine::CppOwnership );

  if ( mCloudConnection )
  {
    mUsername = mCloudConnection->username();
  }
}

void QfCloudProject::setSharedDatasetsProjectId( const QString &id )
{
  if ( mSharedDatasetsProjectId == id )
    return;

  mSharedDatasetsProjectId = id;
  emit sharedDatasetsProjectIdChanged();
}

void QfCloudProject::setType( ProjectType projectType )
{
  if ( mType == projectType )
    return;

  mType = projectType;
  emit typeChanged();
}

QfCloudProject::ProjectType QfCloudProject::typeFromString( const QString &type )
{
  const QString typeLower = type.toLower();
  if ( typeLower == QStringLiteral( "shared_datasets" ) )
  {
    return ProjectType::SharedDatasets;
  }
  else if ( typeLower == QStringLiteral( "template" ) )
  {
    return ProjectType::Template;
  }
  else
  {
    // "regular", empty, or any unknown value is treated as a regular project
    return ProjectType::Regular;
  }
}

void QfCloudProject::setIsPublic( bool isPublic )
{
  if ( mIsPublic == isPublic )
    return;

  mIsPublic = isPublic;
  emit isPublicChanged();
}

void QfCloudProject::setIsFeatured( bool isFeatured )
{
  if ( mIsFeatured == isFeatured )
    return;

  mIsFeatured = isFeatured;
  emit isFeaturedChanged();
}

void QfCloudProject::setOwner( const QString &owner )
{
  if ( mOwner == owner )
    return;

  mOwner = owner;
  emit ownerChanged();
}

void QfCloudProject::setName( const QString &name )
{
  if ( mName == name )
    return;

  mName = name;
  emit nameChanged();
}

void QfCloudProject::setDescription( const QString &description )
{
  if ( mDescription == description )
    return;

  mDescription = description;
  emit descriptionChanged();
}

void QfCloudProject::setUserRole( const QString &userRole )
{
  if ( mUserRole == userRole )
    return;

  mUserRole = userRole;
  emit userRoleChanged();
}

void QfCloudProject::setUserRoleOrigin( const QString &userRoleOrigin )
{
  if ( mUserRoleOrigin == userRoleOrigin )
    return;

  mUserRoleOrigin = userRoleOrigin;
  emit userRoleOriginChanged();
}

void QfCloudProject::setUserTeams( const QStringList &userTeams )
{
  if ( mUserTeams == userTeams )
    return;

  mUserTeams = userTeams;
  emit userTeamsChanged();
}

void QfCloudProject::setCanRepackage( bool canRepackage )
{
  if ( mCanRepackage == canRepackage )
    return;

  mCanRepackage = canRepackage;
  emit canRepackageChanged();
}

void QfCloudProject::setNeedsRepackaging( bool needsRepackaging )
{
  if ( mNeedsRepackaging == needsRepackaging )
    return;

  mNeedsRepackaging = needsRepackaging;
  emit needsRepackagingChanged();
}

void QfCloudProject::setIsOutdated( bool isOutdated )
{
  if ( mIsOutdated == isOutdated )
    return;

  mIsOutdated = isOutdated;
  emit isOutdatedChanged();
}

void QfCloudProject::setIsProjectOutdated( bool isProjectOutdated )
{
  if ( mIsProjectOutdated == isProjectOutdated )
    return;

  mIsProjectOutdated = isProjectOutdated;
  emit isProjectOutdatedChanged();
}

void QfCloudProject::setLastRefreshedAt( const QDateTime &lastRefreshedAt )
{
  if ( mLastRefreshedAt == lastRefreshedAt )
    return;

  mLastRefreshedAt = lastRefreshedAt;
  emit lastRefreshedAtChanged();
}

void QfCloudProject::setCreatedAt( const QDateTime &createdAt )
{
  if ( mCreatedAt == createdAt )
    return;

  mCreatedAt = createdAt;
  emit createdAtChanged();
}

void QfCloudProject::setUpdatedAt( const QDateTime &updatedAt )
{
  if ( mUpdatedAt == updatedAt )
    return;

  mUpdatedAt = updatedAt;
  emit updatedAtChanged();
}

void QfCloudProject::setRemoteSizeBytes( qint64 remoteSizeBytes )
{
  if ( mRemoteSizeBytes == remoteSizeBytes )
    return;

  mRemoteSizeBytes = remoteSizeBytes;
  emit remoteSizeBytesChanged();
}

void QfCloudProject::setDataLastUpdatedAt( const QDateTime &dataLastUpdatedAt )
{
  if ( mDataLastUpdatedAt == dataLastUpdatedAt )
    return;

  mDataLastUpdatedAt = dataLastUpdatedAt;

  if ( mDataLastUpdatedAt.isValid() && mLastLocalDataLastUpdatedAt.isValid() )
  {
    setIsOutdated( mDataLastUpdatedAt > mLastLocalDataLastUpdatedAt );
  }

  emit dataLastUpdatedAtChanged();
}

void QfCloudProject::setRestrictedDataLastUpdatedAt( const QDateTime &restrictedDataLastUpdatedAt )
{
  if ( mRestrictedDataLastUpdatedAt == restrictedDataLastUpdatedAt )
    return;

  mRestrictedDataLastUpdatedAt = restrictedDataLastUpdatedAt;

  if ( mRestrictedDataLastUpdatedAt.isValid() && mLastLocalDataLastUpdatedAt.isValid() )
  {
    setIsProjectOutdated( mRestrictedDataLastUpdatedAt > mLastLocalDataLastUpdatedAt );
  }

  emit restrictedDataLastUpdatedAtChanged();
}

void QfCloudProject::setErrorStatus( ProjectErrorStatus errorStatus )
{
  if ( mErrorStatus == errorStatus )
    return;

  mErrorStatus = errorStatus;
  emit errorStatusChanged();
}

void QfCloudProject::setCheckout( ProjectCheckouts checkout )
{
  if ( mCheckout == checkout )
    return;

  mCheckout = checkout;
  emit checkoutChanged();
}

void QfCloudProject::setStatus( ProjectStatus status )
{
  if ( mStatus == status )
    return;

  mStatus = status;
  emit statusChanged();
}

void QfCloudProject::setModification( ProjectModification modification )
{
  if ( mModification == modification )
    return;

  mModification = modification;
  emit modificationChanged();
}

void QfCloudProject::setLocalPath( const QString &localPath )
{
  if ( mLocalPath == localPath )
    return;

  mLocalPath = localPath;
  emit localPathChanged();
}

void QfCloudProject::setDeltaFileId( const QString &deltaFileId )
{
  if ( mDeltaFileId == deltaFileId )
    return;

  mDeltaFileId = deltaFileId;
  emit deltaFileIdChanged();
}

void QfCloudProject::setDeltaFilePushStatus( DeltaFileStatus deltaFilePushStatus )
{
  if ( mDeltaFilePushStatus == deltaFilePushStatus )
    return;

  mDeltaFilePushStatus = deltaFilePushStatus;
  emit deltaFilePushStatusChanged();
}

void QfCloudProject::setDeltaFilePushError( const QfCloudError &deltaFilePushError )
{
  if ( mDeltaFilePushError == deltaFilePushError )
    return;

  mDeltaFilePushError = deltaFilePushError;
  emit deltaFilePushErrorChanged();
}

void QfCloudProject::setDeltaLayersToDownload( const QStringList &deltaLayersToDownload )
{
  if ( mDeltaLayersToDownload == deltaLayersToDownload )
    return;

  mDeltaLayersToDownload = deltaLayersToDownload;
  emit deltaLayersToDownloadChanged();
}

void QfCloudProject::setIsPackagingActive( bool isPackagingActive )
{
  if ( mIsPackagingActive == isPackagingActive )
    return;

  mIsPackagingActive = isPackagingActive;
  emit isPackagingActiveChanged();
}

void QfCloudProject::setIsPackagingFailed( bool isPackagingFailed )
{
  if ( mIsPackagingFailed == isPackagingFailed )
    return;

  mIsPackagingFailed = isPackagingFailed;
  emit isPackagingFailedChanged();
}

void QfCloudProject::setPackagingStatus( PackagingStatus packagingStatus )
{
  if ( mPackagingStatus == packagingStatus )
    return;

  mPackagingStatus = packagingStatus;
  emit packagingStatusChanged();
}

void QfCloudProject::setPackagingError( const QfCloudError &packagingError )
{
  if ( mPackagingError == packagingError )
    return;

  mPackagingError = packagingError;
  emit packagingErrorChanged();
}

void QfCloudProject::setPackagedLayerErrors( const QStringList &packagedLayerErrors )
{
  if ( mPackagedLayerErrors == packagedLayerErrors )
    return;

  mPackagedLayerErrors = packagedLayerErrors;
  emit packagedLayerErrorsChanged();
}

void QfCloudProject::setForceAutoPush( bool force )
{
  if ( mForceAutoPush == force )
    return;

  mForceAutoPush = force;
  emit forceAutoPushChanged();
}

void QfCloudProject::setAutoPushEnabled( bool enabled )
{
  if ( mAutoPushEnabled == enabled )
    return;

  mAutoPushEnabled = enabled;
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "autoPushEnabled" ), mAutoPushEnabled );
  emit autoPushEnabledChanged();
}

void QfCloudProject::setAutoPushIntervalMins( int minutes )
{
  if ( mAutoPushIntervalMins == minutes )
    return;

  mAutoPushIntervalMins = minutes;
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "autoPushIntervalMins" ), mAutoPushIntervalMins );
  emit autoPushIntervalMinsChanged();
}

void QfCloudProject::setAttachmentsOnDemandEnabled( bool enabled )
{
  if ( mAttachmentsOnDemandEnabled == enabled )
    return;

  mAttachmentsOnDemandEnabled = enabled;
  emit attachmentsOnDemandEnabledChanged();
}

void QfCloudProject::setLastLocalPushDeltas( const QDateTime &lastLocalPushDeltas )
{
  if ( mLastLocalPushDeltas == lastLocalPushDeltas )
    return;

  mLastLocalPushDeltas = lastLocalPushDeltas;
  emit lastLocalPushDeltasChanged();
}

void QfCloudProject::setLastLocalExportedAt( const QDateTime &lastLocalExportedAt )
{
  if ( mLastLocalExportedAt == lastLocalExportedAt )
    return;

  mLastLocalExportedAt = lastLocalExportedAt;
  emit lastLocalExportedAtChanged();
}

void QfCloudProject::setLastLocalExportId( const QString &lastLocalExportId )
{
  if ( mLastLocalExportId == lastLocalExportId )
    return;

  mLastLocalExportId = lastLocalExportId;
  emit lastLocalExportIdChanged();
}

void QfCloudProject::setLastLocalDataLastUpdatedAt( const QDateTime &lastLocalDataLastUpdatedAt )
{
  if ( mLastLocalDataLastUpdatedAt == lastLocalDataLastUpdatedAt )
    return;

  mLastLocalDataLastUpdatedAt = lastLocalDataLastUpdatedAt;

  if ( mDataLastUpdatedAt.isValid() && mLastLocalDataLastUpdatedAt.isValid() )
  {
    setIsOutdated( mDataLastUpdatedAt > mLastLocalDataLastUpdatedAt );
  }

  emit lastLocalDataLastUpdatedAtChanged();
}

void QfCloudProject::setLastLocalRestrictedDataLastUpdatedAt( const QDateTime &lastLocalRestrictedDataLastUpdatedAt )
{
  if ( mLastLocalRestrictedDataLastUpdatedAt == lastLocalRestrictedDataLastUpdatedAt )
    return;

  mLastLocalRestrictedDataLastUpdatedAt = lastLocalRestrictedDataLastUpdatedAt;

  if ( mRestrictedDataLastUpdatedAt.isValid() && mLastLocalRestrictedDataLastUpdatedAt.isValid() )
  {
    setIsOutdated( mRestrictedDataLastUpdatedAt > mLastLocalRestrictedDataLastUpdatedAt );
  }

  emit lastLocalRestrictedDataLastUpdatedAtChanged();
}

void QfCloudProject::setThumbnailPath( const QString &thumbnailPath )
{
  if ( mThumbnailPath == thumbnailPath )
    return;

  mThumbnailPath = thumbnailPath;
  emit thumbnailPathChanged();
}

void QfCloudProject::downloadThumbnail()
{
  QgsLogger::debug( QStringLiteral( "Project %1: thumbnail download initiated." ).arg( mId ) );

  if ( !mCloudConnection )
  {
    return;
  }

  QNetworkRequest request;
  request.setAttribute( QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::RedirectPolicy::NoLessSafeRedirectPolicy );
  mCloudConnection->setAuthenticationDetails( request );

  QfNetworkReply *reply = mCloudConnection->get( request, QStringLiteral( "/api/v1/files/thumbnails/%1/" ).arg( mId ) );
  connect( reply, &QfNetworkReply::finished, reply, [this, reply]() {
    QNetworkReply *rawReply = reply->currentRawReply();

    Q_ASSERT( reply->isFinished() );
    Q_ASSERT( rawReply );

    if ( rawReply->error() == QNetworkReply::NoError )
    {
      QString imageExtension( "PNG" );
      const QString contentType = rawReply->header( QNetworkRequest::ContentTypeHeader ).toString();
      if ( !contentType.isEmpty() )
      {
        if ( contentType.contains( QStringLiteral( "image/png" ) ) )
        {
          imageExtension = QStringLiteral( "PNG" );
        }
        else if ( contentType.contains( QStringLiteral( "image/jpg" ) ) || contentType.contains( QStringLiteral( "image/jpeg" ) ) )
        {
          imageExtension = QStringLiteral( "JPG" );
        }
        else if ( contentType.contains( QStringLiteral( "image/webp" ) ) )
        {
          imageExtension = QStringLiteral( "WEBP" );
        }
      }
      QTemporaryFile file( QString( "%1/XXXXXX.%2" ).arg( QDir::tempPath(), imageExtension ) );
      file.setAutoRemove( false );
      if ( file.open() )
      {
        file.write( rawReply->readAll() );
        file.close();
        setThumbnailPath( file.fileName() );
      }
    };
  } );
}

void QfCloudProject::downloadAttachment( const QString &fileName )
{
  if ( !mAttachmentsFileTransfers.contains( fileName ) )
  {
    mAttachmentsFileTransfers.insert( fileName, FileTransfer( fileName, 0, mId, QfFileUtils::fileEtag( fileName ) ) );

    QfNetworkReply *reply = downloadFile( mId, fileName, true, true );
    QTemporaryFile *file = new QTemporaryFile( reply );
    file->setAutoRemove( false );
    if ( !file->open() )
    {
      emit downloadAttachmentFinished( fileName, QfCloudError( tr( "Failed to open temporary file for `%1`, reason:\n%2" ).arg( fileName ).arg( file->errorString() ) ) );
      mAttachmentsFileTransfers.remove( fileName );
      return;
    }

    mAttachmentsFileTransfers[fileName].tmpFile = file->fileName();
    mAttachmentsFileTransfers[fileName].networkReply = reply;
    downloadAttachmentConnections( fileName );
  }
}

void QfCloudProject::downloadAttachmentConnections( const QString &fileKey )
{
  if ( !mAttachmentsFileTransfers.contains( fileKey ) )
  {
    Q_ASSERT( false );
    return;
  }

  QfNetworkReply *reply = mAttachmentsFileTransfers[fileKey].networkReply;
  if ( !reply )
  {
    Q_ASSERT( false );
    return;
  }

  connect( reply, &QfNetworkReply::downloadProgress, reply, [this, reply, fileKey]( qint64 bytesReceived, qint64 bytesTotal ) {
    QNetworkReply *rawReply = reply->currentRawReply();
    if ( !rawReply )
    {
      return;
    }

    QString errorMessage;
    bool hasError = false;

    QFile file( mAttachmentsFileTransfers[fileKey].tmpFile );
    if ( file.open( QIODevice::WriteOnly | QIODevice::Append ) )
    {
      file.write( rawReply->readAll() );
      if ( file.error() != QFile::NoError )
      {
        hasError = true;
        errorMessage = tr( "File system error. Failed to write attachment to temporary location `%1`." ).arg( mAttachmentsFileTransfers[fileKey].tmpFile );
      }

      file.close();
    }
    else
    {
      hasError = true;
      errorMessage = tr( "File system error. Failed to open attachment for writing on temporary `%1`." ).arg( mAttachmentsFileTransfers[fileKey].tmpFile );
    }

    if ( hasError )
    {
      rawReply->abort();
      emit downloadAttachmentFinished( fileKey, QfCloudError( errorMessage ) );
      mAttachmentsFileTransfers.remove( fileKey );
      return;
    }
  } );

  connect( reply, &QfNetworkReply::finished, reply, [this, reply, fileKey]() {
    QNetworkReply *rawReply = reply->currentRawReply();
    Q_ASSERT( reply->isFinished() );
    Q_ASSERT( rawReply );

    QString errorMessage;

    if ( rawReply->error() != QNetworkReply::NoError )
    {
      errorMessage = tr( "Network error. Failed to download attachment `%1`." ).arg( mAttachmentsFileTransfers[fileKey].fileName );
      rawReply->abort();
      emit downloadAttachmentFinished( fileKey, QfCloudError( errorMessage ) );
      mAttachmentsFileTransfers.remove( fileKey );
      return;
    }

    QFileInfo fileInfo( mAttachmentsFileTransfers[fileKey].fileName );
    QDir dir( QStringLiteral( "%1/%2/%3/%4" ).arg( QfCloudUtils::localCloudDirectory(), mUsername, mAttachmentsFileTransfers[fileKey].projectId, fileInfo.path() ) );

    if ( !dir.exists() && !dir.mkpath( QStringLiteral( "." ) ) )
    {
      errorMessage = QStringLiteral( "Failed to create attachment directory at `%1`" ).arg( dir.path() );
      rawReply->abort();
      emit downloadAttachmentFinished( mAttachmentsFileTransfers[fileKey].fileName, QfCloudError( errorMessage ) );
      mAttachmentsFileTransfers.remove( fileKey );
      return;
    }

    QFile file( mAttachmentsFileTransfers[fileKey].tmpFile );
    const QString destinationFileName( QDir::cleanPath( dir.filePath( fileInfo.fileName() ) ) );

    // if the file already exists, we need to delete it first, as QT does not support overwriting
    // NOTE: it is possible that someone creates the file in the meantime between this and the next if statement
    if ( QFile::exists( destinationFileName ) && !file.remove( destinationFileName ) )
    {
      errorMessage = QStringLiteral( "Failed to remove pre-existing attachment before overwriting stored at `%1`, reason:\n%2" ).arg( destinationFileName ).arg( file.errorString() );
      rawReply->abort();
      emit downloadAttachmentFinished( mAttachmentsFileTransfers[fileKey].fileName, QfCloudError( errorMessage ) );
      mAttachmentsFileTransfers.remove( fileKey );
      return;
    }

    if ( !file.copy( destinationFileName ) )
    {
      errorMessage = QStringLiteral( "Failed to write downloaded attachment stored at `%1`, reason:\n%2" ).arg( destinationFileName ).arg( file.errorString() );
      rawReply->abort();
      emit downloadAttachmentFinished( mAttachmentsFileTransfers[fileKey].fileName, QfCloudError( errorMessage ) );
      mAttachmentsFileTransfers.remove( fileKey );
      return;
    }

    if ( !file.remove() )
    {
      QgsMessageLog::logMessage( QStringLiteral( "Failed to remove temporary attachment `%1`" ).arg( destinationFileName ) );
    }

    emit downloadAttachmentFinished( mAttachmentsFileTransfers[fileKey].fileName );
    mAttachmentsFileTransfers.remove( fileKey );
  } );
}

void QfCloudProject::packageAndDownload()
{
  QgsLogger::debug( QStringLiteral( "Project %1: package and download initiated." ).arg( mId ) );

  if ( !mCloudConnection )
  {
    return;
  }

  if ( mStatus != ProjectStatus::Idle )
  {
    return;
  }

  mDownloadFileTransfers.clear();
  mDownloadFilesFinished = 0;
  mDownloadFilesFailed = 0;
  mDownloadBytesTotal = 0;
  mDownloadBytesReceived = 0;
  mDownloadProgress = 0;
  emit downloadBytesTotalChanged();
  emit downloadBytesReceivedChanged();
  emit downloadProgressChanged();

  setPackagingStatus( PackagingUnstartedStatus );
  setPackagingError( QfCloudError() );
  setPackagedLayerErrors( QStringList() );
  setStatus( ProjectStatus::Downloading );
  setErrorStatus( NoErrorStatus );
  setModification( NoModification );

  auto repackageIfNeededAndThenDownload = [this]() {
    if ( mNeedsRepackaging )
    {
      QgsLogger::debug( QStringLiteral( "Project %1: repackaging triggered." ).arg( mId ) );

      setPackagingStatus( PackagingBusyStatus );
      startJob( JobType::Package );

      QObject *tempProjectJobFinishedParent = new QObject( this ); // we need this to unsubscribe
      connect( this, &QfCloudProject::jobFinished, tempProjectJobFinishedParent, [this, tempProjectJobFinishedParent]( const JobType type, const QfCloudError &error ) {
        if ( type != JobType::Package )
        {
          QMetaEnum me = QMetaEnum::fromType<JobType>();
          QgsLogger::debug( QStringLiteral( "Project %1: unexpected job type, expected %2 but %3 received." ).arg( mId, me.valueToKey( static_cast<int>( JobType::Package ) ), me.valueToKey( static_cast<int>( type ) ) ) );
          Q_ASSERT( 0 );
          return;
        }

        tempProjectJobFinishedParent->deleteLater();

        if ( mPackagingStatus == PackagingAbortStatus )
        {
          // no need to emit why we aborted packaging, whoever sets the packagingStatus is responsible to inform the user
          QgsLogger::debug( QStringLiteral( "Project %1: packaging finished, but project operations are aborted." ).arg( mId ) );
          return;
        }

        if ( mJobs[type].status != JobFinishedStatus )
        {
          QgsLogger::warning( QStringLiteral( "Project %1: packaging has an error: %2" ).arg( mId, error.message() ) );

          mJobs.take( type );

          setPackagingStatus( PackagingErrorStatus );
          setPackagingError( error );

          emit downloadFinished( error );
          return;
        }

        setPackagingStatus( PackagingFinishedStatus );
        setPackagingError( QfCloudError() );

        download();
      } );
    }
    else
    {
      download();
    }
  };

  // Fetch full project data before downloading to get additional details
  // such as the user's teams affiliation.
  {
    QgsLogger::debug( QStringLiteral( "Project %1: refreshing data..." ).arg( mId ) );

    refreshData( ProjectRefreshReason::Package );

    QObject *tempProjectRefreshParent = new QObject( this ); // we need this to unsubscribe
    connect( this, &QfCloudProject::dataRefreshed, tempProjectRefreshParent, [this, tempProjectRefreshParent, repackageIfNeededAndThenDownload]( const ProjectRefreshReason reason, const QfCloudError &error ) {
      if ( reason != ProjectRefreshReason::Package )
      {
        QgsLogger::critical( QStringLiteral( "Project %1: unexpected job type, expected %2 but %3 received." ).arg( mId ).arg( static_cast<int>( ProjectRefreshReason::Package ) ).arg( static_cast<int>( reason ) ) );
        Q_ASSERT( 0 );
        return;
      }

      tempProjectRefreshParent->deleteLater();

      if ( mPackagingStatus == PackagingAbortStatus )
      {
        // no need to emit why we aborted packaging, whoever sets the packagingStatus is responsible to inform the user
        QgsLogger::debug( QStringLiteral( "Project %1: refreshing data finished, but project operations are aborted." ).arg( mId ) );
        return;
      }

      if ( error.hasError() )
      {
        QgsLogger::debug( QStringLiteral( "Project %1: refreshing data finished with an error: %2." ).arg( mId, error.message() ) );
        emit downloadFinished( error );
        return;
      }

      repackageIfNeededAndThenDownload();
    } );
  }

  QObject *tempProjectDownloadFinishedParent = new QObject( this ); // we need this to unsubscribe
  connect( this, &QfCloudProject::downloadFinished, tempProjectDownloadFinishedParent, [this, tempProjectDownloadFinishedParent]( const QfCloudError &error ) {
    tempProjectDownloadFinishedParent->deleteLater();

    if ( mPackagingStatus == PackagingAbortStatus )
    {
      // no need to emit why we aborted packaging, it is callers responsibility to inform the user
      QgsLogger::debug( QStringLiteral( "Project %1: downloading project finished, but project operations are aborted." ).arg( mId ) );
      return;
    }

    const QStringList fileKeys = mDownloadFileTransfers.keys();
    for ( const QString &fileKey : fileKeys )
    {
      if ( mDownloadFileTransfers[fileKey].networkReply )
      {
        if ( !mDownloadFileTransfers[fileKey].networkReply->isFinished() )
        {
          mDownloadFileTransfers[fileKey].networkReply->abort();
        }
        mDownloadFileTransfers[fileKey].networkReply->deleteLater();
      }
    }

    mActiveFilesToDownload.clear();

    if ( error.hasError() )
    {
      setErrorStatus( DownloadErrorStatus );
      QgsMessageLog::logMessage( QStringLiteral( "Downloading project `%1` finished with an error: %2" ).arg( mId ).arg( error.message() ) );
    }
    else
    {
      setErrorStatus( NoErrorStatus );
    }

    setStatus( ProjectStatus::Idle );

    emit downloaded( error );
  } );
}

void QfCloudProject::download()
{
  QVariantMap params;
  params.insert( "skip_metadata", "1" );
  QfNetworkReply *reply = mCloudConnection->get( QStringLiteral( "/api/v1/packages/%1/latest/" ).arg( mId ), params );

  connect( reply, &QfNetworkReply::finished, reply, [this, reply]() {
    reply->deleteLater();

    if ( mPackagingStatus == PackagingAbortStatus )
    {
      // no need to emit why we aborted packaging, it is callers responsibility to inform the user
      QgsLogger::debug( QStringLiteral( "Project %1: adding download file connections, but the project is aborted." ).arg( mId ) );
      return;
    }

    QNetworkReply *rawReply = reply->currentRawReply();

    if ( rawReply->error() != QNetworkReply::NoError )
    {
      const QfCloudError error( rawReply );
      QgsLogger::debug( QStringLiteral( "Project %1: failed to get latest package data. %2" ).arg( mId, error.message() ) );
      emit downloadFinished( error );
      return;
    }

    const QJsonObject payload = QJsonDocument::fromJson( rawReply->readAll() ).object();
    const QString packageId = payload.value( QStringLiteral( "package_id" ) ).toString();
    const QString packagedAt = payload.value( QStringLiteral( "packaged_at" ) ).toString();

    if ( packageId.isNull() || packagedAt.isNull() || !payload.value( QStringLiteral( "files" ) ).isArray() )
    {
      QgsLogger::debug( QStringLiteral( "Project %1: JSON for package does not contain the expected fields: package_id(string), packaged_at(string), files(array), layers(object)" ).arg( mId ) );
      emit downloadFinished( QfCloudError( tr( "Latest package data response error." ) ) );
      return;
    }

    const QJsonArray files = payload.value( QStringLiteral( "files" ) ).toArray();
    const QString projectBaseDirectory = QDir::cleanPath( QFileInfo( QStringLiteral( "%1/%2/%3" ).arg( QfCloudUtils::localCloudDirectory(), mUsername, mId ) ).absoluteFilePath() ) + QStringLiteral( "/" );
    for ( const QJsonValue fileValue : files )
    {
      const QJsonObject fileObject = fileValue.toObject();

      const qint64 fileSize = fileObject.value( QStringLiteral( "size" ) ).toInteger();
      const QString fileName = fileObject.value( QStringLiteral( "name" ) ).toString();
      const QString projectFileName = QStringLiteral( "%1/%2/%3/%4" ).arg( QfCloudUtils::localCloudDirectory(), mUsername, mId, fileName );
      // NOTE the cloud API is giving the false impression that the file keys `md5sum` is having a MD5 or another checksum.
      // This actually is an Object Storage (S3) implementation specific ETag.
      const QString cloudEtag = fileObject.value( QStringLiteral( "md5sum" ) ).toString();
      const QString localEtag = QfFileUtils::fileEtag( projectFileName );

      QFileInfo fileInfo( projectFileName );
      if ( !QString( QDir::cleanPath( fileInfo.absolutePath() ) + QStringLiteral( "/" ) ).startsWith( projectBaseDirectory ) )
      {
        QgsLogger::debug( QStringLiteral( "Project %1: package in \"files\" list does contains a prohibited path due to security reasons" ).arg( mId ) );
        continue;
      }

      if ( fileInfo.suffix().toLower() == QStringLiteral( "qgs" ) || fileInfo.suffix().toLower() == QStringLiteral( "qgz" ) )
      {
        // Clear up all pre-exsting project files to insure the presence of a single, up-to-date project file
        QDirIterator projectDirIterator( QStringLiteral( "%1/%2/%3" ).arg( QfCloudUtils::localCloudDirectory(), mUsername, mId ), { "*.qgs", "*.qgz" }, QDir::Files, QDirIterator::Subdirectories );
        while ( projectDirIterator.hasNext() )
        {
          projectDirIterator.next();
          QFileInfo projectFileInfo = projectDirIterator.fileInfo();
          if ( projectFileInfo.absoluteFilePath() != fileInfo.absoluteFilePath() )
          {
#ifdef Q_OS_WIN
            QFile::setPermissions( projectFileInfo.absoluteFilePath(), QFileDevice::ReadUser | QFileDevice::WriteUser | QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadGroup | QFileDevice::WriteGroup );
#endif
            QFile::remove( projectFileInfo.absoluteFilePath() );
          }
        }
        setLocalPath( QfCloudUtils::localProjectFilePath( mUsername, mId ) );
      }

      if ( !fileObject.value( QStringLiteral( "size" ) ).isDouble() || fileName.isEmpty() || cloudEtag.isEmpty() )
      {
        QgsLogger::debug( QStringLiteral( "Project %1: package in \"files\" list does not contain the expected fields: size(int), name(string), md5sum(string)" ).arg( mId ) );
        emit downloadFinished( QfCloudError( tr( "Latest package data structure error." ) ) );
        return;
      }


      if ( mAttachmentsOnDemandEnabled && fileObject.value( QStringLiteral( "is_attachment" ) ).toBool() )
      {
        if ( !localEtag.isEmpty() && cloudEtag != localEtag )
        {
          // The cloud attachment has changed, remove locally to trigger a new download locally
          QFile::remove( projectFileName );
        }
        continue;
      }

      if ( cloudEtag == localEtag )
      {
        continue;
      }

      prepareDownloadTransfer( mId, fileName, fileSize, cloudEtag );
    }

    emit downloadBytesTotalChanged();

    const QJsonObject layers = payload.value( QStringLiteral( "layers" ) ).toObject();
    QStringList localizedDatasetsFileNames;
    bool hasLayerExportErrror = false;
    for ( const QString &layerKey : layers.keys() )
    {
      QJsonObject layer = layers.value( layerKey ).toObject();
      QString layerName = layer.value( QStringLiteral( "name" ) ).toString();
      QString layerStatus = layer.value( QStringLiteral( "error_code" ) ).toString();

      if ( layerKey.isEmpty() || layerName.isEmpty() || layerStatus.isEmpty() || !layer.value( QStringLiteral( "is_valid" ) ).isBool() )
      {
        QgsLogger::debug( QStringLiteral( "Project %1: JSON structure package in \"layers\" list does not contain the expected fields: name(string), error_code(string), is_valid(bool)" ).arg( mId ) );
      }
      else
      {
        if ( layer.value( QStringLiteral( "is_localized" ) ).toBool() )
        {
          const QString localizedDatasetFileName = layer.value( "filename" ).toString();
          if ( !localizedDatasetFileName.isEmpty() )
          {
            localizedDatasetsFileNames << localizedDatasetFileName;
          }
        }
        else if ( !layer.value( QStringLiteral( "is_valid" ) ).toBool() )
        {
          QString errorSummary = layer.value( QStringLiteral( "error_summary" ) ).toString() + layer.value( QStringLiteral( "provider_error_summary" ) ).toString();

          mPackagedLayerErrors.append( tr( "Project %1: Packaged layer `%2` is not valid. Error code %3, error message: %4" ).arg( mId, layerName, layerStatus, errorSummary ) );
          QgsMessageLog::logMessage( mPackagedLayerErrors.last() );

          hasLayerExportErrror = true;
        }
      }
    }

    if ( hasLayerExportErrror )
    {
      QgsLogger::debug( QStringLiteral( "Project %1: packaged files list request finished with some failed layers:\n%2" ).arg( mId, mPackagedLayerErrors.join( QStringLiteral( "\n" ) ) ) );
      emit packagedLayerErrorsChanged();
    }

    mLastExportId = packageId;
    mLastExportedAt = QDateTime::fromString( packagedAt, Qt::ISODate );

    if ( !localizedDatasetsFileNames.isEmpty() && !mSharedDatasetsProjectId.isEmpty() )
    {
      QfNetworkReply *localizedDatasetsReply = mCloudConnection->get( QStringLiteral( "/api/v1/files/%1/" ).arg( mSharedDatasetsProjectId ) );
      connect( localizedDatasetsReply, &QfNetworkReply::finished, localizedDatasetsReply, [this, localizedDatasetsReply, localizedDatasetsFileNames]() {
        QNetworkReply *localizedDatasetsRawReply = localizedDatasetsReply->currentRawReply();
        localizedDatasetsReply->deleteLater();

        if ( localizedDatasetsRawReply->error() == QNetworkReply::NoError )
        {
          const QJsonArray files = QJsonDocument::fromJson( localizedDatasetsRawReply->readAll() ).array();
          const QString localizedDatasetsBaseDirectory = QDir::cleanPath( QFileInfo( QStringLiteral( "%1/%2/%3" ).arg( QfCloudUtils::localCloudDirectory(), mUsername, mSharedDatasetsProjectId ) ).absoluteFilePath() ) + QStringLiteral( "/" );
          for ( const QJsonValue fileValue : files )
          {
            const QJsonObject fileObject = fileValue.toObject();
            const QString fileName = fileObject.value( QStringLiteral( "name" ) ).toString();
            if ( localizedDatasetsFileNames.contains( fileName ) )
            {
              const qint64 fileSize = fileObject.value( QStringLiteral( "size" ) ).toInteger();
              const QString localizedDatasetFileName = QStringLiteral( "%1/%2/%3/%4" ).arg( QfCloudUtils::localCloudDirectory(), mUsername, mSharedDatasetsProjectId, fileName );
              // NOTE the cloud API is giving the false impression that the file keys `md5sum` is having a MD5 or another checksum.
              // This actually is an Object Storage (S3) implementation specific ETag.
              const QString cloudEtag = fileObject.value( QStringLiteral( "md5sum" ) ).toString();
              const QString localEtag = QfFileUtils::fileEtag( localizedDatasetFileName );

              QFileInfo fileInfo( localizedDatasetFileName );
              if ( !QString( QDir::cleanPath( fileInfo.absoluteFilePath() ) + QStringLiteral( "/" ) ).startsWith( localizedDatasetsBaseDirectory ) )
              {
                QgsLogger::debug( QStringLiteral( "Project %1: package in \"files\" list does contains a prohibited path due to security reasons" ).arg( mSharedDatasetsProjectId ) );
                continue;
              }

              if (
                !fileObject.value( QStringLiteral( "size" ) ).isDouble()
                || fileName.isEmpty()
                || cloudEtag.isEmpty() )
              {
                QgsLogger::debug( QStringLiteral( "Project %1: package in \"files\" list does not contain the expected fields: size(int), name(string), md5sum(string)" ).arg( mSharedDatasetsProjectId ) );
                emit downloadFinished( QfCloudError( tr( "Latest package data structure error." ) ) );
                return;
              }

              if ( cloudEtag == localEtag )
              {
                continue;
              }

              prepareDownloadTransfer( mSharedDatasetsProjectId, fileName, fileSize, cloudEtag );
            }
          }
          emit downloadBytesTotalChanged();

          QgsLogger::debug( QStringLiteral( "Project %1: packaged files to download - %2 files, namely: %3" ).arg( mId ).arg( mDownloadFileTransfers.count() ).arg( mDownloadFileTransfers.keys().join( ", " ) ) );
        }
        else if ( localizedDatasetsRawReply->error() == QNetworkReply::ContentAccessDenied )
        {
          QgsLogger::debug( QStringLiteral( "Project %1: access denied to shared datasets" ).arg( mId ) );
        }
        else
        {
          const QfCloudError error( localizedDatasetsRawReply );
          QgsLogger::debug( QStringLiteral( "Project %1: failed to get latest shared datasets data. %2" ).arg( mId, error.message() ) );
          emit downloadFinished( error );
          return;
        }

        updateActiveFilesToDownload();
        if ( !mActiveFilesToDownload.isEmpty() )
        {
          downloadFiles();
        }
        else
        {
          downloadFilesCompleted( true );
        }
      } );
    }
    else
    {
      QgsLogger::debug( QStringLiteral( "Project %1: packaged files to download - %2 files, namely: %3" ).arg( mId ).arg( mDownloadFileTransfers.count() ).arg( mDownloadFileTransfers.keys().join( ", " ) ) );

      updateActiveFilesToDownload();
      if ( !mActiveFilesToDownload.isEmpty() )
      {
        downloadFiles();
      }
      else
      {
        downloadFilesCompleted( true );
      }
    }
  } );
}

void QfCloudProject::prepareDownloadTransfer( const QString &projectId, const QString &fileName, qint64 fileSize, const QString &cloudEtag )
{
  const QString fileKey = QStringLiteral( "%1/%2" ).arg( projectId, fileName );
  const QString projectDir = QStringLiteral( "%1/%2/%3" ).arg( QfCloudUtils::localCloudDirectory(), mUsername, projectId );

  FileTransfer transfer( fileName, fileSize, projectId, cloudEtag );
  transfer.partialFilePath = QDir( projectDir ).filePath( QStringLiteral( "%1.%2.part" ).arg( fileName, cloudEtag ) );

  mDownloadFileTransfers.insert( fileKey, transfer );

  // Remove old .part files with different etag
  QDir dir( projectDir );
  QStringList partFiles = dir.entryList( QStringList() << QStringLiteral( "%1.*.part" ).arg( fileName ), QDir::Files );
  for ( const QString &partFile : partFiles )
  {
    if ( partFile.startsWith( fileName + "." ) && !partFile.endsWith( QStringLiteral( "%1.part" ).arg( cloudEtag ) ) )
    {
      QgsLogger::debug( QStringLiteral( "Deleting outdated partial file: %1" ).arg( partFile ) );
      QFile::remove( dir.filePath( partFile ) );
    }
  }
  mDownloadBytesTotal += std::max( fileSize, static_cast<qint64>( 0 ) );
}

void QfCloudProject::updateActiveFilesToDownload()
{
  if ( !mCloudConnection )
  {
    return;
  }

  const QStringList fileKeys = mDownloadFileTransfers.keys();

  if ( fileKeys.isEmpty() )
  {
    mActiveFilesToDownload.clear();
    return;
  }

  for ( const QString &fileKey : fileKeys )
  {
    if ( mDownloadFileTransfers[fileKey].networkReply )
    {
      if ( mDownloadFileTransfers[fileKey].networkReply->isFinished() )
      {
        if ( mActiveFilesToDownload.removeOne( fileKey ) )
        {
          // QgsLogger::debug( QStringLiteral( "Project %1, file `%2`: removed from the list of active download files" ).arg( projectId, fileName ) );
        }
        continue;
      }
      else
      {
        // the request is still active
        continue;
      }
    }

    if ( mActiveFilesToDownload.size() >= MAX_PARALLEL_REQUESTS )
    {
      return;
    }

    // QgsLogger::debug( QStringLiteral( "Project %1, file `%2`: appended to the active download files list" ).arg( projectId, fileName ) );

    mActiveFilesToDownload.append( fileKey );
  }

  if ( mActiveFilesToDownload.count() > 0 )
  {
    QgsLogger::debug( QStringLiteral( "Project %1: active download files list contains %2 files, namely: %3" ).arg( mId ).arg( mActiveFilesToDownload.count() ).arg( mActiveFilesToDownload.join( ", " ) ) );
  }
  else
  {
    QgsLogger::debug( QStringLiteral( "Project %1: active download files list is empty" ).arg( mId ) );
  }
}

void QfCloudProject::downloadFiles()
{
  // calling updateActiveProjectFilesToDownload() before calling this function is mandatory

  if ( !mCloudConnection )
  {
    return;
  }

  // Don't call download project files, if there are no project files
  if ( mActiveFilesToDownload.isEmpty() )
  {
    setStatus( ProjectStatus::Idle );
    mDownloadProgress = 1;

    emit downloadProgressChanged();

    return;
  }

  QgsLogger::debug( QStringLiteral( "Project %1: active download files list before actual download: %2" ).arg( mId, mActiveFilesToDownload.join( ", " ) ) );

  for ( const QString &fileKey : std::as_const( mActiveFilesToDownload ) )
  {
    if ( mDownloadFileTransfers[fileKey].networkReply )
    {
      // Download is already in progress
      continue;
    }

    FileTransfer &fileTransfer = mDownloadFileTransfers[fileKey];

    QfNetworkReply *reply = downloadFile( fileTransfer.projectId, fileTransfer.fileName, fileTransfer.projectId == mId );

    const QDir partialDir = QFileInfo( fileTransfer.partialFilePath ).dir();
    if ( !partialDir.exists() )
      partialDir.mkpath( "." );

    if ( reply )
    {
      fileTransfer.networkReply = reply;
      downloadFileConnections( fileKey );
    }
  }
}

void QfCloudProject::downloadFileConnections( const QString &fileKey )
{
  if ( !mDownloadFileTransfers.contains( fileKey ) )
  {
    Q_ASSERT( false );
    return;
  }

  QfNetworkReply *reply = mDownloadFileTransfers[fileKey].networkReply;
  if ( !reply )
  {
    Q_ASSERT( false );
    return;
  }

  const QStringList fileKeys = mDownloadFileTransfers.keys();

  QgsLogger::debug( QStringLiteral( "Project %1, file `%2`: requested." ).arg( mDownloadFileTransfers[fileKey].projectId, mDownloadFileTransfers[fileKey].fileName ) );

  connect( reply, &QfNetworkReply::redirected, reply, [this, reply, fileKey]( const QUrl &url ) {
    QUrl oldUrl = mDownloadFileTransfers[fileKey].lastRedirectUrl;

    mDownloadFileTransfers[fileKey].redirectsCount++;
    mDownloadFileTransfers[fileKey].lastRedirectUrl = url;

    if ( mDownloadFileTransfers[fileKey].redirectsCount >= MAX_REDIRECTS_ALLOWED )
    {
      QgsLogger::debug( QStringLiteral( "Project %1, file `%2`: too many redirects, last two urls are `%3` and `%4`" ).arg( mId, fileKey, oldUrl.toString(), url.toString() ) );
      reply->abort();
      return;
    }

    if ( oldUrl == url )
    {
      QgsLogger::debug( QStringLiteral( "Project %1, file `%2`: has redirects to the same URL `%3`" ).arg( mId, fileKey, url.toString() ) );
      reply->abort();
      return;
    }

    QgsLogger::debug( QStringLiteral( "Package %1, file `%2`: redirected to `%3`" ).arg( mId, fileKey, url.toString() ) );

    QNetworkRequest request;
    mDownloadFileTransfers[fileKey].networkReply = mCloudConnection->get( request, url );
    mDownloadFileTransfers[fileKey].networkReply->setParent( reply );

    // we need to somehow finish the request, otherwise it will remain unfinished for the QfCloudConnection
    reply->abort();

    downloadFileConnections( fileKey );
  } );

  connect( reply, &QfNetworkReply::downloadProgress, reply, [this, reply, fileKey]( qint64 bytesReceived, qint64 bytesTotal ) {
    QNetworkReply *rawReply = reply->currentRawReply();
    if ( !rawReply )
    {
      return;
    }

    const QString partialFileName = mDownloadFileTransfers[fileKey].partialFilePath;
    QFile file( partialFileName );
    QString errorMessageDetail;
    QString errorMessage;
    bool hasError = false;

    if ( file.open( QIODevice::WriteOnly | QIODevice::Append ) )
    {
      file.write( rawReply->readAll() );

      if ( file.error() != QFile::NoError )
      {
        hasError = true;
        errorMessageDetail = file.errorString();
        errorMessage = tr( "File system error. Failed to write to partial file `%1`." ).arg( partialFileName );
      }

      file.close();
    }
    else
    {
      hasError = true;
      errorMessageDetail = file.errorString();
      errorMessage = tr( "File system error. Failed to open partial file `%1`." ).arg( partialFileName );
    }

    // check if the code above failed with error
    if ( hasError )
    {
      logFailedDownload( fileKey, errorMessage, errorMessageDetail );
      rawReply->abort();
      return;
    }

    Q_UNUSED( bytesTotal )

    mDownloadBytesReceived -= mDownloadFileTransfers[fileKey].bytesTransferred;
    mDownloadBytesReceived += bytesReceived;
    mDownloadFileTransfers[fileKey].bytesTransferred = bytesReceived;

    mDownloadProgress = std::clamp( ( static_cast<double>( mDownloadBytesReceived ) / std::max( mDownloadBytesTotal, static_cast<qint64>( 1 ) ) ), 0., 1. );

    emit downloadBytesReceivedChanged();
    emit downloadProgressChanged();
  } );

  connect( reply, &QfNetworkReply::finished, reply, [this, reply, fileKey, fileKeys]() {
    if ( mPackagingStatus == PackagingAbortStatus )
    {
      return;
    }

    QNetworkReply *rawReply = reply->currentRawReply();

    Q_ASSERT( reply->isFinished() );
    Q_ASSERT( rawReply );

    // this is most probably the redirected request, nothing to do with this reply anymore, just ignore it
    if ( mDownloadFileTransfers[fileKey].networkReply != reply )
    {
      return;
    }

    mDownloadFilesFinished++;

    bool hasError = false;
    QString errorMessageDetail;
    QString errorMessage;

    if ( rawReply->error() != QNetworkReply::NoError )
    {
      const int httpStatus = rawReply->attribute( QNetworkRequest::HttpStatusCodeAttribute ).toInt();
      if ( httpStatus == 416 && mDownloadFileTransfers[fileKey].retryCount < 3 )
      {
        mDownloadFileTransfers[fileKey].resumableDownload = false;
        mDownloadFileTransfers[fileKey].retryCount++;

        QfNetworkReply *newReply = downloadFile(
          mDownloadFileTransfers[fileKey].projectId,
          mDownloadFileTransfers[fileKey].fileName,
          true,
          true );

        if ( newReply )
        {
          mDownloadFileTransfers[fileKey].networkReply = newReply;
          newReply->setParent( reply );
          downloadFileConnections( fileKey );
        }

        reply->abort();
        return;
      }

      hasError = true;
      const QfCloudError error( rawReply );
      errorMessageDetail = error.message();
      errorMessage = tr( "Network error. Failed to download file `%1`." ).arg( fileKey );
    }

    if ( !hasError )
    {
      const QByteArray remainingData = rawReply->readAll();
      if ( !remainingData.isEmpty() )
      {
        const QString partialFileName = mDownloadFileTransfers[fileKey].partialFilePath;
        QFile file( partialFileName );
        const bool isWritten = file.open( QIODevice::WriteOnly | QIODevice::Append ) && file.write( remainingData ) == remainingData.size();
        if ( !isWritten )
        {
          hasError = true;
          errorMessageDetail = file.errorString();
          errorMessage = tr( "File system error. Failed to write to partial file `%1`." ).arg( partialFileName );
        }
      }
    }

    if ( !hasError )
    {
      mDownloadBytesReceived -= mDownloadFileTransfers[fileKey].bytesTransferred;
      mDownloadBytesReceived += mDownloadFileTransfers[fileKey].bytesTotal;
      mDownloadProgress = std::clamp( ( static_cast<double>( mDownloadBytesReceived ) / std::max( mDownloadBytesTotal, static_cast<qint64>( 1 ) ) ), 0., 1. );

      emit downloadBytesReceivedChanged();
      emit downloadProgressChanged();
    }

    // check if the code above failed with error
    if ( hasError )
    {
      logFailedDownload( fileKey, errorMessage, errorMessageDetail );
      rawReply->abort();
      return;
    }

    QgsLogger::debug( QStringLiteral( "Package %1, file `%2`: downloaded" ).arg( mId, fileKey ) );

    updateActiveFilesToDownload();

    if ( mDownloadFilesFinished == fileKeys.count() )
    {
      downloadFilesCompleted();
    }
    else
    {
      downloadFiles();
    }
  } );
}

void QfCloudProject::downloadFilesCompleted( bool emptyDownload )
{
  QgsLogger::debug( QStringLiteral( "Project %1: All files downloaded." ).arg( mId ) );
  Q_ASSERT( mActiveFilesToDownload.size() == 0 );

  if ( !mDeltaFileWrapper )
  {
    setupDeltaFileWrapper();
  }

  if ( !emptyDownload )
  {
    const QDir projectPath( QStringLiteral( "%1/%2/%3" ).arg( QfCloudUtils::localCloudDirectory(), mUsername, mId ) );
    const bool currentProjectReloadNeeded = QgsProject::instance()->homePath().startsWith( projectPath.absolutePath() );
    QStringList gpkgFileNames;
    if ( currentProjectReloadNeeded )
    {
      // we need to close the project to safely flush the gpkg files and avoid file lock on Windows
      QDirIterator it( projectPath.absolutePath(), { QStringLiteral( "*.gpkg" ), QStringLiteral( "*.sqlite" ) }, QDir::Filter::Files, QDirIterator::Subdirectories );
      while ( it.hasNext() )
      {
        gpkgFileNames << it.nextFileInfo().absoluteFilePath();
      }

      QgsProject::instance()->clear();
      if ( mGpkgFlusher )
      {
        for ( const QString &fileName : gpkgFileNames )
        {
          mGpkgFlusher->stop( fileName );
        }
      }
    }

    // move the files from their temporary location to their permanent one
    if ( !moveDownloadedFilesToPermanentStorage() )
    {
      emit downloadFinished( QfCloudError( tr( "Failed to copy some of the downloaded files on your device. Check your device storage." ) ) );
      return;
    }

    if ( currentProjectReloadNeeded )
    {
      // Clear up Geopackage's shm and wal files
      for ( const QString &fileName : gpkgFileNames )
      {
        QFile shmFile( QStringLiteral( "%1-shm" ).arg( fileName ) );
        if ( shmFile.exists() )
        {
          if ( !shmFile.remove() )
          {
            QgsMessageLog::logMessage( QStringLiteral( "Failed to remove -shm file '%1' " ).arg( shmFile.fileName() ) );
          }
        }

        QFile walFile( QStringLiteral( "%1-wal" ).arg( fileName ) );
        if ( walFile.exists() )
        {
          if ( !walFile.remove() )
          {
            QgsMessageLog::logMessage( QStringLiteral( "Failed to remove -wal file '%1' " ).arg( walFile.fileName() ) );
          }
        }
      }

      QfAppInterface::instance()->loadFile( QfCloudUtils::localProjectFilePath( mUsername, mId ), mName );
    }
  }

  setStatus( ProjectStatus::Idle );
  setErrorStatus( NoErrorStatus );
  setCheckout( ProjectCheckout::LocalAndRemoteCheckout );
  setLocalPath( QfCloudUtils::localProjectFilePath( mUsername, mId ) );
  setLastLocalExportedAt( QDateTime::currentDateTimeUtc() );
  setLastLocalExportId( QUuid::createUuid().toString( QUuid::WithoutBraces ) );
  setLastLocalDataLastUpdatedAt( mDataLastUpdatedAt );
  setLastLocalRestrictedDataLastUpdatedAt( mRestrictedDataLastUpdatedAt );
  setIsOutdated( false );
  setIsProjectOutdated( false );

  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "lastExportedAt" ), mLastExportedAt.toString( Qt::ISODate ) );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "lastExportId" ), mLastExportId );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "lastLocalExportedAt" ), mLastLocalExportedAt.toString( Qt::ISODate ) );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "lastLocalExportId" ), mLastLocalExportId );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "lastLocalDataLastUpdatedAt" ), mLastLocalDataLastUpdatedAt );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "lastLocalRestrictedDataLastUpdatedAt" ), mLastLocalRestrictedDataLastUpdatedAt );

  saveSettings();

  emit downloadFinished();
}

QfNetworkReply *QfCloudProject::downloadFile( const QString &projectId, const QString &fileName, bool fromLatestPackage, bool autoRedirect )
{
  QNetworkRequest request;
  if ( autoRedirect )
  {
    request.setAttribute( QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::RedirectPolicy::NoLessSafeRedirectPolicy );
  }
  else
  {
    request.setAttribute( QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::RedirectPolicy::UserVerifiedRedirectPolicy );
  }

  // Never rely on cache to insure latest package files are properly downloaded
  request.setAttribute( QNetworkRequest::CacheLoadControlAttribute, QNetworkRequest::AlwaysNetwork );

  mCloudConnection->setAuthenticationDetails( request );

  const QString fileKey = QStringLiteral( "%1/%2" ).arg( projectId, fileName );
  const FileTransfer &fileTransfer = mDownloadFileTransfers[fileKey];
  QFile partialFile( fileTransfer.partialFilePath );

  if ( partialFile.exists() )
  {
    qint64 partialSize = partialFile.size();
    if ( !fileTransfer.resumableDownload || partialSize < QFIELDCLOUD_MINIMUM_RANGE_HEADER_LENGTH || partialSize > fileTransfer.bytesTotal || ( partialSize == fileTransfer.bytesTotal && fileTransfer.etag != QfFileUtils::fileEtag( fileTransfer.partialFilePath ) ) )
    {
      // Invalid or dirty file; delete and re-download
      partialFile.remove();
    }
    else if ( partialSize < fileTransfer.bytesTotal )
    {
      // Partial file found; resume download using Range header
      request.setRawHeader( "Range", "bytes=" + QByteArray::number( partialSize ) + "-" );
      mDownloadBytesReceived += partialSize;
    }
    else if ( partialSize == fileTransfer.bytesTotal )
    {
      // File already fully downloaded and valid; skip download
      mDownloadBytesReceived += partialSize;
      mDownloadFilesFinished++;
      mActiveFilesToDownload.removeOne( fileKey );

      if ( mActiveFilesToDownload.size() == 0 )
      {
        downloadFilesCompleted();
      }
      return nullptr;
    }
  }

  const QString urlPath = fromLatestPackage ? QStringLiteral( "/api/v1/packages/%1/latest/files/%2/" ).arg( projectId, fileName ) : QStringLiteral( "/api/v1/files/%1/%2/" ).arg( projectId, fileName );
  return mCloudConnection->get( request, urlPath );
}

bool QfCloudProject::moveDownloadedFilesToPermanentStorage()
{
  bool hasError = false;
  const QStringList fileKeys = mDownloadFileTransfers.keys();
  for ( const QString &fileKey : fileKeys )
  {
    const FileTransfer &fileTransfer = mDownloadFileTransfers[fileKey];
    const QFileInfo origInfo( fileTransfer.fileName );

    const QDir targetDir( QStringLiteral( "%1/%2/%3/%4" ).arg( QfCloudUtils::localCloudDirectory(), mUsername, fileTransfer.projectId, origInfo.path() ) );

    if ( !targetDir.exists() && !targetDir.mkpath( "." ) )
    {
      hasError = true;
      QgsMessageLog::logMessage( QStringLiteral( "Failed to create directory `%1`" ).arg( targetDir.absolutePath() ) );
      continue;
    }

    const QString finalFilePath = targetDir.filePath( origInfo.fileName() );

    // If the file already exists, we need to delete it first, as QT does not support overwriting
    // NOTE: it is possible that someone creates the file in the meantime between this and the next if statement
    if ( QFile::exists( finalFilePath ) )
    {
      // Insure correct permissions prior to removing the file
#ifdef Q_OS_WIN
      QFile::setPermissions( finalFilePath, QFileDevice::ReadUser | QFileDevice::WriteUser | QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ReadGroup | QFileDevice::WriteGroup );
#endif
      if ( !QFile::remove( finalFilePath ) )
      {
        hasError = true;
        QgsMessageLog::logMessage( QStringLiteral( "Failed to remove existing file `%1`" ).arg( finalFilePath ) );
        continue;
      }
    }

    // Rename the .part file to the final file name
    if ( !QFile::rename( fileTransfer.partialFilePath, finalFilePath ) )
    {
      hasError = true;
      QgsMessageLog::logMessage( QStringLiteral( "Failed to rename `%1` to `%2`." ).arg( fileTransfer.partialFilePath, finalFilePath ) );
    }
    else
    {
      QgsLogger::debug( QStringLiteral( "Moved downloaded file `%1` to `%2`" ).arg( fileTransfer.partialFilePath, finalFilePath ) );
    }

    // Insure correct permissions are allowing for user access
    QFile::setPermissions( finalFilePath, QFileDevice::ReadUser | QFileDevice::WriteUser | QFileDevice::ReadOwner | QFileDevice::WriteOwner );
  }

  return !hasError;
}

void QfCloudProject::logFailedDownload( const QString &fileKey, const QString &errorMessage, const QString &errorMessageDetail )
{
  mDownloadFilesFailed++;

  QgsLogger::debug( QStringLiteral( "Project %1, file `%2`: %3 %4" ).arg( mId, fileKey, errorMessage, errorMessageDetail ) );

  // translate the user messages
  const QString baseMessage = tr( "Project `%1`, file `%2`: %3" ).arg( mName, fileKey, errorMessage );
  const QString trimmedMessage = baseMessage + QStringLiteral( " " ) + tr( "System message: " )
                                 + ( ( errorMessageDetail.size() > 100 )
                                       ? ( errorMessageDetail.left( 100 ) + tr( " (see more in the QField error log)…" ) )
                                       : errorMessageDetail );

  QgsMessageLog::logMessage( QStringLiteral( "%1\n%2" ).arg( baseMessage, errorMessageDetail ) );

  emit downloadFinished( QfCloudError( trimmedMessage ) );
}

void QfCloudProject::push( bool shouldDownloadUpdates )
{
  if ( mStatus != ProjectStatus::Idle )
  {
    return;
  }

  if ( shouldDownloadUpdates && mDeltaFileWrapper->count() == 0 )
  {
    setStatus( ProjectStatus::Idle );
    packageAndDownload();
    return;
  }

  if ( !( mModification & LocalModification ) )
  {
    return;
  }

  if ( !mDeltaFileWrapper->toFile() )
  {
    return;
  }

  if ( mDeltaFileWrapper->hasError() )
  {
    QgsMessageLog::logMessage( QStringLiteral( "The delta file has an error: %1" ).arg( mDeltaFileWrapper->errorString() ) );
    return;
  }

  mDeltaFileWrapper->setIsPushing( true );

  setStatus( ProjectStatus::Pushing );
  setDeltaFileId( mDeltaFileWrapper->id() );
  setDeltaFilePushStatus( DeltaLocalStatus );
  setDeltaFilePushError( QfCloudError() );
  mPushDeltaProgress = 0.0;

  emit pushDeltaProgressChanged();

  refreshModification();

  // //////////
  // prepare attachment files to be uploaded
  // //////////

  const QFileInfo projectInfo( QfCloudUtils::localProjectFilePath( mUsername, mId ) );
  const QDir projectDir( projectInfo.absolutePath() );
  const QStringList attachmentFileNames = mDeltaFileWrapper->attachmentFileNames().keys();

  for ( const QString &fileName : attachmentFileNames )
  {
    if ( fileName.isEmpty() )
      continue;

    QString absoluteFilePath = fileName;
    QFileInfo fileInfo( fileName );
    if ( fileInfo.isRelative() )
    {
      absoluteFilePath = projectDir.absoluteFilePath( fileName );
      fileInfo = QFileInfo( absoluteFilePath );
    }

    if ( !fileInfo.exists() || !fileInfo.isFile() )
    {
      QgsMessageLog::logMessage( QStringLiteral( "Attachment file '%1' does not exist" ).arg( absoluteFilePath ) );
      continue;
    }

    // ? should we also check the checksums of the files being uploaded? they are available at deltaFile->attachmentFileNames()->values()
    QfCloudUtils::addPendingAttachments( mUsername, mId, { absoluteFilePath } );
  }

  QString deltaFileToUpload = mDeltaFileWrapper->toFileForPush();

  if ( deltaFileToUpload.isEmpty() )
  {
    mDeltaFileWrapper->setIsPushing( false );
    setStatus( ProjectStatus::Idle );
    return;
  }

  // //////////
  // 1) upload the deltas
  // //////////
  QfNetworkReply *deltasCloudReply = mCloudConnection->post( QStringLiteral( "/api/v1/deltas/%1/" ).arg( mId ), QVariantMap(), QStringList( { deltaFileToUpload } ) );

  Q_ASSERT( deltasCloudReply );

  connect( deltasCloudReply, &QfNetworkReply::uploadProgress, this, [this]( qint64 bytesSent, qint64 bytesTotal ) {
    mPushDeltaProgress = std::clamp( ( static_cast<double>( bytesSent ) / bytesTotal ), 0., 1. );
    emit pushDeltaProgressChanged();
  } );

  connect( deltasCloudReply, &QfNetworkReply::finished, this, [this, deltasCloudReply]() {
    QNetworkReply *deltasReply = deltasCloudReply->currentRawReply();
    deltasCloudReply->deleteLater();

    Q_ASSERT( deltasCloudReply->isFinished() );
    Q_ASSERT( deltasReply );

    // if there is an error, cannot continue sync
    if ( deltasReply->error() != QNetworkReply::NoError )
    {
      setDeltaFilePushError( QfCloudConnection::error( deltasReply ) );
      // TODO check why exactly we failed
      // maybe the project does not exist, then create it?
      QgsMessageLog::logMessage( QStringLiteral( "Failed to upload delta file, reason:\n%1\n%2" ).arg( deltasReply->errorString(), mDeltaFilePushError.message() ) );

      mDeltaFileWrapper->setIsPushing( false );

      cancelPush();
      return;
    }

    mPushDeltaProgress = 1.0;
    setDeltaFilePushStatus( DeltaPendingStatus );
    setDeltaLayersToDownload( mDeltaFileWrapper->deltaLayerIds() );

    emit pushDeltaProgressChanged();

    emit networkDeltaPushed();
  } );


  // //////////
  // 2) delta successfully uploaded
  // //////////
  QObject *networkDeltaPushedParent = new QObject( this ); // we need this to unsubscribe
  connect( this, &QfCloudProject::networkDeltaPushed, networkDeltaPushedParent, [this, networkDeltaPushedParent, shouldDownloadUpdates]() {
    delete networkDeltaPushedParent;

    if ( shouldDownloadUpdates )
    {
      getDeltaStatus();
    }
    else
    {
      mModification ^= LocalModification;
      emit modificationChanged();

      setStatus( ProjectStatus::Idle );
      setLastLocalPushDeltas( QDateTime::currentDateTimeUtc() );

      if ( !isOutdated() )
      {
        // If we are not in an outdated state, avoid falling into outdated state due to our own data change
        setLastLocalDataLastUpdatedAt( QDateTime::currentDateTimeUtc().addSecs( 60 * 2 ) );
        QfCloudUtils::setProjectSetting( mId, QStringLiteral( "lastLocalDataLastUpdatedAt" ), mLastLocalDataLastUpdatedAt );
      }

      QfCloudUtils::setProjectSetting( mId, QStringLiteral( "lastLocalPushDeltas" ), mLastLocalPushDeltas.toString( Qt::ISODate ) );

      mDeltaFileWrapper->reset();
      mDeltaFileWrapper->resetId();
      mDeltaFileWrapper->setIsPushing( false );

      if ( !mDeltaFileWrapper->toFile() )
      {
        QgsMessageLog::logMessage( QStringLiteral( "Failed to reset delta file after delta push. %1" ).arg( mDeltaFileWrapper->errorString() ) );
      }

      emit pushFinished( false );

      refreshData( ProjectRefreshReason::DeltaPushed );
    }
  } );

  // //////////
  // 3) new delta status received. Never give up to get a successful status.
  // //////////
  QObject *networkDeltaStatusCheckedParent = new QObject( this ); // we need this to unsubscribe
  connect( this, &QfCloudProject::networkDeltaStatusChecked, networkDeltaStatusCheckedParent, [this, networkDeltaStatusCheckedParent, shouldDownloadUpdates]() {
    switch ( mDeltaFilePushStatus )
    {
      case DeltaLocalStatus:
        // delta file should be already sent!!!
        Q_ASSERT( 0 );
        [[fallthrough]];

      case DeltaPendingStatus:
      case DeltaBusyStatus:
        // infinite retry, there should be one day, when we can get the status!
        QTimer::singleShot( sDelayBeforeStatusRetry, [this]() { getDeltaStatus(); } );
        break;

      case DeltaErrorStatus:
        delete networkDeltaStatusCheckedParent;
        mDeltaFileWrapper->resetId();
        mDeltaFileWrapper->setIsPushing( false );

        if ( !mDeltaFileWrapper->toFile() )
        {
          QgsMessageLog::logMessage( QStringLiteral( "Failed update committed delta file." ) );
        }

        cancelPush();
        return;

      case DeltaConflictStatus:
      case DeltaNotAppliedStatus:
      case DeltaAppliedStatus:
        delete networkDeltaStatusCheckedParent;

        mDeltaFileWrapper->reset();
        mDeltaFileWrapper->resetId();
        mDeltaFileWrapper->setIsPushing( false );

        if ( !mDeltaFileWrapper->toFile() )
        {
          QgsMessageLog::logMessage( QStringLiteral( "Failed to reset delta file. %1" ).arg( mDeltaFileWrapper->errorString() ) );
        }

        mModification ^= LocalModification;
        mModification |= RemoteModification;
        emit modificationChanged();
        setStatus( ProjectStatus::Idle );
        setLastLocalPushDeltas( QDateTime::currentDateTimeUtc() );

        QfCloudUtils::setProjectSetting( mId, QStringLiteral( "lastLocalPushDeltas" ), mLastLocalPushDeltas.toString( Qt::ISODate ) );

        // download the updated files, so the files are for sure the same on the client and on the server
        if ( shouldDownloadUpdates )
        {
          emit pushFinished( true, QfCloudError() );
          packageAndDownload();
        }
        else
        {
          emit statusChanged();
          emit pushFinished( false, QfCloudError() );

          refreshData( ProjectRefreshReason::DeltaPushed );
        }
    }
  } );
}

void QfCloudProject::cancelPush()
{
  setStatus( ProjectStatus::Idle );
  setErrorStatus( PushErrorStatus );

  emit pushFinished( false, mDeltaFilePushError );

  return;
}


void QfCloudProject::startJob( JobType type )
{
  mJobs[type] = Job( QString(), mId, type );

  QString jobTypeName = getJobTypeAsString( type );
  QgsLogger::debug( QStringLiteral( "Project %1: creating a new `%2` job..." ).arg( mId, jobTypeName ) );
  QfNetworkReply *reply = mCloudConnection->post( QStringLiteral( "/api/v1/jobs/" ),
                                                  QVariantMap(
                                                    {
                                                      { "project_id", mId },
                                                      { "type", jobTypeName },
                                                    } ) );

  connect( reply, &QfNetworkReply::finished, reply, [this, reply, type]() {
    reply->deleteLater();

    if ( mPackagingStatus == PackagingAbortStatus )
    {
      // no need to emit why we aborted packaging, it is callers responsibility to inform the user
      QgsLogger::debug( QStringLiteral( "Project %1: job creation finished, but project operations are aborted." ).arg( mId ) );
      return;
    }

    QNetworkReply *rawReply = reply->currentRawReply();

    if ( rawReply->error() != QNetworkReply::NoError )
    {
      const QfCloudError error( rawReply );
      QgsLogger::debug( QStringLiteral( "Project %1: job creation failed with an error: %2" ).arg( mId, error.message() ) );
      emit jobFinished( type, error );
      return;
    }

    const QJsonObject payload = QJsonDocument::fromJson( rawReply->readAll() ).object();
    const QString jobId = payload.value( QStringLiteral( "id" ) ).toString();

    if ( jobId.isEmpty() )
    {
      QgsLogger::debug( QStringLiteral( "Project %1: job creation finished, but missing id key from the response payload" ).arg( mId ) );
      emit jobFinished( type, QfCloudError( tr( "Job creation finished, but the server response is missing required fields: id(string)" ).arg( jobId ) ) );
      return;
    }

    QgsLogger::debug( QStringLiteral( "Project %1: created job with id `%2`" ).arg( mId ).arg( jobId ) );

    mJobs[type].id = jobId;

    getJobStatus( type );
  } );
}

void QfCloudProject::getDeltaStatus()
{
  setDeltaFilePushError( QfCloudError() );

  QfNetworkReply *deltaStatusReply = mCloudConnection->get( QStringLiteral( "/api/v1/deltas/%1/%2/" ).arg( mId, mDeltaFileId ) );
  connect( deltaStatusReply, &QfNetworkReply::finished, this, [this, deltaStatusReply]() {
    QNetworkReply *rawReply = deltaStatusReply->currentRawReply();
    deltaStatusReply->deleteLater();

    Q_ASSERT( deltaStatusReply->isFinished() );
    Q_ASSERT( rawReply );

    if ( rawReply->error() != QNetworkReply::NoError )
    {
      setDeltaFilePushStatus( DeltaErrorStatus );
      // TODO this is oversimplification. e.g. 404 error is when the requested delta file id is not existant
      setDeltaFilePushError( QfCloudConnection::error( rawReply ) );

      emit networkDeltaStatusChecked();
      return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson( rawReply->readAll() );
    QString errorString;
    bool isValid = false;
    const QList<QfCloudDelta> deltas = QfCloudUtils::parseDeltaJsonDocument( doc, errorString, isValid );
    if ( !isValid )
    {
      setDeltaFilePushStatus( DeltaErrorStatus );
      setDeltaFilePushError( QfCloudError( errorString ) );

      emit networkDeltaStatusChecked();
      return;
    }

    setDeltaFilePushError( QfCloudError() );

    const bool pendingDeltas = std::any_of( deltas.begin(), deltas.end(), []( const QfCloudDelta &delta ) {
      switch ( delta.status )
      {
        case QfCloudDelta::PendingStatus:
        case QfCloudDelta::BusyStatus:
          return true;
          break;
        case QfCloudDelta::AppliedStatus:
        case QfCloudDelta::NotAppliedStatus:
        case QfCloudDelta::ConflictStatus:
        case QfCloudDelta::ErrorStatus:
        case QfCloudDelta::UnpermittedStatus:
        case QfCloudDelta::IgnoredStatus:
          break;
      }
      return false;
    } );
    if ( pendingDeltas )
    {
      setDeltaFilePushStatus( DeltaPendingStatus );

      emit networkDeltaStatusChecked();
      return;
    }

    setDeltaFilePushStatus( DeltaAppliedStatus );

    emit networkDeltaStatusChecked();
  } );
}

void QfCloudProject::getJobStatus( const JobType type )
{
  if ( mPackagingStatus == PackagingAbortStatus )
  {
    // no need to emit why we aborted packaging, it is callers responsibility to inform the user
    QgsLogger::debug( QStringLiteral( "Project %1: getting job status, but project operations are aborted." ).arg( mId ) );
    return;
  }

  if ( !mJobs.contains( type ) )
  {
    const QString jobTypeName = getJobTypeAsString( type );
    QgsLogger::debug( QStringLiteral( "Project %1: getting job status, but no `%2` job triggered yet." ).arg( mId, jobTypeName ) );
    emit jobFinished( type, tr( "Getting job status, but no `%2` job triggered yet." ).arg( jobTypeName ) );
    return;
  }

  const QString jobId = mJobs[type].id;
  QgsLogger::debug( QStringLiteral( "Project %1, job %2: getting job status..." ).arg( mId, jobId ) );
  QfNetworkReply *reply = mCloudConnection->get( QStringLiteral( "/api/v1/jobs/%1/" ).arg( jobId ) );

  connect( reply, &QfNetworkReply::finished, this, [this, reply, type, jobId]() {
    reply->deleteLater();

    if ( mPackagingStatus == PackagingAbortStatus )
    {
      // no need to emit why we aborted packaging, it is callers responsibility to inform the user
      QgsLogger::debug( QStringLiteral( "Project %1, job %2: getting job status finished, but project operations are aborted." ).arg( mId, jobId ) );
      return;
    }

    QNetworkReply *rawReply = reply->currentRawReply();

    if ( rawReply->error() != QNetworkReply::NoError )
    {
      const QfCloudError error( rawReply );
      QgsLogger::debug( QStringLiteral( "Project %1, job %2: getting job status finished with an error: %3." ).arg( mId, jobId, error.message() ) );
      mJobs[type].status = JobFailedStatus;
      emit jobFinished( type, error );
      return;
    }

    const QJsonObject payload = QJsonDocument::fromJson( rawReply->readAll() ).object();
    const QString jobStatusString = payload.value( QStringLiteral( "status" ) ).toString();

    if ( jobStatusString.isEmpty() )
    {
      QgsLogger::debug( QStringLiteral( "Project %1, job %2: getting job status finished, but missing status key from the response payload" ).arg( mId, jobId ) );

      mJobs[type].status = JobFailedStatus;
      emit jobFinished( type, tr( "job(%1) status response does not contain all the expected keys: status(string)" ).arg( jobId ) );
      return;
    }

    mJobs[type].status = getJobStatusFromString( jobStatusString );

    QgsLogger::debug( QStringLiteral( "Project %1, job %2: getting job status finished with `%3`" ).arg( mId, jobId, jobStatusString ) );

    switch ( mJobs[type].status )
    {
      case JobPendingStatus:
      case JobQueuedStatus:
      case JobStartedStatus:
      case JobStoppedStatus:
        // infinite retry, there should be one day, when we can get the status!
        QTimer::singleShot( sDelayBeforeStatusRetry, [this, type]() {
          getJobStatus( type );
        } );
        break;

      case JobFailedStatus:
        emit jobFinished( type, tr( "Job(%1) finished with a failed status." ).arg( jobId ) );
        return;
      case JobFinishedStatus:
        emit jobFinished( type );
        return;
    }
  } );
}

void QfCloudProject::ensureProjectCreated()
{
  mCreateJobId.clear();
  mCreateJobAttempts = 0;

  if ( !mCloudConnection )
  {
    return;
  }

  QVariantMap params;
  params.insert( QStringLiteral( "project_id" ), mId );
  params.insert( QStringLiteral( "type" ), QStringLiteral( "create_project" ) );

  QfNetworkReply *reply = mCloudConnection->get( QStringLiteral( "/api/v1/jobs/" ), params );
  connect( reply, &QfNetworkReply::finished, this, [this, reply]() {
    reply->deleteLater();

    QNetworkReply *rawReply = reply->currentRawReply();
    if ( rawReply->error() != QNetworkReply::NoError )
    {
      const QfCloudError error( rawReply );
      QgsLogger::debug( QStringLiteral( "Project %1: fetching create job failed: %2" ).arg( mId, error.message() ) );
      setStatus( ProjectStatus::Failing );
      return;
    }

    const QJsonArray jobs = QJsonDocument::fromJson( rawReply->readAll() ).array();
    mCreateJobId = jobs.first().toObject().value( QStringLiteral( "id" ) ).toString();
    getCreateProjectJobStatus();
  } );
}

void QfCloudProject::getCreateProjectJobStatus()
{
  if ( !mCloudConnection || mCreateJobId.isEmpty() )
  {
    setStatus( ProjectStatus::Failing );
    return;
  }

  QfNetworkReply *reply = mCloudConnection->get( QStringLiteral( "/api/v1/jobs/%1/" ).arg( mCreateJobId ) );
  connect( reply, &QfNetworkReply::finished, this, [this, reply]() {
    reply->deleteLater();

    QNetworkReply *rawReply = reply->currentRawReply();
    if ( rawReply->error() != QNetworkReply::NoError )
    {
      const QfCloudError error( rawReply );
      QgsLogger::debug( QStringLiteral( "Project %1, job %2: create poll failed: %3" ).arg( mId, mCreateJobId, error.message() ) );
      setStatus( ProjectStatus::Failing );
      return;
    }

    const QJsonObject payload = QJsonDocument::fromJson( rawReply->readAll() ).object();
    const QString jobStatusString = payload.value( QStringLiteral( "status" ) ).toString();

    switch ( getJobStatusFromString( jobStatusString ) )
    {
      case JobPendingStatus:
      case JobQueuedStatus:
      case JobStartedStatus:
      case JobStoppedStatus:
      {
        mCreateJobAttempts++;
        if ( mCreateJobAttempts >= sMaxCreateJobAttempts )
        {
          setStatus( ProjectStatus::Failing );
          return;
        }

        QTimer::singleShot( sDelayBeforeStatusRetry + ( mCreateJobAttempts * 250 ), this, [this]() { getCreateProjectJobStatus(); } );
        return;
      }

      case JobFinishedStatus:
      {
        setStatus( ProjectStatus::Idle );
        return;
      }

      case JobFailedStatus:
      {
        setStatus( ProjectStatus::Failing );
        return;
      }
    }
  } );
}

QfCloudProject::JobStatus QfCloudProject::getJobStatusFromString( const QString &status )
{
  const QString statusLower = status.toLower();
  if ( statusLower == QStringLiteral( "pending" ) )
    return QfCloudProject::JobPendingStatus;
  else if ( statusLower == QStringLiteral( "queued" ) )
    return QfCloudProject::JobQueuedStatus;
  else if ( statusLower == QStringLiteral( "started" ) )
    return QfCloudProject::JobStartedStatus;
  else if ( statusLower == QStringLiteral( "stopped" ) )
    return QfCloudProject::JobStoppedStatus;
  else if ( statusLower == QStringLiteral( "finished" ) )
    return QfCloudProject::JobFinishedStatus;
  //cppcheck-suppress duplicateBranch
  else if ( statusLower == QStringLiteral( "failed" ) )
    return QfCloudProject::JobFailedStatus;
  else
    // "STATUS_ERROR" or any unknown status is considered an error
    return QfCloudProject::JobFailedStatus;
}

QString QfCloudProject::getJobTypeAsString( JobType jobType )
{
  switch ( jobType )
  {
    case QfCloudProject::JobType::Package:
      return QStringLiteral( "package" );
  }

  return QString();
}

void QfCloudProject::refreshModification()
{
  ProjectModifications oldModifications = mModification;

  if ( mDeltaFileWrapper && mDeltaFileWrapper->count() > 0 )
  {
    mModification |= LocalModification;
  }
  else if ( mModification & QfCloudProject::LocalModification )
  {
    mModification ^= LocalModification;
  }

  if ( oldModifications != mModification )
  {
    emit modificationChanged();
  }
}

void QfCloudProject::refreshData( ProjectRefreshReason reason )
{
  QfNetworkReply *reply = mCloudConnection->get( QStringLiteral( "/api/v1/projects/%1/" ).arg( mId ) );
  connect( reply, &QfNetworkReply::finished, reply, [this, reply, reason]() {
    QNetworkReply *rawReply = reply->currentRawReply();

    reply->deleteLater();

    if ( rawReply->error() != QNetworkReply::NoError )
    {
      emit dataRefreshed( reason, QfCloudConnection::error( rawReply ) );
      return;
    }

    const QJsonObject projectData = QJsonDocument::fromJson( rawReply->readAll() ).object();
    const QString projectId = projectData.value( "id" ).toString();
    if ( mId != projectId )
      return;

    QgsLogger::debug( QStringLiteral( "Project %1: data refreshed." ).arg( mId ) );

    if (
      !projectData.value( "name" ).isString()
      || !projectData.value( "owner" ).isString()
      || !projectData.value( "description" ).isString()
      || !projectData.value( "user_role" ).isString()
      || !projectData.value( "is_public" ).isBool()
      || !projectData.value( "can_repackage" ).isBool()
      || !projectData.value( "needs_repackaging" ).isBool() )
    {
      emit dataRefreshed( reason, QfCloudError( tr( "project(%1) trigger response refresh not contain all the expected keys: name(string), owner(string), description(string), user_role(string), is_public(bool), can_repackage(bool), needs_repackaging(bool)" ).arg( projectId ) ) );
      return;
    }

    setCheckout( mLocalPath.isEmpty() ? ProjectCheckout::RemoteCheckout : ProjectCheckout::LocalAndRemoteCheckout );
    setName( projectData.value( "name" ).toString() );
    setOwner( projectData.value( "owner" ).toString() );
    setDescription( projectData.value( "description" ).toString() );
    setUserRole( projectData.value( "user_role" ).toString() );
    setUserRoleOrigin( mUserRoleOrigin = projectData.value( "user_role_origin" ).toString() );
    // Only update the user teams when the payload carries them: the /projects/ list
    // endpoint does not include teams, and assuming their presence would wipe out the
    // established teams on every refresh from that endpoint.
    if ( projectData.contains( "teams" ) )
    {
      setUserTeams( projectData.value( "teams" ).toVariant().toStringList() );
    }
    setCreatedAt( QDateTime::fromString( projectData.value( "created_at" ).toString(), Qt::ISODate ) );
    setUpdatedAt( QDateTime::fromString( projectData.value( "updated_at" ).toString(), Qt::ISODate ) );
    setRemoteSizeBytes( projectData.value( "file_storage_bytes" ).toInteger() );
    setIsPublic( projectData.value( "is_public" ).toBool() );
    setIsFeatured( projectData.value( "is_featured" ).toBool() );
    setCanRepackage( projectData.value( "can_repackage" ).toBool() );
    setNeedsRepackaging( projectData.value( "needs_repackaging" ).toBool() );
    setLastRefreshedAt( QDateTime::currentDateTimeUtc() );
    setDataLastUpdatedAt( QDateTime::fromString( projectData.value( "data_last_updated_at" ).toString(), Qt::ISODate ) );

    saveSettings();

    emit dataRefreshed( reason );
  } );
}

void QfCloudProject::cancelDownload()
{
  const QStringList fileKeys = mDownloadFileTransfers.keys();
  for ( const QString &fileKey : fileKeys )
  {
    QfNetworkReply *reply = mDownloadFileTransfers[fileKey].networkReply;

    if ( reply )
    {
      reply->abort();
    }

    mDownloadFileTransfers.remove( fileKey );
  }

  QgsMessageLog::logMessage( QStringLiteral( "Download of project id `%1` aborted" ).arg( mId ) );

  setPackagingStatus( PackagingAbortStatus );
  setPackagingError( QfCloudError( tr( "aborted" ) ) );
  setErrorStatus( NoErrorStatus );
  setIsPackagingActive( false );
  setIsPackagingFailed( true );
  setStatus( ProjectStatus::Idle );
}

void QfCloudProject::removeLocally()
{
  QDir dir( QStringLiteral( "%1/%2/%3" ).arg( QfCloudUtils::localCloudDirectory(), mUsername, mId ) );
  if ( dir.exists() )
  {
    dir.removeRecursively();

    if ( mDeltaFileWrapper )
    {
      mDeltaFileWrapper.reset();
      emit deltasCountChanged();
      emit deltaFileWrapperChanged();
    }

    setLocalPath( QString() );
    setModification( NoModification );
    mCheckout = mCheckout & ~LocalCheckout;
    emit checkoutChanged();
  }

  QSettings().remove( QStringLiteral( "QFieldCloud/projects/%1" ).arg( mId ) );
}

QfCloudProject *QfCloudProject::fromDetails( const QVariantHash &details, QfCloudConnection *connection, QgsGpkgFlusher *gpkgFlusher )
{
  QfCloudProject *project = new QfCloudProject( details.value( "id" ).toString(), connection, gpkgFlusher );
  project->mIsPublic = details.value( "is_public" ).toBool();
  project->mIsFeatured = details.value( "is_featured" ).toBool();
  project->mOwner = details.value( "owner" ).toString();
  project->mName = details.value( "name" ).toString();
  project->mDescription = details.value( "description" ).toString();
  project->mUserRole = details.value( "user_role" ).toString();
  project->mUserRoleOrigin = details.value( "user_role_origin" ).toString();
  // Only set the user teams when the details carry them: the /projects/ list endpoint
  // does not attach teams, so assuming their presence would wipe out the established
  // teams every time we connect to QFieldCloud.
  if ( details.contains( "teams" ) )
  {
    project->mUserTeams = details.value( "teams" ).toStringList();
  }
  project->mCheckout = RemoteCheckout;
  project->mStatus = details.value( "status" ).toString() == "failed" ? ProjectStatus::Failing : ProjectStatus::Idle;
  project->mCreatedAt = QDateTime::fromString( details.value( "created_at" ).toString(), Qt::ISODate );
  project->mUpdatedAt = QDateTime::fromString( details.value( "updated_at" ).toString(), Qt::ISODate );
  project->mRemoteSizeBytes = details.value( "file_storage_bytes" ).toLongLong();
  project->mDataLastUpdatedAt = QDateTime::fromString( details.value( "data_last_updated_at" ).toString(), Qt::ISODate );
  project->mRestrictedDataLastUpdatedAt = QDateTime::fromString( details.value( "restricted_data_last_updated_at" ).toString(), Qt::ISODate );
  project->mCanRepackage = details.value( "can_repackage" ).toBool();
  project->mNeedsRepackaging = details.value( "needs_repackaging" ).toBool();
  project->mSharedDatasetsProjectId = details.value( "shared_datasets_project_id" ).toString();

  // QFieldCloud servers predating the `project_type` field still report the
  // deprecated `is_shared_datasets_project` boolean. Prefer `project_type` when
  // present, and fall back to the boolean otherwise.
  // TODO: remove the is_shared_datasets_project fallback once it is dropped from the QFieldCloud API.
  if ( details.contains( "project_type" ) )
  {
    project->mType = QfCloudProject::typeFromString( details.value( "project_type" ).toString() );
  }
  else
  {
    project->mType = details.value( "is_shared_datasets_project" ).toBool() ? ProjectType::SharedDatasets : ProjectType::Regular;
  }

  project->mAttachmentsOnDemandEnabled = details.value( "is_attachment_download_on_demand" ).toBool();

  QString username = connection ? connection->username() : QString();
  if ( !username.isEmpty() )
  {
    project->mLocalPath = QfCloudUtils::localProjectFilePath( username, project->id() );
    QDir localPath( QStringLiteral( "%1/%2/%3" ).arg( QfCloudUtils::localCloudDirectory(), username, project->id() ) );
    if ( localPath.exists() )
    {
      restoreLocalSettings( project, localPath );
      project->mCheckout = !project->mLocalPath.isEmpty() ? LocalAndRemoteCheckout : RemoteCheckout;
      project->saveSettings();
    }
  }

  project->mLastRefreshedAt = QDateTime::currentDateTimeUtc();
  return project;
}

QfCloudProject *QfCloudProject::fromLocalSettings( const QString &id, QfCloudConnection *connection, QgsGpkgFlusher *gpkgFlusher )
{
  const QString projectPrefix = QStringLiteral( "QFieldCloud/projects/%1" ).arg( id );
  if ( !QSettings().contains( QStringLiteral( "%1/name" ).arg( projectPrefix ) ) )
  {
    return nullptr;
  }

  const bool isPublic = QfCloudUtils::projectSetting( id, QStringLiteral( "isPublic" ) ).toBool();
  const bool isFeatured = QfCloudUtils::projectSetting( id, QStringLiteral( "isFeatured" ) ).toBool();
  const QString owner = QfCloudUtils::projectSetting( id, QStringLiteral( "owner" ) ).toString();
  const QString name = QfCloudUtils::projectSetting( id, QStringLiteral( "name" ) ).toString();
  const QString description = QfCloudUtils::projectSetting( id, QStringLiteral( "description" ) ).toString();
  const QString status = QfCloudUtils::projectSetting( id, QStringLiteral( "status" ) ).toString();
  const QString userRole = QfCloudUtils::projectSetting( id, QStringLiteral( "userRole" ) ).toString();
  const QString userRoleOrigin = QfCloudUtils::projectSetting( id, QStringLiteral( "userRoleOrigin" ) ).toString();
  const QStringList userTeams = QfCloudUtils::projectSetting( id, QStringLiteral( "userTeams" ) ).toStringList();
  const QDateTime createdAt = QDateTime::fromString( QfCloudUtils::projectSetting( id, QStringLiteral( "createdAt" ) ).toString(), Qt::DateFormat::ISODate );
  const QDateTime updatedAt = QDateTime::fromString( QfCloudUtils::projectSetting( id, QStringLiteral( "updatedAt" ) ).toString(), Qt::DateFormat::ISODate );
  const qint64 remoteSizeBytes = QfCloudUtils::projectSetting( id, QStringLiteral( "remoteSizeBytes" ) ).toLongLong();
  const QString sharedDatasetsProjectId = QfCloudUtils::projectSetting( id, QStringLiteral( "sharedDatasetsProjectId" ) ).toString();
  const int storedProjectType = QfCloudUtils::projectSetting( id, QStringLiteral( "projectType" ), -1 ).toInt();
  QfCloudProject::ProjectType projectType;
  if ( storedProjectType >= 0 )
  {
    projectType = static_cast<QfCloudProject::ProjectType>( storedProjectType );
  }
  else if ( QfCloudUtils::projectSetting( id, QStringLiteral( "isSharedDatasetsProject" ) ).toBool() )
  {
    projectType = QfCloudProject::ProjectType::SharedDatasets;
  }
  else
  {
    projectType = QfCloudProject::ProjectType::Regular;
  }
  const bool isAttachmentDownloadOnDemand = QfCloudUtils::projectSetting( id, QStringLiteral( "isAttachmentDownloadOnDemand" ) ).toBool();
  const QDateTime dataLastUpdatedAt = QDateTime::fromString( QfCloudUtils::projectSetting( id, QStringLiteral( "dataLastUpdatedAt" ) ).toString(), Qt::DateFormat::ISODate );
  const QDateTime restrictedDataLastUpdatedAt = QDateTime::fromString( QfCloudUtils::projectSetting( id, QStringLiteral( "restrictedDataLastUpdatedAt" ) ).toString(), Qt::DateFormat::ISODate );

  QfCloudProject *project = new QfCloudProject( id, connection, gpkgFlusher );
  project->mIsPublic = isPublic;
  project->mIsFeatured = isFeatured;
  project->mOwner = owner;
  project->mName = name;
  project->mDescription = description;
  project->mUserRole = userRole;
  project->mUserRoleOrigin = userRoleOrigin;
  project->mUserTeams = userTeams;
  project->mCheckout = LocalCheckout;
  project->mStatus = status == "failed" ? ProjectStatus::Failing : ProjectStatus::Idle;
  project->mCreatedAt = createdAt;
  project->mUpdatedAt = updatedAt;
  project->mRemoteSizeBytes = remoteSizeBytes;
  project->mDataLastUpdatedAt = dataLastUpdatedAt;
  project->mRestrictedDataLastUpdatedAt = restrictedDataLastUpdatedAt;
  project->mCanRepackage = false;
  project->mNeedsRepackaging = false;
  project->mSharedDatasetsProjectId = sharedDatasetsProjectId;
  project->mType = projectType;
  project->mAttachmentsOnDemandEnabled = isAttachmentDownloadOnDemand;

  QString username = connection ? connection->username() : QString();
  if ( !username.isEmpty() )
  {
    project->mLocalPath = QfCloudUtils::localProjectFilePath( username, project->mId );
  }

  const QDir localPath( QStringLiteral( "%1/%2/%3" ).arg( QfCloudUtils::localCloudDirectory(), username, project->mId ) );
  restoreLocalSettings( project, localPath );

  return project;
}

void QfCloudProject::restoreLocalSettings( QfCloudProject *project, const QDir &localPath )
{
  project->mLastExportId = QfCloudUtils::projectSetting( project->id(), QStringLiteral( "lastExportId" ) ).toString();
  project->mLastExportedAt = QDateTime::fromString( QfCloudUtils::projectSetting( project->id(), QStringLiteral( "lastExportedAt" ) ).toString(), Qt::ISODate );
  project->mLastLocalExportId = QfCloudUtils::projectSetting( project->id(), QStringLiteral( "lastLocalExportId" ) ).toString();
  project->mLastLocalExportedAt = QDateTime::fromString( QfCloudUtils::projectSetting( project->id(), QStringLiteral( "lastLocalExportedAt" ) ).toString(), Qt::ISODate );
  project->mLastLocalPushDeltas = QDateTime::fromString( QfCloudUtils::projectSetting( project->id(), QStringLiteral( "lastLocalPushDeltas" ) ).toString(), Qt::ISODate );
  project->mLastLocalDataLastUpdatedAt = QfCloudUtils::projectSetting( project->id(), QStringLiteral( "lastLocalDataLastUpdatedAt" ) ).toDateTime();
  project->mLastLocalRestrictedDataLastUpdatedAt = QfCloudUtils::projectSetting( project->id(), QStringLiteral( "lastLocalRestrictedDataLastUpdatedAt" ) ).toDateTime();
  project->mIsOutdated = project->mDataLastUpdatedAt > project->mLastLocalDataLastUpdatedAt;
  project->mIsProjectOutdated = project->mRestrictedDataLastUpdatedAt.isValid() && project->mLastLocalRestrictedDataLastUpdatedAt.isValid() && project->mRestrictedDataLastUpdatedAt > project->mLastLocalRestrictedDataLastUpdatedAt;
  project->mAutoPushEnabled = QfCloudUtils::projectSetting( project->id(), QStringLiteral( "autoPushEnabled" ), false ).toBool();
  project->mAutoPushIntervalMins = QfCloudUtils::projectSetting( project->id(), QStringLiteral( "autoPushIntervalMins" ), 30 ).toInt();

  // generate local export id if not present. Possible reasons for missing localExportId are:
  // - the cloud project download aborted halfway
  // - the local settings were somehow deleted, but not the project itself (unlikely)
  if ( !project->lastLocalExportId().isEmpty() )
  {
    project->setupDeltaFileWrapper();
  }
  else
  {
    project->mLocalPath.clear();
  }
};

void QfCloudProject::setupDeltaFileWrapper()
{
  const QDir localPath( QStringLiteral( "%1/%2/%3" ).arg( QfCloudUtils::localCloudDirectory(), mUsername, mId ) );
  const QString deltaFilePath = QStringLiteral( "%1/deltafile.json" ).arg( localPath.absolutePath() );

  mDeltaFileWrapper.reset( new QfDeltaFileWrapper( mId, deltaFilePath ) );
  if ( mDeltaFileWrapper->hasError() )
  {
    qInfo() << QStringLiteral( "Error setting up the delta file wrapper: %1" ).arg( mDeltaFileWrapper->errorString() );
  }

  connect( mDeltaFileWrapper.get(), &QfDeltaFileWrapper::countChanged, this, [this]() {
    refreshModification();
    emit deltasCountChanged();
  } );

  emit deltaFileWrapperChanged();
  refreshModification();
  emit deltasCountChanged();
}

void QfCloudProject::uploadLocalPath( QString localPath, bool deleteAfterSuccessfulUpload )
{
  const QString localPathError = QfCloudUtils::checkCloudifyFeasibility( localPath );
  if ( !localPathError.isEmpty() )
  {
    emit uploadFinished( QfCloudError( localPathError ) );
    return;
  }

  const QFileInfo localInfo( localPath );
  if ( localInfo.isFile() )
  {
    localPath = localInfo.absolutePath();
  }

  const QString currentProjectLocalPath = QfFileUtils::absolutePath( QgsProject::instance()->fileName() );
  if ( !currentProjectLocalPath.isEmpty() && QDir( localPath ) == QDir( currentProjectLocalPath ) )
  {
    // we need to close the project to safely flush the gpkg files and avoid file lock on Windows
    QDirIterator it( localPath, { QStringLiteral( "*.gpkg" ), QStringLiteral( "*.sqlite" ) }, QDir::Filter::Files, QDirIterator::Subdirectories );
    QStringList gpkgFileNames;
    while ( it.hasNext() )
    {
      gpkgFileNames << it.nextFileInfo().absoluteFilePath();
    }

    QgsProject::instance()->clear();
    if ( mGpkgFlusher )
    {
      for ( const QString &fileName : gpkgFileNames )
      {
        mGpkgFlusher->stop( fileName );
      }
    }
  }

  mUploadFilesFailed = 0;
  mUploadBytesTotal = 0;
  mUploadBytesSent = 0;
  mUploadProgress = 0.0;

  QDir localDir( localPath );
  QDirIterator localDirIterator( localPath, QDir::Files, QDirIterator::Subdirectories );
  while ( localDirIterator.hasNext() )
  {
    localDirIterator.next();
    QFileInfo localFileInfo = localDirIterator.fileInfo();
    const QString localFileSuffix = localFileInfo.suffix().toLower();
    if ( localFileSuffix == QStringLiteral( "gpkg-shm" ) || localFileSuffix == QStringLiteral( "gpkg-wal" ) )
    {
      continue;
    }

    mUploadFileTransfers.insert( localFileInfo.absoluteFilePath(), QfCloudProject::FileTransfer( localDir.relativeFilePath( localFileInfo.absoluteFilePath() ), localFileInfo.size(), mId, QString() ) );
    mUploadBytesTotal += localFileInfo.size();
  }

  if ( !mUploadFileTransfers.isEmpty() )
  {
    emit uploadBytesTotalChanged();
    emit uploadBytesSentChanged();
    emit uploadProgressChanged();

    setStatus( ProjectStatus::Uploading );

    mUploadLocalPath = localPath;
    mUploadDeleteAfterSuccessfulUpload = deleteAfterSuccessfulUpload;

    uploadFiles();
  }
}

void QfCloudProject::uploadFiles()
{
  if ( mUploadFileTransfers.isEmpty() )
  {
    if ( mStatus == ProjectStatus::Uploading )
    {
      setStatus( ProjectStatus::Idle );
    }
    return;
  }

  QString filePath = mUploadFileTransfers.lastKey();
  QfCloudProject::FileTransfer &fileTransfer = mUploadFileTransfers.last();

  QfNetworkReply *reply = mCloudConnection->post( QStringLiteral( "/api/v1/files/%1/%2/" ).arg( fileTransfer.projectId, fileTransfer.fileName ), QVariantMap(), QStringList( { filePath } ) );
  fileTransfer.networkReply = reply;
  connect( reply, &QfNetworkReply::finished, this, [this, reply, filePath]() {
    QNetworkReply *rawReply = reply->currentRawReply();

    Q_ASSERT( reply->isFinished() );
    Q_ASSERT( rawReply );

    // this is most probably the redirected request, nothing to do with this reply anymore, just ignore it
    if ( mUploadFileTransfers[filePath].networkReply != reply )
    {
      return;
    }

    rawReply->deleteLater();

    const QString projectId = mUploadFileTransfers[filePath].projectId;

    if ( rawReply->error() != QNetworkReply::NoError )
    {
      const QString errorMessage = tr( "Network error. Failed to upload file `%1`." ).arg( filePath );
      QgsLogger::debug( errorMessage );
      rawReply->abort();

      if ( mUploadFileTransfers[filePath].retryCount++ <= 3 )
      {
        uploadFiles();
        return;
      }
      else
      {
        mUploadFilesFailed++;
      }
    }
    else
    {
      QgsLogger::debug( QStringLiteral( "Project %1, file `%2`: uploaded" ).arg( projectId, filePath ) );
    }

    mUploadBytesSent += mUploadFileTransfers[filePath].bytesTotal;
    mUploadProgress = std::clamp( ( static_cast<double>( mUploadBytesSent ) / std::max( mUploadBytesTotal, static_cast<qint64>( 1 ) ) ), 0., 1. );
    emit uploadBytesSentChanged();
    emit uploadProgressChanged();

    mUploadFileTransfers.remove( filePath );
    if ( mUploadFileTransfers.isEmpty() )
    {
      setStatus( ProjectStatus::Idle );

      if ( mUploadDeleteAfterSuccessfulUpload && mUploadFilesFailed == 0 )
      {
        if ( !mUploadLocalPath.startsWith( QfCloudUtils::localCloudDirectory() ) )
        {
          // Remove local path in favor of cloud version
          QDir uploadLocalDir( mUploadLocalPath );
          uploadLocalDir.removeRecursively();
        }
      }

      emit uploadFinished( QfCloudError( mUploadFilesFailed > 0 ? tr( "One or more files could not be uploaded" ) : QString() ) );
    }
    else
    {
      uploadFiles();
    }
  } );
}

void QfCloudProject::saveSettings()
{
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "name" ), mName );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "owner" ), mOwner );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "description" ), mDescription );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "userRole" ), mUserRole );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "userRoleOrigin" ), mUserRoleOrigin );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "userTeams" ), mUserTeams );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "createdAt" ), mCreatedAt.toString( Qt::DateFormat::ISODate ) );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "updatedAt" ), mUpdatedAt.toString( Qt::DateFormat::ISODate ) );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "remoteSizeBytes" ), mRemoteSizeBytes );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "canRepackage" ), mCanRepackage );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "needsRepackaging" ), mNeedsRepackaging );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "sharedDatasetsProjectId" ), mSharedDatasetsProjectId );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "projectType" ), static_cast<int>( mType ) );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "isPublic" ), mIsPublic );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "isFeatured" ), mIsFeatured );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "canRepackage" ), mCanRepackage );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "needsRepackaging" ), mNeedsRepackaging );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "dataLastUpdatedAt" ), mDataLastUpdatedAt.toString( Qt::DateFormat::ISODate ) );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "isAttachmentDownloadOnDemand" ), mAttachmentsOnDemandEnabled );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "dataLastUpdatedAt" ), mDataLastUpdatedAt.toString( Qt::DateFormat::ISODate ) );
  QfCloudUtils::setProjectSetting( mId, QStringLiteral( "restrictedDataLastUpdatedAt" ), mRestrictedDataLastUpdatedAt.toString( Qt::DateFormat::ISODate ) );
}
```


