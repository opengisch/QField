

# File qffileutils.cpp

[**File List**](files.md) **>** [**core**](dir_aebb8dcc11953d78e620bbef0b9e2183.md) **>** [**utils**](dir_a8053b3d69cfefb2b2e6ec7bf9dd5c1a.md) **>** [**qffileutils.cpp**](qffileutils_8cpp.md)

[Go to the documentation of this file](qffileutils_8cpp.md)


```C++
/***************************************************************************
 qffileutils.cpp

 ---------------------
 begin                : 29.02.2020
 copyright            : (C) 2020 by david
 email                : david at opengis.ch
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#include "platforms/qfplatformutilities.h"
#include "qfcloudutils.h"
#include "qffileutils.h"
#include "qfgnsspositioninformation.h"
#include "qfprojectutils.h"
#include "qfsubtitlewriter.h"
#include "qgsmessagelog.h"

#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QMimeDatabase>
#include <QPainter>
#include <QPainterPath>
#include <QStandardPaths>
#include <qgis.h>
#include <qgsapplication.h>
#include <qgsexiftools.h>
#include <qgsfileutils.h>
#include <qgsimagecache.h>
#include <qgsproject.h>
#include <qgsrendercontext.h>
#include <qgssvgcache.h>
#include <qgstextformat.h>
#include <qgstextrenderer.h>

#include <filesystem>
#include <zip.h>
#include <zlib.h>

namespace fs = std::filesystem;

QfFileUtils::QfFileUtils( QObject *parent )
  : QObject( parent )
{
}

QString QfFileUtils::mimeTypeName( const QString &filePath )
{
  QMimeDatabase db;
  QMimeType mimeType = db.mimeTypeForFile( filePath );
  return mimeType.name();
}

bool QfFileUtils::isImageMimeTypeSupported( const QString &mimeType )
{
  return QImageReader::supportedMimeTypes().contains( mimeType.toLatin1() );
}

QString QfFileUtils::absolutePath( const QString &filePath )
{
  QFileInfo fileInfo( filePath );
  return fileInfo.absolutePath();
}

QString QfFileUtils::nativeSeparatorsPath( const QString &filePath )
{
  return QDir::toNativeSeparators( filePath );
}

QString QfFileUtils::fileName( const QString &filePath, bool includeSuffix )
{
  QFileInfo fileInfo( filePath );
  return includeSuffix ? fileInfo.fileName() : fileInfo.completeBaseName();
}

QString QfFileUtils::fileSuffix( const QString &filePath )
{
  QFileInfo fileInfo( filePath );
  return fileInfo.suffix();
}

bool QfFileUtils::fileExists( const QString &filePath )
{
  QFileInfo fileInfo( filePath );
  return ( fileInfo.exists() && fileInfo.isFile() );
}

qint64 QfFileUtils::fileSize( const QString &filePath )
{
  QFileInfo fileInfo( filePath );
  return fileInfo.exists() && fileInfo.isFile() ? fileInfo.size() : -1;
}

QString QfFileUtils::representFileSize( qint64 bytes, bool decimalRepresentation )
{
  QStringList list;
  list << QObject::tr( "KB" ) << QObject::tr( "MB" ) << QObject::tr( "GB" ) << QObject::tr( "TB" );

  QStringListIterator i( list );
  QString unit = QObject::tr( "B" );

  double fileSize = bytes;
  const double factor = decimalRepresentation ? 1000.0 : 1024.0;
  while ( fileSize >= factor && i.hasNext() )
  {
    fileSize /= factor;
    unit = i.next();
  }

  return QStringLiteral( "%1 %2" ).arg( QString::number( fileSize, 'f', bytes >= factor * 2 ? 2 : 0 ), unit );
}

QString QfFileUtils::sanitizeFilePath( const QString &filePath, const QString &replacement )
{
  QString sanitized = filePath;

  // replace multiple slashes
  sanitized.replace( QRegularExpression( "/+" ), QLatin1String( "/" ) );
  sanitized.replace( QRegularExpression( "[\\\\]+" ), QLatin1String( "\\" ) );
  // replace windows dives path with UNIX style path
  sanitized.replace( QRegularExpression( "^([a-zA-Z]):\\\\" ), QLatin1String( "/\\1/" ) );
  // replace windows slashes to UNIX slashes
  sanitized.replace( QLatin1String( "\\" ), QLatin1String( "/" ) );

  QStringList filePathParts;
  const QFileInfo fi( sanitized );
  const fs::path path = fi.filesystemFilePath();

  for ( const auto &partRaw : path )
  {
    const QString part = QString::fromUtf8( partRaw.string() );

    // we should not escape when the path starts with relative path single or double dot
    if ( part == QLatin1String( "." ) || part == QLatin1String( ".." ) )
    {
      filePathParts.append( part );
    }
    // we should not escape when the passed filePath is absolute path. However, `filesystemFilePath()` will return the first slash as a part.
    // In that case we add an empty string to the filePathParts, so we prevent double slash at the start of the string.
    else if ( part == QLatin1String( "/" ) )
    {
      filePathParts.append( QString() );
    }
    // in any other case we should escape all the characters in the string
    else
    {
      filePathParts.append( sanitizeFilePathPart( part, replacement ) );
    }
  }


  // we always convert to UNIX style paths
  sanitized = filePathParts.join( "/" );

  // if the resulting string is longer than max length, return empty string
  if ( sanitized.length() > FILENAME_MAX_CHAR_LENGTH )
  {
    return QString();
  }

  return sanitized;
}

QString QfFileUtils::sanitizeFilePathPart( const QString &filePathPart, const QString &replacement )
{
  QString sanitizedPart = filePathPart;

  sanitizedPart = sanitizedPart.trimmed();

  // Search for Windows invalid chars to be replaced
  const QRegularExpression invalidChars( QLatin1String( "([<>:\"/\\|\?*\\\\])" ) );
  sanitizedPart.replace( invalidChars, replacement );

  QFileInfo fi( sanitizedPart );

  // Avoid reserved filenames on Windows (CON, PRN, AUX, NUL, COM1-COM9, LPT1-LPT9)
  const QRegularExpression invalidWordsRegEx( QLatin1String( "^(COM[0-9]|CON|LPT[0-9]|NUL|PRN|AUX|com[0-9]|con|lpt[0-9]|nul|prn|aux)$" ) );
  const QRegularExpressionMatch invalidWordsMatch = invalidWordsRegEx.match( fi.completeBaseName() );

  if ( invalidWordsMatch.hasMatch() )
  {
    const QString invalidWordReplacement = QStringLiteral( "_" ).append( invalidWordsMatch.capturedTexts().first() );
    const QString suffix = fi.suffix();

    if ( suffix.isEmpty() )
    {
      sanitizedPart = invalidWordReplacement;
    }
    else
    {
      sanitizedPart = QStringLiteral( "%1.%2" ).arg( invalidWordReplacement, suffix );
    }
  }

  // Linux does not accept null char
  sanitizedPart.replace( QString( QChar( 0 ) ), replacement );

  // File paths shouldn't end with space or dot on Windows
  if ( sanitizedPart.endsWith( '.' ) )
  {
    sanitizedPart.chop( 1 );
    sanitizedPart.append( replacement );
  }

  return sanitizedPart;
}

bool QfFileUtils::copyRecursively( const QString &sourceFolder, const QString &destFolder, QgsFeedback *feedback, bool wipeDestFolder )
{
  // Remove the destination folder and its content if it already exists
  if ( wipeDestFolder )
  {
    QDir destDir( destFolder );
    if ( destDir.exists() )
    {
      bool success = destDir.removeRecursively();
      if ( !success )
      {
        qDebug() << QStringLiteral( "Failed to recursively delete directory %1" ).arg( destFolder );
        return false;
      }
    }
  }

  QList<QPair<QString, QString>> mapping;
  int fileCount = copyRecursivelyPrepare( sourceFolder, destFolder, mapping );

  int current = 0;
  for ( QPair<QString, QString> srcDestFilePair : std::as_const( mapping ) )
  {
    QString srcName = srcDestFilePair.first;
    QString destName = srcDestFilePair.second;

    QFileInfo destInfo( destName );
    if ( QFileInfo( srcName ).isDir() )
      continue;

    QDir destDir( destInfo.absoluteDir() );
    if ( !destDir.exists() )
    {
      destDir.mkpath( destDir.path() );
    }
    if ( QFile::exists( destName ) )
      QFile::remove( destName );

    bool success = QFile::copy( srcName, destName );
    if ( !success )
    {
      qDebug() << QStringLiteral( "Failed to write file %1" ).arg( destName );
      return false;
    }

    QFile( destName ).setPermissions( QFileDevice::ReadOwner | QFileDevice::WriteOwner );

    if ( feedback )
      feedback->setProgress( 100 * current / fileCount );

    ++current;
  }

  return true;
}

int QfFileUtils::copyRecursivelyPrepare( const QString &sourceFolder, const QString &destFolder, QList<QPair<QString, QString>> &mapping )
{
  QDir sourceDir( sourceFolder );

  if ( !sourceDir.exists() )
    return 0;

  int count = 0;

  QDirIterator dirIt( sourceDir, QDirIterator::Subdirectories );
  const qsizetype sfLength = sourceFolder.length();

  while ( dirIt.hasNext() )
  {
    QString filePath = dirIt.next();
    const QString relPath = filePath.mid( sfLength );
    if ( relPath.endsWith( QLatin1String( "/." ) ) || relPath.endsWith( QLatin1String( "/.." ) ) )
      continue;

    QString srcName = QDir::cleanPath( sourceFolder + QDir::separator() + relPath );
    QString destName = QDir::cleanPath( destFolder + QDir::separator() + relPath );

    mapping.append( qMakePair( srcName, destName ) );
    count += 1;
  }

  return count;
}


QByteArray QfFileUtils::fileChecksum( const QString &fileName, const QCryptographicHash::Algorithm hashAlgorithm )
{
  QFile f( fileName );

  if ( !f.open( QFile::ReadOnly ) )
    return QByteArray();

  QCryptographicHash hash( hashAlgorithm );

  if ( hash.addData( &f ) )
    return hash.result();

  return QByteArray();
}

QString QfFileUtils::fileEtag( const QString &fileName, int partSize )
{
  QFile f( fileName );
  if ( !f.open( QFile::ReadOnly ) )
    return QString();

  const qint64 fileSize = f.size();
  QCryptographicHash hash( QCryptographicHash::Md5 );
  if ( fileSize <= partSize )
  {
    if ( hash.addData( &f ) )
    {
      return hash.result().toHex();
    }
  }
  else
  {
    QByteArray md5SumsData;
    qint64 readSize = 0;
    while ( readSize < fileSize )
    {
      hash.addData( f.read( partSize ) );
      md5SumsData += hash.result();
      hash.reset();
      readSize += partSize;
    }
    hash.addData( md5SumsData );
    return QStringLiteral( "%1-%2" ).arg( hash.result().toHex() ).arg( readSize / partSize );
  }
  return QString();
}

void QfFileUtils::restrictImageSize( const QString &imagePath, int maximumWidthHeight )
{
  if ( !QFileInfo::exists( imagePath ) )
  {
    return;
  }

  QVariantMap metadata = QgsExifTools::readTags( imagePath );
  QImage img( imagePath );
  if ( !img.isNull() && ( img.width() > maximumWidthHeight || img.height() > maximumWidthHeight ) )
  {
    QImage scaledImage = img.width() > img.height()
                           ? img.scaledToWidth( maximumWidthHeight, Qt::SmoothTransformation )
                           : img.scaledToHeight( maximumWidthHeight, Qt::SmoothTransformation );
    scaledImage.save( imagePath, nullptr, 90 );

    for ( const QString &key : metadata.keys() )
    {
      QgsExifTools::tagImage( imagePath, key, metadata[key] );
    }
  }
}

void QfFileUtils::addImageMetadata( const QString &imagePath, const QfGnssPositionInformation &positionInformation )
{
  if ( !QFileInfo::exists( imagePath ) )
  {
    return;
  }

  QVariantMap metadata;
  if ( positionInformation.latitudeValid() && positionInformation.longitudeValid() )
  {
    metadata["Exif.GPSInfo.GPSLatitude"] = std::abs( positionInformation.latitude() );
    metadata["Exif.GPSInfo.GPSLatitudeRef"] = positionInformation.latitude() >= 0 ? "N" : "S";
    metadata["Exif.GPSInfo.GPSLongitude"] = std::abs( positionInformation.longitude() );
    metadata["Exif.GPSInfo.GPSLongitudeRef"] = positionInformation.longitude() >= 0 ? "E" : "W";
    if ( positionInformation.elevationValid() )
    {
      metadata["Exif.GPSInfo.GPSAltitude"] = std::abs( positionInformation.elevation() );
      metadata["Exif.GPSInfo.GPSAltitudeRef"] = positionInformation.elevation() >= 0 ? "1" : "0";
    }
  }
  if ( positionInformation.orientationValid() )
  {
    metadata["Exif.GPSInfo.GPSImgDirection"] = positionInformation.orientation();
    metadata["Exif.GPSInfo.GPSImgDirectionRef"] = "M";
  }
  if ( positionInformation.speedValid() )
  {
    metadata["Exif.GPSInfo.GPSSpeed"] = positionInformation.speed();
    metadata["Exif.GPSInfo.GPSSpeedRef"] = "K";
  }

  metadata["Exif.GPSInfo.GPSDateStamp"] = positionInformation.utcDateTime().date();
  metadata["Exif.GPSInfo.GPSTimeStamp"] = positionInformation.utcDateTime().time();

  metadata["Exif.GPSInfo.GPSSatellites"] = QString::number( positionInformation.satellitesUsed() ).rightJustified( 2, '0' );

  metadata["Exif.Image.Make"] = QStringLiteral( "QField" );
  metadata["Xmp.tiff.Make"] = QStringLiteral( "QField" );

  for ( const QString &key : metadata.keys() )
  {
    QgsExifTools::tagImage( imagePath, key, metadata[key] );
  }
}

void QfFileUtils::addImageStamp( const QString &imagePath, const QString &text, const QString &textFormat, Qgis::TextHorizontalAlignment horizontalAlignment, const QString &imageDecoration )
{
  if ( !QFileInfo::exists( imagePath ) || text.isEmpty() )
  {
    return;
  }

  QgsReadWriteContext readWriteContent;
  readWriteContent.setPathResolver( QgsProject::instance()->pathResolver() );
  QVariantMap metadata = QgsExifTools::readTags( imagePath );
  QImageReader imageReader( imagePath );
  imageReader.setAutoTransform( true );
  QImage img = imageReader.read();
  if ( !img.isNull() )
  {
    QPainter painter( &img );
    painter.setRenderHint( QPainter::Antialiasing );
    QgsRenderContext context = QgsRenderContext::fromQPainter( &painter );
    QgsTextFormat format;
    if ( !textFormat.isEmpty() )
    {
      QDomDocument document = QDomDocument();
      document.setContent( textFormat );
      format.readXml( document.documentElement(), readWriteContent );
    }
    else
    {
      QFont font = painter.font();
      font.setPixelSize( std::min( img.width(), img.height() ) / 40 );
      font.setBold( true );
      format.setFont( font );
      format.setSize( font.pixelSize() );
      format.setSizeUnit( Qgis::RenderUnit::Pixels );
      format.setColor( Qt::white );
      format.buffer().setColor( Qt::black );
      format.buffer().setSize( 2 );
      format.buffer().setSizeUnit( Qgis::RenderUnit::Pixels );
      format.buffer().setEnabled( true );
    }

    if ( format.sizeUnit() == Qgis::RenderUnit::Percentage )
    {
      format.setSize( std::min( img.width(), img.height() ) * format.size() / 100 );
      format.setSizeUnit( Qgis::RenderUnit::Pixels );
    }

    if ( !imageDecoration.isEmpty() )
    {
      const bool isEmbedded = imageDecoration.startsWith( QLatin1String( "base64:" ), Qt::CaseInsensitive );
      const bool isRemote = imageDecoration.startsWith( QLatin1String( "http" ), Qt::CaseInsensitive );
      const QString decorationSource = ( isEmbedded || isRemote )
                                         ? imageDecoration
                                         : QgsProject::instance()->pathResolver().readPath( imageDecoration );

      if ( isEmbedded || isRemote || QFileInfo::exists( decorationSource ) )
      {
        const double lineHeight = context.convertFromPainterUnits( format.size(), format.sizeUnit() );

        bool isRaster = true;
        if ( isEmbedded )
        {
          const QByteArray decoded = QByteArray::fromBase64( decorationSource.mid( 7 ).toUtf8() );
          isRaster = QMimeDatabase().mimeTypeForData( decoded ).name() != QLatin1String( "image/svg+xml" );
        }
        else
        {
          isRaster = QFileInfo( decorationSource ).suffix().toLower() != QStringLiteral( "svg" );
        }

        bool fitsInCache = false;
        if ( isRaster )
        {
          const QSizeF decorationOriginalSize = QgsApplication::instance()->imageCache()->originalSize( decorationSource, true );
          const double decorationHeight = std::min( std::min( decorationOriginalSize.height(), img.height() / 6.0 ), lineHeight * 10.0 );
          const double decorationWidth = decorationOriginalSize.width() * decorationHeight / decorationOriginalSize.height();
          QImage decorationImage = QgsApplication::instance()->imageCache()->pathAsImage( decorationSource, QSize( decorationWidth, decorationHeight ), true, 1, fitsInCache, true );
          switch ( horizontalAlignment )
          {
            case Qgis::TextHorizontalAlignment::Left:
            case Qgis::TextHorizontalAlignment::Justify:
              painter.drawImage( QRectF( 10, 10, decorationWidth, decorationHeight ), decorationImage );
              break;
            case Qgis::TextHorizontalAlignment::Center:
              painter.drawImage( QRectF( img.size().width() / 2 - decorationWidth / 2, 10, decorationWidth, decorationHeight ), decorationImage );
              break;
            case Qgis::TextHorizontalAlignment::Right:
              painter.drawImage( QRectF( img.size().width() - decorationWidth - 10, 10, decorationWidth, decorationHeight ), decorationImage );
              break;
          }
        }
        else
        {
          const QSizeF decorationOriginalSize = QgsApplication::instance()->svgCache()->svgViewboxSize( decorationSource, 100, QColor( 0, 0, 0 ), QColor( 255, 0, 0 ), 10, 1, 0, true );
          const double decorationHeight = std::min( img.height() / 6.0, lineHeight * 10.0 );
          const double decorationWidth = decorationOriginalSize.width() * decorationHeight / decorationOriginalSize.height();
          QPicture decorationPicture = QgsApplication::instance()->svgCache()->svgAsPicture( decorationSource, decorationWidth, QColor(), QColor(), 1.0, 1, fitsInCache, 0, true );
          switch ( horizontalAlignment )
          {
            case Qgis::TextHorizontalAlignment::Left:
            case Qgis::TextHorizontalAlignment::Justify:
              painter.drawPicture( 10 + decorationWidth / 2, 10 + decorationHeight / 2, decorationPicture );
              break;
            case Qgis::TextHorizontalAlignment::Center:
              painter.drawPicture( img.size().width() / 2, 10 + decorationHeight / 2, decorationPicture );
              break;
            case Qgis::TextHorizontalAlignment::Right:
              painter.drawPicture( img.size().width() - 10 - decorationWidth / 2, 10 + decorationHeight / 2, decorationPicture );
              break;
          }
        }
      }
    }

    const double textHeight = QgsTextRenderer::textHeight( context, format, text.split( QStringLiteral( "\n" ) ), Qgis::TextLayoutMode::Rectangle, nullptr, Qgis::TextRendererFlag::WrapLines, img.width() - 20 );
    QgsTextRenderer::drawText( QRectF( 10, img.height() - textHeight - 20, img.width() - 20, img.height() - 20 ), 0, horizontalAlignment, text.split( QStringLiteral( "\n" ) ), context, format, true, Qgis::TextVerticalAlignment::Top, Qgis::TextRendererFlag::WrapLines );

    img.save( imagePath, nullptr, 90 );

    for ( const QString &key : metadata.keys() )
    {
      if ( key == QLatin1String( "Exif.Image.Orientation" ) )
      {
        // The rotation transform already happened when we loaded the image, skip the tag
        continue;
      }
      QgsExifTools::tagImage( imagePath, key, metadata[key] );
    }
  }
}

bool QfFileUtils::isWithinProjectDirectory( const QString &filePath )
{
  // Get the project instance
  QgsProject *project = QgsProject::instance();
  if ( !project || project->fileName().isEmpty() )
    return false;

  QFileInfo projectFileInfo( project->fileName() );
  if ( !projectFileInfo.exists() )
    return false;

  // Get the canonical path for the project directory
  QString projectDirCanonical = QFileInfo( projectFileInfo.dir().absolutePath() ).canonicalFilePath();
  if ( projectDirCanonical.isEmpty() )
  {
    // Fallback to absolutePath() if canonicalFilePath() is empty
    projectDirCanonical = QFileInfo( projectFileInfo.dir().absolutePath() ).absoluteFilePath();
    if ( projectDirCanonical.isEmpty() )
      return false;
  }

  // Get target file info and its canonical path
  QFileInfo targetInfo( filePath );
  QString targetCanonical;

  if ( targetInfo.exists() || targetInfo.isSymLink() )
  {
    targetCanonical = targetInfo.canonicalFilePath();
    if ( targetCanonical.isEmpty() )
    {
      targetCanonical = targetInfo.absoluteFilePath();
    }
  }
  else
  {
    // Walk up the directory tree until we find an existing parent
    QDir dir = targetInfo.dir();
    QStringList pendingSegments;

    while ( !dir.exists() && dir.cdUp() )
    {
      pendingSegments.prepend( QFileInfo( dir.path() ).fileName() );
    }

    QString existingCanonical = QFileInfo( dir.path() ).canonicalFilePath();
    if ( existingCanonical.isEmpty() )
    {
      existingCanonical = QFileInfo( dir.path() ).absoluteFilePath();
      if ( existingCanonical.isEmpty() )
        return false;
    }

    // Rebuild the target path from existing directories
    QDir rebuiltDir( existingCanonical );
    for ( const QString &segment : pendingSegments )
    {
      //cppcheck-suppress ignoredReturnValue
      ( void ) rebuiltDir.cd( segment );
    }

    targetCanonical = rebuiltDir.absoluteFilePath( targetInfo.fileName() );
  }

  // Normalize path separators
  projectDirCanonical = QDir::fromNativeSeparators( projectDirCanonical );
  targetCanonical = QDir::fromNativeSeparators( targetCanonical );

  // Normalize paths for Windows (case-insensitive check)
#ifdef Q_OS_WIN
  projectDirCanonical = projectDirCanonical.toLower();
  targetCanonical = targetCanonical.toLower();
#endif

  // Check if the target path is equal to or within the project directory
  bool result = targetCanonical == projectDirCanonical || targetCanonical.startsWith( projectDirCanonical + "/" );

  return result;
}

bool QfFileUtils::copyFile( const QString &filePath, const QString &destinationFilePath, bool overwrite )
{
  if ( !isWithinProjectDirectory( filePath ) || !isWithinProjectDirectory( destinationFilePath ) )
  {
    return false;
  }

  if ( !QFileInfo::exists( filePath ) )
  {
    return false;
  }

  QFileInfo fi( destinationFilePath );
  QDir dir( fi.absolutePath() );
  if ( !dir.exists() && !dir.mkpath( "." ) )
  {
    return false;
  }

  if ( QFileInfo::exists( destinationFilePath ) && ( !overwrite || !QFile::remove( destinationFilePath ) ) )
  {
    return false;
  }

  return QFile::copy( filePath, destinationFilePath );
}

QByteArray QfFileUtils::readFileContent( const QString &filePath )
{
  QByteArray content;

  if ( !isWithinProjectDirectory( filePath ) )
  {
    qWarning() << QStringLiteral( "Security warning: Attempted to read file outside project directory: %1" ).arg( filePath );
    return QByteArray();
  }

  QFile file( filePath );

  if ( file.exists() )
  {
    if ( file.open( QIODevice::ReadOnly ) )
    {
      content = file.readAll();
      file.close();
    }
    else
    {
      qDebug() << QStringLiteral( "Failed to read file content: %1" ).arg( file.errorString() );
    }
  }
  else
  {
    qDebug() << QStringLiteral( "File does not exist: %1" ).arg( filePath );
  }

  return content;
}

bool QfFileUtils::writeFileContent( const QString &filePath, const QByteArray &content )
{
  if ( !isWithinProjectDirectory( filePath ) )
  {
    qWarning() << QStringLiteral( "Security warning: Attempted to write file outside project directory: %1" ).arg( filePath );
    return false;
  }

  QFile file( filePath );
  QFileInfo fileInfo( filePath );
  QDir directory = fileInfo.dir();

  if ( !directory.exists() )
  {
    if ( !directory.mkpath( "." ) )
    {
      qDebug() << QStringLiteral( "Failed to create directory for file: %1. This may be due to permission restrictions." ).arg( filePath );
      return false;
    }
  }

  if ( file.open( QIODevice::WriteOnly ) )
  {
    qint64 bytesWritten = file.write( content );
    file.close();

    if ( bytesWritten != content.size() )
    {
      qDebug() << QStringLiteral( "Failed to write all data to file: %1" ).arg( filePath );
      return false;
    }

    return true;
  }
  else
  {
    QString errorMsg = file.errorString();
    if ( file.error() == QFile::PermissionsError )
    {
      errorMsg += QStringLiteral( " - This may be due to platform security restrictions." );
    }
    qDebug() << QStringLiteral( "Failed to open file for writing: %1" ).arg( errorMsg );
    return false;
  }
}

QVariantMap QfFileUtils::getFileInfo( const QString &filePath, bool fetchContent )
{
  QVariantMap info;

  // Initialize all possible keys with empty defaults
  info["exists"] = false;
  info["error"] = "";
  info["fileName"] = "";
  info["filePath"] = "";
  info["fileSize"] = 0;
  info["lastModified"] = QDateTime();
  info["suffix"] = "";
  info["mimeType"] = "";
  info["md5"] = "";
  info["md5Error"] = "";
  info["content"] = QByteArray();
  info["readable"] = false;
  info["readError"] = "";

  if ( !isWithinProjectDirectory( filePath ) )
  {
    qWarning() << QStringLiteral( "Security warning: Attempted to access file info outside project directory: %1" ).arg( filePath );
    info["error"] = QStringLiteral( "Access denied: File is outside the current project directory" );
    return info;
  }

  QFileInfo fileInfo( filePath );
  QFile file( filePath );

  if ( fileInfo.exists() )
  {
    info["exists"] = true;
    info["fileName"] = fileInfo.fileName();
    info["filePath"] = fileInfo.absoluteFilePath();
    info["fileSize"] = fileInfo.size();
    info["lastModified"] = fileInfo.lastModified();
    info["suffix"] = fileInfo.suffix();

    QMimeDatabase db;
    info["mimeType"] = db.mimeTypeForFile( filePath ).name();

    QByteArray md5Hash = fileChecksum( filePath, QCryptographicHash::Md5 );
    if ( !md5Hash.isEmpty() )
    {
      info["md5"] = md5Hash.toHex();
    }
    else
    {
      info["md5Error"] = QStringLiteral( "Could not calculate MD5 hash - possibly due to permission restrictions" );
    }

    if ( file.open( QIODevice::ReadOnly ) )
    {
      file.close();
      info["readable"] = true;

      if ( fetchContent )
      {
        QByteArray content = readFileContent( filePath );

        if ( !content.isEmpty() || fileInfo.size() == 0 )
        {
          info["content"] = content;
        }
        else
        {
          info["readError"] = QStringLiteral( "Failed to read file content" );
        }
      }
    }
    else
    {
      info["readable"] = false;
      info["readError"] = file.errorString();

      if ( file.error() == QFile::PermissionsError )
      {
        info["readError"] = info["readError"].toString() + QStringLiteral( " - This may be due to platform security restrictions" );
      }
    }
  }

  return info;
}

bool QfFileUtils::unzip( const QString &zipFilename, const QString &dir, QStringList &files, bool checkConsistency )
{
  files.clear();

  if ( !QFileInfo::exists( zipFilename ) )
  {
    QgsMessageLog::logMessage( QObject::tr( "Error zip file does not exist: '%1'" ).arg( zipFilename ) );
    return false;
  }
  else if ( zipFilename.isEmpty() )
  {
    QgsMessageLog::logMessage( QObject::tr( "Error zip filename is empty" ) );
    return false;
  }
  else if ( !QDir( dir ).exists( dir ) )
  {
    QgsMessageLog::logMessage( QObject::tr( "Error output dir does not exist: '%1'" ).arg( dir ) );
    return false;
  }
  else if ( !QFileInfo( dir ).isDir() )
  {
    QgsMessageLog::logMessage( QObject::tr( "Error output dir is not a directory: '%1'" ).arg( dir ) );
    return false;
  }
  else if ( !QFileInfo( dir ).isWritable() )
  {
    QgsMessageLog::logMessage( QObject::tr( "Error output dir is not writable: '%1'" ).arg( dir ) );
    return false;
  }

  int rc = 0;
  const QByteArray fileNamePtr = zipFilename.toUtf8();
  struct zip *z = zip_open( fileNamePtr.constData(), checkConsistency ? ZIP_CHECKCONS : 0, &rc );

  if ( rc == ZIP_ER_OK && z )
  {
    const long long count = zip_get_num_entries( z, ZIP_FL_UNCHANGED );
    if ( count != -1 )
    {
      struct zip_stat stat;

      for ( int i = 0; i < count; i++ )
      {
        zip_stat_index( z, i, 0, &stat );
        const size_t len = stat.size;

        struct zip_file *file = zip_fopen_index( z, i, 0 );
        const std::unique_ptr<char[]> buf( new char[len] );
        if ( zip_fread( file, buf.get(), len ) != -1 )
        {
          const QString fileName( stat.name );
          if ( fileName.endsWith( "/" ) )
          {
            continue;
          }

          const QFileInfo newFile( QDir( dir ), fileName );

          if ( !QString( QDir::cleanPath( newFile.absolutePath() ) + QStringLiteral( "/" ) ).startsWith( QDir( dir ).absolutePath() + QStringLiteral( "/" ) ) )
          {
            QgsMessageLog::logMessage( QObject::tr( "Skipped file %1 outside of the directory %2" ).arg( newFile.absoluteFilePath(), QDir( dir ).absolutePath() ) );
            continue;
          }

          // Create path for a new file if it does not exist.
          if ( !newFile.absoluteDir().exists() )
          {
            if ( !QDir( dir ).mkpath( newFile.absolutePath() ) )
              QgsMessageLog::logMessage( QObject::tr( "Failed to create a subdirectory %1/%2" ).arg( dir ).arg( fileName ) );
          }

          QFile outFile( newFile.absoluteFilePath() );
          if ( !outFile.open( QIODevice::WriteOnly | QIODevice::Truncate ) )
          {
            QgsMessageLog::logMessage( QObject::tr( "Could not write to %1" ).arg( newFile.absoluteFilePath() ) );
          }
          else
          {
            outFile.write( buf.get(), len );
          }
          zip_fclose( file );
          files.append( newFile.absoluteFilePath() );
        }
        else
        {
          zip_fclose( file );
          QgsMessageLog::logMessage( QObject::tr( "Error reading file: '%1'" ).arg( zip_strerror( z ) ) );
          return false;
        }
      }
    }
    else
    {
      zip_close( z );
      QgsMessageLog::logMessage( QObject::tr( "Error getting files: '%1'" ).arg( zip_strerror( z ) ) );
      return false;
    }

    zip_close( z );
  }
  else
  {
    QgsMessageLog::logMessage( QObject::tr( "Error opening zip archive: '%1' (Error code: %2)" ).arg( z ? zip_strerror( z ) : zipFilename ).arg( rc ) );
    return false;
  }

  return true;
}

bool QfFileUtils::zip( const QString &zipFilename, const QStringList &files, const QString &filesRoot, bool overwrite )
{
  if ( zipFilename.isEmpty() )
  {
    QgsMessageLog::logMessage( QObject::tr( "Error zip filename is empty" ) );
    return false;
  }

  QDir filesRootDir( filesRoot );

  int rc = 0;
  const QByteArray zipFileNamePtr = zipFilename.toUtf8();
  struct zip *z = zip_open( zipFileNamePtr.constData(), overwrite ? ( ZIP_CREATE | ZIP_TRUNCATE ) : ZIP_CREATE, &rc );

  if ( rc == ZIP_ER_OK && z )
  {
    for ( const auto &file : files )
    {
      const QFileInfo fileInfo( file );
      if ( !fileInfo.exists() )
      {
        QgsMessageLog::logMessage( QObject::tr( "Error input file does not exist: '%1'" ).arg( file ) );
        zip_close( z );
        return false;
      }

      QString relativeFileName = fileInfo.fileName();
      if ( !filesRoot.isEmpty() )
      {
        QString relativeFilePath = filesRootDir.relativeFilePath( fileInfo.absoluteFilePath() );
        if ( !relativeFilePath.startsWith( QStringLiteral( ".." ) ) )
        {
          relativeFileName = relativeFilePath;
        }
      }

      const QByteArray fileNamePtr = file.toUtf8();
      zip_source *src = zip_source_file( z, fileNamePtr.constData(), 0, 0 );
      if ( src )
      {
        const QByteArray fileInfoPtr = relativeFileName.toUtf8();
#if LIBZIP_VERSION_MAJOR < 1
        rc = ( int ) zip_add( z, fileInfoPtr.constData(), src );
#else
        rc = ( int ) zip_file_add( z, fileInfoPtr.constData(), src, 0 );
#endif
        if ( rc == -1 )
        {
          QgsMessageLog::logMessage( QObject::tr( "Error adding file '%1': %2" ).arg( file, zip_strerror( z ) ) );
          zip_close( z );
          return false;
        }
      }
      else
      {
        QgsMessageLog::logMessage( QObject::tr( "Error creating data source '%1': %2" ).arg( file, zip_strerror( z ) ) );
        zip_close( z );
        return false;
      }
    }

    zip_close( z );
  }
  else
  {
    QgsMessageLog::logMessage( QObject::tr( "Error creating zip archive '%1': %2" ).arg( zipFilename, z ? zip_strerror( z ) : zipFilename ) );
    return false;
  }

  return true;
}

QStringList QfFileUtils::safeUnzip( const QString &zipFilename, const QString &dir, bool checkConsistency )
{
  QStringList files;
  if ( isWithinProjectDirectory( zipFilename ) && isWithinProjectDirectory( dir ) )
  {
    unzip( zipFilename, dir, files, checkConsistency );
  }
  return files;
}

bool QfFileUtils::safeZip( const QString &zipFilename, const QStringList &files, const QString &filesRoot, bool overwrite )
{
  if ( !isWithinProjectDirectory( zipFilename ) )
  {
    return false;
  }

  if ( files.isEmpty() || std::any_of( files.begin(), files.end(), []( const QString &file ) { return !isWithinProjectDirectory( file ); } ) )
  {
    return false;
  }

  return zip( zipFilename, files, filesRoot, overwrite );
}

bool QfFileUtils::isDeletable( const QString &filePath )
{
  const QFileInfo fileInfo( filePath );
  if ( !fileInfo.exists() )
  {
    return false;
  }

  const QString canonicalFilePath = fileInfo.canonicalFilePath();
  const bool isWithinProjectDirectoryCheck = isWithinProjectDirectory( filePath );

  if ( !isWithinProjectDirectoryCheck )
  {
    // Collect all allowed directories
    QStringList allowedDirectories;

    const QString appDataDir = QFileInfo( QfPlatformUtilities::instance()->applicationDirectory() ).canonicalFilePath();
    if ( !appDataDir.isEmpty() )
    {
      allowedDirectories << appDataDir;
    }

    const QString cloudDataDir = QFileInfo( QfCloudUtils::localCloudDirectory() ).canonicalFilePath();
    if ( !cloudDataDir.isEmpty() )
    {
      allowedDirectories << cloudDataDir;
    }

    const QStringList extraDirs = QfPlatformUtilities::instance()->additionalApplicationDirectories();
    for ( const QString &dir : extraDirs )
    {
      if ( !dir.isEmpty() )
      {
        const QString canonicalDir = QFileInfo( dir ).canonicalFilePath();
        if ( !canonicalDir.isEmpty() )
        {
          allowedDirectories << canonicalDir;
        }
      }
    }

    // Check if file is inside any of the allowed directories
    const bool isInsideAllowedDir = std::any_of( allowedDirectories.begin(), allowedDirectories.end(), [&canonicalFilePath]( const QString &dir ) {
      return canonicalFilePath.startsWith( dir );
    } );

    if ( !isInsideAllowedDir )
    {
      return false;
    }
  }

  if ( fileInfo.isDir() )
  {
    static const QStringList userManagedRoots = {
      QStringLiteral( "Imported Projects" ),
      QStringLiteral( "Imported Datasets" ),
      QStringLiteral( "Created Projects" ) };

    QStringList appRoots;
    appRoots << QfPlatformUtilities::instance()->applicationDirectory();
    appRoots << QfPlatformUtilities::instance()->additionalApplicationDirectories();
    appRoots.erase( std::remove_if( appRoots.begin(), appRoots.end(), []( const QString &appRoot ) {
                      return appRoot.isEmpty();
                    } ),
                    appRoots.end() );

    if ( appRoots.isEmpty() )
    {
      return false;
    }

    const QString parentCanonicalPath = QFileInfo( fileInfo.absolutePath() ).canonicalFilePath();
    return std::any_of( appRoots.cbegin(), appRoots.cend(), [&parentCanonicalPath]( const QString &appRoot ) {
      return std::any_of( userManagedRoots.cbegin(), userManagedRoots.cend(), [&appRoot, &parentCanonicalPath]( const QString &subDir ) {
        const QString canonicalRoot = QFileInfo( QStringLiteral( "%1/%2" ).arg( appRoot, subDir ) ).canonicalFilePath();
        return !canonicalRoot.isEmpty() && parentCanonicalPath == canonicalRoot;
      } );
    } );
  }

  if ( !fileInfo.isFile() )
  {
    return false;
  }

  if ( isWithinProjectDirectoryCheck )
  {
    const QString projectFileName = QgsProject::instance()->fileName();
    QFileInfo fi( projectFileName );
    const QDir projectDir = fi.absoluteDir();
    const QStringList prohibitedProjectFiles = {
      fi.fileName(),                                           // project file (.qgz, .qgs)
      QStringLiteral( "%1.qml" ).arg( fi.completeBaseName() ), // project plugin
      QStringLiteral( "deltafile.json" )                       // project local changes
    };
    if ( std::any_of( prohibitedProjectFiles.begin(), prohibitedProjectFiles.end(), [&projectDir, &fileInfo]( const QString &prohibitedProjectFile ) {
           return projectDir.absoluteFilePath( prohibitedProjectFile ) == fileInfo.absoluteFilePath();
         } ) )
    {
      return false;
    }

    if ( QfProjectUtils::isLayerDataset( QgsProject::instance(), fileInfo.absoluteFilePath() ) )
    {
      return false;
    }
  }

  return true;
}

QVariantMap QfFileUtils::deleteFiles( const QStringList &filePaths )
{
  QVariantMap results;

  for ( const QString &filePath : filePaths )
  {
    if ( !isDeletable( filePath ) )
    {
      QgsMessageLog::logMessage( QObject::tr( "Cannot delete file (not allowed): %1" ).arg( filePath ), QString(), Qgis::MessageLevel::Warning );
      results[filePath] = false;
      continue;
    }

    const QFileInfo fileInfo( filePath );
    const QString canonicalPath = fileInfo.canonicalFilePath();

    if ( !QFileInfo::exists( canonicalPath ) )
    {
      QgsMessageLog::logMessage( QObject::tr( "File does not exist: %1" ).arg( filePath ), QString(), Qgis::MessageLevel::Warning );
      results[filePath] = false;
      continue;
    }

    QStringList accompanyingSidecarFilePaths;
    if ( fileInfo.isFile() )
    {
      const QSet<QString> sidecarFiles = sidecarFilesForPath( canonicalPath );
      for ( const QString &sidecarFile : sidecarFiles )
      {
        if ( isDeletable( sidecarFile ) )
        {
          accompanyingSidecarFilePaths << sidecarFile;
        }
      }
    }

    bool success = false;
    if ( fileInfo.isDir() )
    {
      QDir dir( canonicalPath );
      success = dir.removeRecursively();
      if ( !success )
      {
        QgsMessageLog::logMessage( QObject::tr( "Failed to delete directory: %1" ).arg( filePath ), QString(), Qgis::MessageLevel::Warning );
      }
    }
    else
    {
      QFile file( canonicalPath );
      success = file.remove();
      if ( !success )
      {
        QgsMessageLog::logMessage( QObject::tr( "Failed to delete file: %1 - %2" ).arg( filePath, file.errorString() ), QString(), Qgis::MessageLevel::Warning );
      }
    }

    if ( success )
    {
      for ( const QString &sidecarFilePath : std::as_const( accompanyingSidecarFilePaths ) )
      {
        QFile sidecarFile( sidecarFilePath );
        if ( !sidecarFile.remove() )
        {
          QgsMessageLog::logMessage( QObject::tr( "Failed to delete sidecar file: %1 - %2" ).arg( sidecarFilePath, sidecarFile.errorString() ), QString(), Qgis::MessageLevel::Warning );
        }
      }
    }

    results[filePath] = success;
  }

  return results;
}

QVariantMap QfFileUtils::deleteDirectory( const QString &path )
{
  QVariantMap results;
  if ( !isWithinProjectDirectory( path ) )
  {
    return results;
  }

  QStringList filePaths;
  QDirIterator dirIterator( path, QDir::Files, QDirIterator::Subdirectories );
  while ( dirIterator.hasNext() )
  {
    filePaths << dirIterator.next();
  }

  results = deleteFiles( filePaths );
  if ( !results.values().contains( false ) )
  {
    QDir dir( path );
    dir.removeRecursively();
  }

  return results;
}

QSet<QString> QfFileUtils::sidecarFilesForPath( const QString &filePath )
{
  if ( filePath.isEmpty() )
  {
    return QSet<QString>();
  }

  QSet<QString> sidecarFiles = QgsFileUtils::sidecarFilesForPath( filePath );

  if ( mimeTypeName( filePath ).startsWith( QLatin1String( "video/" ) ) )
  {
    const QString subtitleFilePath = QfSubtitleWriter::subtitleFilePath( filePath );
    if ( !subtitleFilePath.isEmpty() && QFileInfo::exists( subtitleFilePath ) )
    {
      sidecarFiles << subtitleFilePath;
    }
  }

  return sidecarFiles;
}
```


