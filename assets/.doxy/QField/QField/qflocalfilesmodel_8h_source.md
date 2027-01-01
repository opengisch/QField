

# File qflocalfilesmodel.h

[**File List**](files.md) **>** [**gui**](dir_99d0482cf009f9d97a0877749b817f19.md) **>** [**qflocalfilesmodel.h**](qflocalfilesmodel_8h.md)

[Go to the documentation of this file](qflocalfilesmodel_8h.md)


```C++
/***************************************************************************
  qflocalfilesmodel.h

 ---------------------
 begin                : 17.05.2022
 copyright            : (C) 2022 by Mathieu Pellerin
 email                : mathieu at opengis dot ch
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/
#ifndef QFLOCALFILESMODEL_H
#define QFLOCALFILESMODEL_H

#include "qfcloudattachmentswatcher.h"
#include "qfcloudconnection.h"

#include <QAbstractListModel>
#include <QPointer>

class QfLocalFileItem;

class QfLocalFilesModel : public QAbstractListModel
{
    Q_OBJECT

    Q_PROPERTY( QString currentTitle READ currentTitle NOTIFY currentPathChanged )
    Q_PROPERTY( QString currentPath READ currentPath WRITE setCurrentPath NOTIFY currentPathChanged )
    Q_PROPERTY( int currentDepth READ currentDepth NOTIFY currentPathChanged )
    Q_PROPERTY( bool isDeletedAllowedInCurrentPath READ isDeletedAllowedInCurrentPath NOTIFY currentPathChanged )
    Q_PROPERTY( bool inSelectionMode READ inSelectionMode WRITE setInSelectionMode NOTIFY inSelectionModeChanged )
    Q_PROPERTY( int selectedCount READ selectedCount NOTIFY selectionDetailsChanged )
    Q_PROPERTY( qint64 selectedSize READ selectedSize NOTIFY selectionDetailsChanged )
    Q_PROPERTY( QfCloudConnection *cloudConnection READ cloudConnection WRITE setCloudConnection NOTIFY cloudConnectionChanged )
    Q_PROPERTY( bool isFetchingCloudStatus READ isFetchingCloudStatus NOTIFY isFetchingCloudStatusChanged )

  public:
    enum ItemMetaType
    {
      Favorite,
      Folder,
      File,
      Project,
      Dataset,
    };
    Q_ENUM( ItemMetaType )

    enum ItemType
    {
      ApplicationFolder,
      QfExternalStorage,
      SimpleFolder,
      ProjectFile,
      VectorDataset,
      RasterDataset,
      OtherFile,
    };
    Q_ENUM( ItemType )

    
    enum CloudStatus
    {
      Unknown,      
      LocalOnly,    
      Synchronized, 
      Divergent,    
      UploadQueued, 
    };
    Q_ENUM( CloudStatus )

    enum Role
    {
      ItemMetaTypeRole = Qt::UserRole,
      ItemTypeRole,
      ItemTitleRole,
      ItemFormatRole,
      ItemPathRole,
      ItemSizeRole,
      ItemHasThumbnailRole,
      ItemIsFavoriteRole,
      ItemHasWebdavConfigurationRole,
      ItemCheckedRole,
      ItemCloudStatusRole,
    };
    Q_ENUM( Role )


    explicit QfLocalFilesModel( QObject *parent = nullptr );

    QHash<int, QByteArray> roleNames() const override;

    int rowCount( const QModelIndex &parent ) const override;
    QVariant data( const QModelIndex &index, int role ) const override;

    Q_INVOKABLE QfLocalFileItem get( int index ) const;

    Q_INVOKABLE void resetToRoot();

    Q_INVOKABLE void resetToPath( const QString &path );

    Q_INVOKABLE bool isPathFavoriteEditable( const QString &path );

    Q_INVOKABLE void addToFavorites( const QString &path );

    Q_INVOKABLE void removeFromFavorites( const QString &path );

    QString currentTitle() const;

    void setCurrentPath( const QString &path );

    QString currentPath() const;

    int currentDepth() const { return static_cast<int>( mHistory.size() ); }

    bool isDeletedAllowedInCurrentPath() const;

    Q_INVOKABLE void moveUp();

    bool inSelectionMode() const { return mInSelectionMode; }

    void setInSelectionMode( bool inSelectionMode );

    int selectedCount() const;

    qint64 selectedSize() const;

    Q_INVOKABLE void setChecked( const int &mIdx, const bool &checked );

    Q_INVOKABLE void selectAll();

    Q_INVOKABLE void clearSelection();

    QfCloudConnection *cloudConnection() const;

    void setCloudConnection( QfCloudConnection *cloudConnection );

    bool isFetchingCloudStatus() const { return mIsFetchingCloudStatus; }

  signals:

    void currentPathChanged();

    void inSelectionModeChanged();

    void selectionDetailsChanged();

    void cloudConnectionChanged();

    void isFetchingCloudStatusChanged();

  private:
    void reloadModel();
    void fetchCloudStatus();
    void fetchCloudFiles( const QString &endpoint );
    void updateCloudStatus();
    void updateQueuedCloudStatus();
    void clearCloudFiles();
    void setIsFetchingCloudStatus( bool isFetching );
    const QString getCurrentTitleFromPath( const QString &path ) const;

    QStringList mHistory;
    QList<QfLocalFileItem> mItems;
    bool mInSelectionMode = false;

    QStringList mFavorites;

    QString mCreatedProjectsPath;
    QString mImportedProjectsPath;
    QString mImportedDatasetsPath;

    QPointer<QfCloudConnection> mCloudConnection;
    QString mCloudFilesProjectId;
    QHash<QString, QPair<qint64, QString>> mCloudFiles;
    bool mCloudFilesFetched = false;
    bool mIsFetchingCloudStatus = false;
    int mCloudFilesRequestId = 0;

    QfCloudAttachmentsWatcher mCloudAttachmentsWatcher;
};


class QfLocalFileItem
{
    Q_GADGET

    Q_PROPERTY( QfLocalFilesModel::ItemMetaType metaType READ metaType CONSTANT )
    Q_PROPERTY( QfLocalFilesModel::ItemType type READ type CONSTANT )
    Q_PROPERTY( QString title READ title CONSTANT )
    Q_PROPERTY( QString format READ format CONSTANT )
    Q_PROPERTY( QString path READ path CONSTANT )
    Q_PROPERTY( qint64 size READ size CONSTANT )
    Q_PROPERTY( bool checked READ checked CONSTANT )

  public:
    QfLocalFileItem() = default;

    QfLocalFileItem( QfLocalFilesModel::ItemMetaType metaType, QfLocalFilesModel::ItemType type, const QString &title, const QString &format, const QString &path, qint64 size = 0, bool checked = false )
      : mMetaType( metaType )
      , mType( type )
      , mTitle( title )
      , mFormat( format )
      , mPath( path )
      , mSize( size )
      , mChecked( checked )
    {}

    QfLocalFilesModel::ItemMetaType metaType() const { return mMetaType; }
    QfLocalFilesModel::ItemType type() const { return mType; }
    QString title() const { return mTitle; }
    QString format() const { return mFormat; }
    QString path() const { return mPath; }
    qint64 size() const { return mSize; }

    bool checked() const { return mChecked; }
    void setChecked( bool checked ) { mChecked = checked; }

    QfLocalFilesModel::CloudStatus cloudStatus() const { return mCloudStatus; }
    void setCloudStatus( QfLocalFilesModel::CloudStatus cloudStatus ) { mCloudStatus = cloudStatus; }

  private:
    QfLocalFilesModel::ItemMetaType mMetaType = QfLocalFilesModel::ItemMetaType::Folder;
    QfLocalFilesModel::ItemType mType = QfLocalFilesModel::ItemType::SimpleFolder;
    QString mTitle;
    QString mFormat;
    QString mPath;
    qint64 mSize = 0;
    bool mChecked = false;
    QfLocalFilesModel::CloudStatus mCloudStatus = QfLocalFilesModel::CloudStatus::Unknown;
};

Q_DECLARE_METATYPE( QfLocalFileItem )
#endif // QFLOCALFILESMODEL_H
```


