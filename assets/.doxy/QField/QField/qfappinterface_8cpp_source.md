

# File qfappinterface.cpp

[**File List**](files.md) **>** [**core**](dir_aebb8dcc11953d78e620bbef0b9e2183.md) **>** [**qfappinterface.cpp**](qfappinterface_8cpp.md)

[Go to the documentation of this file](qfappinterface_8cpp.md)


```C++
/***************************************************************************
                            qfappinterface.cpp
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

#include "qfappcontroller.h"
#include "qfappinterface.h"
#include "qffileutils.h"
#include "qfield.h"
#include "qfplatformutilities.h"
#include "qftranslatormanager.h"
#include "qfurlutils.h"
#include "qfxmlhttprequest.h"
#if WITH_SENTRY
#include "sentry_wrapper.h"
#endif

#include <QCoreApplication>
#include <QDirIterator>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageReader>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQmlExpression>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSettings>
#include <QTemporaryFile>
#include <QTranslator>
#include <qgsapplication.h>
#include <qgsmessagelog.h>
#include <qgsnetworkaccessmanager.h>
#include <qgsproject.h>
#include <qgsruntimeprofiler.h>
#include <qgsziputils.h>

QfAppInterface *QfAppInterface::sAppInterface = nullptr;

QfAppInterface::QfAppInterface( QQmlEngine *engine, QfAppController *controller )
  : mEngine( engine )
  , mController( controller )
{
}

QObject *QfAppInterface::rootObject() const
{
  QQmlApplicationEngine *appEngine = qobject_cast<QQmlApplicationEngine *>( mEngine );
  if ( appEngine )
  {
    return appEngine->rootObjects().isEmpty() ? nullptr : appEngine->rootObjects().at( 0 );
  }

  // Engine only path (eg. QtQuickTest harness) the test window is not
  // necessarily parented under the engine, so locate it via the application's
  // top-level windows and match it back to mEngine through its content item
  if ( mEngine )
  {
    const QList<QWindow *> windows = QGuiApplication::topLevelWindows();
    for ( QWindow *window : windows )
    {
      QQuickWindow *quickWindow = qobject_cast<QQuickWindow *>( window );
      if ( quickWindow && quickWindow->contentItem() && qmlEngine( quickWindow->contentItem() ) == mEngine )
      {
        return quickWindow->contentItem();
      }
    }
  }

  return mEngine;
}

QObject *QfAppInterface::createHttpRequest() const
{
  QfXmlHttpRequest *request = new QfXmlHttpRequest();

  QObject *root = rootObject();
  if ( root && qmlEngine( root ) )
  {
    QQmlEngine::setObjectOwnership( request, QQmlEngine::CppOwnership );
  }

  return request;
}

QObject *QfAppInterface::findItemByObjectName( const QString &name ) const
{
  QObject *root = rootObject();
  return root ? root->findChild<QObject *>( name ) : nullptr;
}

void QfAppInterface::addItemToPluginsToolbar( QQuickItem *item ) const
{
  QObject *root = rootObject();
  if ( !root )
  {
    return;
  }

  QQuickItem *toolbar = root->findChild<QQuickItem *>( QStringLiteral( "pluginsToolbar" ) );
  if ( toolbar )
  {
    item->setParentItem( toolbar );
  }
}

void QfAppInterface::addItemToMapCanvas3D( QQuickItem *item ) const
{
  QObject *root = rootObject();
  if ( !root )
    return;

  QQuickItem *container = root->findChild<QQuickItem *>( QStringLiteral( "mapCanvas3DPluginContainer" ) );
  if ( container )
  {
    item->setParentItem( container );
  }
}

void QfAppInterface::addItemToCanvasActionsToolbar( QQuickItem *item ) const
{
  QObject *root = rootObject();
  if ( !root )
  {
    return;
  }

  QQuickItem *toolbar = root->findChild<QQuickItem *>( QStringLiteral( "canvasMenuActionsToolbar" ) );
  if ( toolbar )
  {
    item->setParentItem( toolbar );
  }
}

void QfAppInterface::addItemToDashboardActionsToolbar( QQuickItem *item ) const
{
  QObject *root = rootObject();
  if ( !root )
  {
    return;
  }

  QQuickItem *toolbar = root->findChild<QQuickItem *>( QStringLiteral( "dashboardActionsToolbar" ) );
  if ( toolbar )
  {
    item->setParentItem( toolbar );
  }
}

void QfAppInterface::addItemToMainMenuActionsToolbar( QQuickItem *item ) const
{
  addItemToDashboardActionsToolbar( item );
}

QObject *QfAppInterface::mainWindow() const
{
  return rootObject();
}

QObject *QfAppInterface::mapCanvas() const
{
  QObject *root = rootObject();
  if ( !root )
  {
    return nullptr;
  }

  return root->findChild<QObject *>( QStringLiteral( "mapCanvas" ) );
}

QObject *QfAppInterface::positioning() const
{
  QObject *root = rootObject();
  if ( !root )
  {
    return nullptr;
  }

  return root->findChild<QObject *>( QStringLiteral( "positionSource" ) );
}

QVariant QfAppInterface::evaluate( const QString &expression, QObject *scope ) const
{
  if ( !scope )
  {
    scope = rootObject();
  }
  if ( !scope )
  {
    return QVariant();
  }

  QQmlContext *context = qmlContext( scope );
  QQmlExpression exp( context, scope, expression );
  const QVariant result = exp.evaluate();

  if ( exp.hasError() )
  {
    QgsMessageLog::logMessage( QStringLiteral( "iface.evaluate error: %1" ).arg( exp.error().toString() ) );
    return QVariant();
  }

  return result;
}

bool QfAppInterface::hasProjectOnLaunch() const
{
  if ( QfPlatformUtilities::instance()->hasQgsProject() )
  {
    return true;
  }
  else
  {
    if ( QSettings().value( "/QField/loadProjectOnLaunch", true ).toBool() )
    {
      const QString lastProjectFilePath = QSettings().value( QStringLiteral( "QField/lastProjectFilePath" ), QString() ).toString();
      if ( !lastProjectFilePath.isEmpty() && QFileInfo::exists( lastProjectFilePath ) )
      {
        return true;
      }
    }
  }
  return false;
}

bool QfAppInterface::loadFile( const QString &path, const QString &name )
{
  qInfo() << QStringLiteral( "AppInterface loading file: %1" ).arg( path );
  if ( !mController )
  {
    return false;
  }
  if ( QFileInfo::exists( path ) )
  {
    return mController->loadProjectFile( path, name );
  }

  const QUrl url( path );
  return mController->loadProjectFile( url.isLocalFile() ? url.toLocalFile() : url.path(), name );
}

void QfAppInterface::reloadProject()
{
  if ( mController )
  {
    mController->reloadProjectFile();
  }
}

void QfAppInterface::readProject()
{
  if ( mController )
  {
    mController->readProjectFile();
  }
}

QString QfAppInterface::readProjectEntry( const QString &scope, const QString &key, const QString &def ) const
{
  return mController ? mController->readProjectEntry( scope, key, def ) : def;
}

int QfAppInterface::readProjectNumEntry( const QString &scope, const QString &key, int def ) const
{
  return mController ? mController->readProjectNumEntry( scope, key, def ) : def;
}

double QfAppInterface::readProjectDoubleEntry( const QString &scope, const QString &key, double def ) const
{
  return mController ? mController->readProjectDoubleEntry( scope, key, def ) : def;
}

bool QfAppInterface::readProjectBoolEntry( const QString &scope, const QString &key, bool def ) const
{
  return mController ? mController->readProjectBoolEntry( scope, key, def ) : def;
}

bool QfAppInterface::print( const QString &layoutName )
{
  return mController ? mController->print( layoutName ) : false;
}

bool QfAppInterface::printAtlasFeatures( const QString &layoutName, const QList<long long> &featureIds )
{
  return mController ? mController->printAtlasFeatures( layoutName, featureIds ) : false;
}

void QfAppInterface::setScreenDimmerTimeout( int timeoutSeconds )
{
  if ( mController )
  {
    mController->setScreenDimmerTimeout( timeoutSeconds );
  }
}

void QfAppInterface::setupNetworkProxy() const
{
  QgsNetworkAccessManager::instance()->setupDefaultProxyAndCache();
}

QVariantMap QfAppInterface::availableLanguages() const
{
  QVariantMap languages;
  QDirIterator it( QStringLiteral( ":/i18n/" ), { QStringLiteral( "*.qm" ) }, QDir::Files );
  while ( it.hasNext() )
  {
    it.next();
    if ( it.fileName().startsWith( "qfield_" ) )
    {
      const qsizetype delimiter = it.fileName().indexOf( '.' );
      const QString languageCode = it.fileName().mid( 7, delimiter - 7 );
      const bool hasCoutryCode = languageCode.indexOf( '_' ) > -1;

      const QLocale locale( languageCode );
      QString displayName;
      if ( languageCode == QStringLiteral( "en" ) )
      {
        displayName = QStringLiteral( "english" );
      }
      else if ( locale.nativeLanguageName().isEmpty() )
      {
        displayName = QStringLiteral( "code (%1)" ).arg( languageCode );
      }
      else
      {
        displayName = locale.nativeLanguageName().toLower() + ( hasCoutryCode ? QStringLiteral( " / %1" ).arg( locale.nativeTerritoryName() ) : QString() );
      }

      languages.insert( languageCode, displayName );
    }
  }
  return languages;
}

void QfAppInterface::changeLanguage( const QString &languageCode )
{
  if ( !languageCode.isEmpty() && !availableLanguages().contains( languageCode ) )
  {
    qWarning() << "Language code" << languageCode << "is not available, ignoring language change request";
    return;
  }

  QTranslator *qfieldTranslator = QfTranslatorManager::instance()->qfieldTranslator();
  QTranslator *qtTranslator = QfTranslatorManager::instance()->qtTranslator();

  QCoreApplication::removeTranslator( qtTranslator );
  QCoreApplication::removeTranslator( qfieldTranslator );

  if ( !qfieldTranslator->load( QStringLiteral( "qfield_%1" ).arg( languageCode ), QStringLiteral( ":/i18n/" ), "_" ) )
  {
    qWarning() << "Failed to load QField translation for" << languageCode;
  }
  if ( !qtTranslator->load( QStringLiteral( "qt_%1" ).arg( languageCode ), QStringLiteral( ":/i18n/" ), "_" ) )
  {
    qWarning() << "Failed to load Qt translation for" << languageCode;
  }

  QCoreApplication::installTranslator( qtTranslator );
  QCoreApplication::installTranslator( qfieldTranslator );

  QSettings settings;
  settings.setValue( QStringLiteral( "/customLanguage" ), languageCode );

  if ( !languageCode.isEmpty() )
  {
    QLocale customLocale( languageCode );
    QLocale::setDefault( customLocale );
    QgsApplication::setTranslation( languageCode );
    QgsApplication::setLocale( QLocale() );
  }
  else
  {
    QLocale systemLocale = QLocale::system();
    QLocale::setDefault( systemLocale );
    QgsApplication::setTranslation( systemLocale.name() );
    QgsApplication::setLocale( systemLocale );
  }

  if ( mEngine )
  {
    mEngine->retranslate();
  }
}

bool QfAppInterface::isFileExtensionSupported( const QString &filename ) const
{
  const QFileInfo fi( filename );
  const QString suffix = fi.suffix().toLower();
  return SUPPORTED_PROJECT_EXTENSIONS.contains( suffix ) || SUPPORTED_VECTOR_EXTENSIONS.contains( suffix ) || SUPPORTED_RASTER_EXTENSIONS.contains( suffix );
}

void QfAppInterface::logMessage( const QString &message )
{
  QgsMessageLog::logMessage( message, QStringLiteral( "QField" ) );
}

void QfAppInterface::logRuntimeProfiler()
{
  QgsMessageLog::logMessage( QgsApplication::profiler()->asText(), QStringLiteral( "QField" ) );
}

void QfAppInterface::sendLog( const QString &message, const QString &cloudUser )
{
#if WITH_SENTRY
  sentry_wrapper::capture_event( message.toUtf8().constData(), cloudUser.toUtf8().constData() );
#endif
}

void QfAppInterface::initiateSentry() const
{
#if WITH_SENTRY
  sentry_wrapper::init();
#endif
}

void QfAppInterface::closeSentry() const
{
#if WITH_SENTRY
  sentry_wrapper::close();
#endif
}

void QfAppInterface::clearProject() const
{
  if ( mController )
  {
    mController->clearProject();
  }
}

void QfAppInterface::importUrl( const QString &url, const QString &title, bool loadOnImport )
{
  QString sanitizedUrl = url.trimmed();
  if ( sanitizedUrl.isEmpty() )
  {
    return;
  }

  if ( !sanitizedUrl.contains( QRegularExpression( "^([a-z][a-z0-9+\\-.]*):" ) ) )
  {
    // Prepend HTTPS when the URL scheme is missing instead of assured failure
    sanitizedUrl = QStringLiteral( "https://%1" ).arg( sanitizedUrl );
  }

  const QString applicationDirectory = QfPlatformUtilities::instance()->applicationDirectory();
  if ( applicationDirectory.isEmpty() )
  {
    return;
  }

  QgsNetworkAccessManager *manager = QgsNetworkAccessManager::instance();
  QNetworkRequest request( ( QUrl( sanitizedUrl ) ) );
  request.setAttribute( QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy );

  emit importTriggered( !title.isEmpty() ? title : request.url().fileName() );

  QNetworkReply *reply = manager->get( request );

  QTemporaryFile *temporaryFile = new QTemporaryFile( reply );
  temporaryFile->setFileTemplate( QStringLiteral( "%1/XXXXXXXXXXXX" ).arg( applicationDirectory ) );
  if ( !temporaryFile->open() )
  {
    reply->abort();
    return;
  }

  connect( reply, &QNetworkReply::downloadProgress, this, [this, reply, temporaryFile]( qint64 bytesReceived, qint64 bytesTotal ) {
    temporaryFile->write( reply->readAll() );
    if ( bytesTotal != 0 )
    {
      emit importProgress( static_cast<double>( bytesReceived ) / bytesTotal );
    }
  } );

  connect( reply, &QNetworkReply::finished, this, [this, url, reply, temporaryFile, title, loadOnImport]() {
    const int statusCode = reply->attribute( QNetworkRequest::HttpStatusCodeAttribute ).toInt();

    if ( statusCode >= 300 && statusCode < 400 )
    {
      QUrl redirectUrl = reply->attribute( QNetworkRequest::RedirectionTargetAttribute ).toUrl();
      if ( redirectUrl.isRelative() )
      {
        redirectUrl = reply->url().resolved( redirectUrl );
      }

      if ( redirectUrl.scheme() == QStringLiteral( "qfield" ) )
      {
        const QVariantMap actionDetails = QfUrlUtils::getActionDetails( redirectUrl.toString() );
        if ( actionDetails.value( QStringLiteral( "type" ) ).toString() == QStringLiteral( "local" ) )
        {
          redirectUrl = QUrl( actionDetails.value( QStringLiteral( "import" ) ).toString() );
        }
        else
        {
          redirectUrl = QUrl();
        }
      }

      if ( !redirectUrl.isEmpty() )
      {
        const bool isOriginalHttps = reply->url().scheme() == QStringLiteral( "https" );
        if ( !isOriginalHttps || redirectUrl.scheme() == QStringLiteral( "https" ) )
        {
          importUrl( redirectUrl.toString(), title, loadOnImport );
          return;
        }
      }

      emit importEnded();
      return;
    }

    if ( reply->error() == QNetworkReply::NoError )
    {
      QString fileName = reply->url().fileName();
      QString contentDisposition = reply->header( QNetworkRequest::ContentDispositionHeader ).toString();
      if ( !contentDisposition.isEmpty() )
      {
        QRegularExpression rx( QStringLiteral( "filename=\"?([^\";]*)\"?" ) );
        QRegularExpressionMatch match = rx.match( contentDisposition );
        if ( match.hasMatch() )
        {
          const QString contentDispositionFileName = QFileInfo( match.captured( 1 ) ).fileName().trimmed();
          if ( !contentDispositionFileName.isEmpty() )
          {
            fileName = contentDispositionFileName;
          }
        }
      }

      temporaryFile->write( reply->readAll() );
      temporaryFile->setAutoRemove( false );
      temporaryFile->close();
      importLocalFile( temporaryFile->fileName(), loadOnImport, fileName, url );
      return;
    }

    emit importEnded();
  } );
}

void QfAppInterface::importLocalFile( const QString &filePath, bool loadOnImport, const QString &fileName, const QString &originalUrl )
{
  const QString applicationDirectory = QfPlatformUtilities::instance()->applicationDirectory();
  if ( applicationDirectory.isEmpty() )
  {
    emit importEnded();
    return;
  }

  const QFileInfo fileInfo( !fileName.isEmpty() ? fileName : QFileInfo( filePath ).fileName() );
  const QString fileSuffix = fileInfo.suffix().toLower();
  const bool isProjectFile = fileSuffix == QLatin1String( "qgs" ) || fileSuffix == QLatin1String( "qgz" );

  QString importedFilePath = QStringLiteral( "%1/%2/%3" ).arg( applicationDirectory, isProjectFile ? QLatin1String( "Imported Projects" ) : QLatin1String( "Imported Datasets" ), fileInfo.fileName() );
  {
    int i = 0;
    while ( QFileInfo::exists( importedFilePath ) )
    {
      importedFilePath = QStringLiteral( "%1/%2/%3_%4.%5" ).arg( applicationDirectory, isProjectFile ? QLatin1String( "Imported Projects" ) : QLatin1String( "Imported Datasets" ), fileInfo.completeBaseName(), QString::number( ++i ), fileSuffix );
    }
  }
  QDir( QFileInfo( importedFilePath ).absolutePath() ).mkpath( "." );

  if ( !QFile::rename( filePath, importedFilePath ) )
  {
    emit importEnded();
    return;
  }

  if ( fileSuffix == QLatin1String( "zip" ) )
  {
    // Check if this is a compressed project and handle accordingly
    QStringList zipFiles = QgsZipUtils::files( importedFilePath );
    const bool isCompressedProject = std::find_if( zipFiles.begin(),
                                                   zipFiles.end(),
                                                   []( const QString &zipFile ) {
                                                     return zipFile.toLower().endsWith( QLatin1String( ".qgs" ) ) || zipFile.toLower().endsWith( QLatin1String( ".qgz" ) );
                                                   } )
                                     != zipFiles.end();
    if ( isCompressedProject )
    {
      QString zipDirectory = QStringLiteral( "%1/Imported Projects/%2" ).arg( applicationDirectory, fileInfo.baseName() );
      {
        int i = 0;
        while ( QFileInfo::exists( zipDirectory ) )
        {
          zipDirectory = QStringLiteral( "%1/Imported Projects/%2_%3" ).arg( applicationDirectory, fileInfo.baseName(), QString::number( ++i ) );
        }
      }
      QDir( zipDirectory ).mkpath( "." );

      if ( QfFileUtils::unzip( importedFilePath, zipDirectory, zipFiles, false ) )
      {
        // we need to close the project to safely flush the gpkg files and avoid file lock on Windows
        QDirIterator it( zipDirectory, { QStringLiteral( "*.qgs" ), QStringLiteral( "*.qgz" ) }, QDir::Filter::Files, QDirIterator::Subdirectories );
        QStringList projectFilePaths;
        while ( it.hasNext() )
        {
          projectFilePaths << it.nextFileInfo().absoluteFilePath();
        }

        // Project archive successfully imported
        QFile::remove( importedFilePath );
        emit importEnded( loadOnImport && projectFilePaths.size() == 1 ? projectFilePaths.at( 0 ) : zipDirectory, originalUrl );
        return;
      }
      else
      {
        // Broken project archive, bail out
        QFile::remove( importedFilePath );
        QDir dir( zipDirectory );
        dir.removeRecursively();
        emit importEnded();
        return;
      }
    }
  }

  // Dataset successfully imported
  const QFileInfo importedFileInfo( importedFilePath );
  emit importEnded( loadOnImport && isFileExtensionSupported( importedFilePath ) ? importedFileInfo.absoluteFilePath() : importedFileInfo.absolutePath(), originalUrl );
}
```


