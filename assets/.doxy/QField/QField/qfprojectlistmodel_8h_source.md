

# File qfprojectlistmodel.h

[**File List**](files.md) **>** [**gui**](dir_99d0482cf009f9d97a0877749b817f19.md) **>** [**qfprojectlistmodel.h**](qfprojectlistmodel_8h.md)

[Go to the documentation of this file](qfprojectlistmodel_8h.md)


```C++
/***************************************************************************
  qfprojectlistmodel.h

 ---------------------
 begin                : 12.12.2026
 copyright            : (C) 2026 by Mathieu Pellerin
 email                : mathieu at opengis dot ch
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/
#ifndef QFPROJECTLISTMODEL_H
#define QFPROJECTLISTMODEL_H

#include "qfcloudprojectsmodel.h"

#include <QAbstractListModel>
#include <QDateTime>
#include <QSortFilterProxyModel>

class QgsQuickMapCanvasMap;

class QfProjectListModel : public QAbstractListModel
{
    Q_OBJECT

    Q_PROPERTY( QfCloudProjectsModel *cloudProjectsModel READ cloudProjectsModel WRITE setCloudProjectsModel NOTIFY cloudProjectsModelChanged )

  public:
    enum ProjectType
    {
      LocalProject,
      CloudProject,
      LocalDataset,
      LinkProject,
    };
    Q_ENUM( ProjectType )

    
    enum Role
    {
      ProjectTypeRole = Qt::UserRole, 
      ProjectTitleRole,               
      ProjectPathRole,                
      ProjectThumbnailRole,           
      ProjectLastOpenedRole,          
      CloudProjectRole,               
    };
    Q_ENUM( Role )

    explicit QfProjectListModel( QObject *parent = nullptr );

    QHash<int, QByteArray> roleNames() const override;

    int rowCount( const QModelIndex &parent ) const override;
    QVariant data( const QModelIndex &index, int role ) const override;

    Q_INVOKABLE void reloadModel();

    Q_INVOKABLE void addRecentProject( const QString &title, const QString &path );

    Q_INVOKABLE void removeRecentProject( const QString &path );

    Q_INVOKABLE void saveProjectThumbnail( QgsProject *project, QgsQuickMapCanvasMap *mapCanvas );

    QfCloudProjectsModel *cloudProjectsModel() const;

    void setCloudProjectsModel( QfCloudProjectsModel *cloudProjectsModel );

  signals:
    void cloudProjectsModelChanged();

  private slots:
    void onCloudProjectsModelDataChanged( const QModelIndex &topLeft, const QModelIndex &bottomRight, const QVector<int> &roles );

  private:
    struct Project
    {
        Project( ProjectType type = ProjectType::LocalProject, const QString &title = QString(), const QString &path = QString(), const QString &thumbnail = QString(), const QDateTime &lastOpened = QDateTime() )
          : type( type )
          , title( title )
          , path( path )
          , thumbnail( thumbnail )
          , lastOpened( lastOpened )
        {}

        ProjectType type = ProjectType::LocalProject;
        QString title;
        QString uniqueTitle;
        QString path;
        QString thumbnail;
        QDateTime lastOpened;
    };

    QfCloudProject *getCloudProject( const Project &project ) const;
    QString getThumbnailForFilePath( const QString &filePath ) const;

    void generateUniqueTitles( bool resetTitles = false );

    QList<Project> recentProjects();
    void updateRecentProjects( const QList<Project> &projects );

    QList<Project> mProjects;
    QfCloudProjectsModel *mCloudProjectsModel = nullptr;
};


class QfProjectSortFilterListModel : public QSortFilterProxyModel
{
    Q_OBJECT

    Q_PROPERTY( QfProjectListModel *projectListModel READ projectListModel WRITE setProjectListModel NOTIFY projectListModelChanged )
    Q_PROPERTY( int limit READ limit WRITE setLimit NOTIFY limitChanged )
    Q_PROPERTY( bool showOpenedOnly READ showOpenedOnly WRITE setShowOpenedOnly NOTIFY showOpenedOnlyChanged )

  public:
    explicit QfProjectSortFilterListModel( QObject *parent = nullptr );

    int rowCount( const QModelIndex &parent ) const override;

    Q_INVOKABLE void reloadModel();

    QfProjectListModel *projectListModel() const;

    void setProjectListModel( QfProjectListModel *projectListModel );

    int limit() const;

    void setLimit( int limit );

    bool showOpenedOnly() const;

    void setShowOpenedOnly( bool showOpenedOnly );

  protected:
    bool lessThan( const QModelIndex &sourceLeft, const QModelIndex &sourceRight ) const override;
    virtual bool filterAcceptsRow( int source_row, const QModelIndex &source_parent ) const override;

  signals:
    void projectListModelChanged();

    void limitChanged();

    void showOpenedOnlyChanged();

  private:
    QfProjectListModel *mProjectListModel = nullptr;
    int mLimit = 0;
    bool mShowOpenedOnly = false;
};

#endif // QFPROJECTLISTMODEL_H
```


