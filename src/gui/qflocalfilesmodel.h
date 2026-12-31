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

/**
 * \ingroup gui
 */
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

    //! Synchronization status of a local file within a cloud project, compared against the files stored on QFieldCloud
    enum CloudStatus
    {
      Unknown,      //!< The status could not be determined, e.g. while offline or logged out
      LocalOnly,    //!< The file only exists locally and is missing on QFieldCloud
      Synchronized, //!< The file exists on QFieldCloud and its checksum matches the local file
      Divergent,    //!< The file exists on QFieldCloud but its checksum differs from the local file
      UploadQueued, //!< The file is queued for upload to QFieldCloud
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

    //! Returns the QfLocalFileItem at the given \a index
    Q_INVOKABLE QfLocalFileItem get( int index ) const;

    //! Resets the model and sets the first navigation history item to root
    Q_INVOKABLE void resetToRoot();

    //! Resets the model and sets the first navigation history item to the provided \a path
    Q_INVOKABLE void resetToPath( const QString &path );

    //! Returns whether \a path's favorite state is editable
    Q_INVOKABLE bool isPathFavoriteEditable( const QString &path );

    //! Adds the \a path to the favorites list
    Q_INVOKABLE void addToFavorites( const QString &path );

    //! Removes the \a path to the favorites list
    Q_INVOKABLE void removeFromFavorites( const QString &path );

    //! Returns the current title derived from the current path
    QString currentTitle() const;

    //! Appends the provided \a path to the navigation history
    void setCurrentPath( const QString &path );

    //! Returns the current path
    QString currentPath() const;

    //! Returns the current navigation history depth
    int currentDepth() const { return static_cast<int>( mHistory.size() ); }

    /**
     * Returns TRUE if deletation of files and folders is allow in the current path
     * \note Currently, deletion is only allowed when the path is a sub-child of an application directory
     */
    bool isDeletedAllowedInCurrentPath() const;

    //! Walks the navigation history back up on step
    Q_INVOKABLE void moveUp();

    //! Returns whether list is in multi-selection mode or not
    bool inSelectionMode() const { return mInSelectionMode; }

    //! Sets whether the list is in multi-selection mode, leaving the mode clears the selection
    void setInSelectionMode( bool inSelectionMode );

    //! Returns the number of checked items
    int selectedCount() const;

    //! Returns the summed size of checked items in bytes
    qint64 selectedSize() const;

    //! Set checked state of an item in list
    Q_INVOKABLE void setChecked( const int &mIdx, const bool &checked );

    //! Set checked state of all items to true
    Q_INVOKABLE void selectAll();

    //! Set checked state of all items to false and leave multi-selection mode
    Q_INVOKABLE void clearSelection();

    //! Returns the cloud connection used to fetch the cloud status of files within cloud projects
    QfCloudConnection *cloudConnection() const;

    //! Sets the cloud connection used to fetch the cloud status of files within cloud projects
    void setCloudConnection( QfCloudConnection *cloudConnection );

    //! Returns TRUE while the cloud project file list is being fetched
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


/**
 * \ingroup core
 */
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
