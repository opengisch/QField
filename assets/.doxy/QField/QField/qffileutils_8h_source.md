

# File qffileutils.h

[**File List**](files.md) **>** [**core**](dir_aebb8dcc11953d78e620bbef0b9e2183.md) **>** [**utils**](dir_a8053b3d69cfefb2b2e6ec7bf9dd5c1a.md) **>** [**qffileutils.h**](qffileutils_8h.md)

[Go to the documentation of this file](qffileutils_8h.md)


```C++
/***************************************************************************
 qffileutils.h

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

#ifndef QFFILEUTILS_H
#define QFFILEUTILS_H

#include "qfield_core_export.h"

#include <QCryptographicHash>
#include <QObject>
#include <QVariantMap>
#include <qgis.h>
#include <qgsfeedback.h>

#define FILENAME_MAX_CHAR_LENGTH 255

class QfGnssPositionInformation;

class QFIELD_CORE_EXPORT QfFileUtils : public QObject
{
    Q_OBJECT

  public:
    explicit QfFileUtils( QObject *parent = nullptr );
    ~QfFileUtils() = default;

    Q_INVOKABLE static QString mimeTypeName( const QString &filePath );
    Q_INVOKABLE static bool isImageMimeTypeSupported( const QString &mimeType );
    Q_INVOKABLE static QString fileName( const QString &filePath, bool includeSuffix = true );
    Q_INVOKABLE static bool fileExists( const QString &filePath );
    Q_INVOKABLE static qint64 fileSize( const QString &filePath );
    Q_INVOKABLE static QString fileSuffix( const QString &filePath );
    Q_INVOKABLE static QString representFileSize( qint64 bytes, bool decimalRepresentation = false );
    Q_INVOKABLE static QString sanitizeFilePath( const QString &filePath, const QString &replacement = QLatin1String( "_" ) );
    Q_INVOKABLE static QString sanitizeFilePathPart( const QString &filePathPart, const QString &replacement = QLatin1String( "_" ) );
    Q_INVOKABLE static QString absolutePath( const QString &filePath );
    Q_INVOKABLE static QString nativeSeparatorsPath( const QString &filePath );

    Q_INVOKABLE static bool isWithinProjectDirectory( const QString &filePath );

    Q_INVOKABLE static bool copyFile( const QString &filePath, const QString &destinationFilePath, bool overwrite = false );

    Q_INVOKABLE static QByteArray readFileContent( const QString &filePath );

    Q_INVOKABLE static bool writeFileContent( const QString &filePath, const QByteArray &content );

    Q_INVOKABLE static QVariantMap getFileInfo( const QString &filePath, bool fetchContent = false );

    Q_INVOKABLE static void applyImageSettings( const QString &imagePath, int maximumSize, int compressionQuality = -1 );

    Q_INVOKABLE static void addImageMetadata( const QString &imagePath, const QfGnssPositionInformation &positionInformation );

    Q_INVOKABLE static void addImageStamp( const QString &imagePath, const QString &text, const QString &textFormat = QString(), Qgis::TextHorizontalAlignment horizontalAlignment = Qgis::TextHorizontalAlignment::Left, const QString &imageDecoration = QString() );

    static bool copyRecursively( const QString &sourceFolder, const QString &destFolder, QgsFeedback *feedback = nullptr, bool wipeDestFolder = true );

    Q_INVOKABLE static QByteArray fileChecksum( const QString &fileName, const QCryptographicHash::Algorithm hashAlgorithm );

    Q_INVOKABLE static QString fileEtag( const QString &fileName, int partSize = 8 * 1024 * 1024 );

    static bool unzip( const QString &zipFilename, const QString &dir, QStringList &files, bool checkConsistency );

    Q_INVOKABLE static QStringList safeUnzip( const QString &zipFilename, const QString &dir, bool checkConsistency );

    static bool zip( const QString &zipFilename, const QStringList &files, const QString &filesRoot, bool overwrite );

    Q_INVOKABLE static bool safeZip( const QString &zipFilename, const QStringList &files, const QString &filesRoot, bool overwrite );

    Q_INVOKABLE static bool isDeletable( const QString &filePath );

    Q_INVOKABLE static QVariantMap deleteFiles( const QStringList &filePaths );

    Q_INVOKABLE static QVariantMap deleteDirectory( const QString &path );

    static QSet<QString> sidecarFilesForPath( const QString &filePath );

  private:
    static int copyRecursivelyPrepare( const QString &sourceFolder, const QString &destFolder, QList<QPair<QString, QString>> &mapping );
};

#endif // QFFILEUTILS_H
```


