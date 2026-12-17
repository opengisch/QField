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

/**
 * \ingroup gui
 */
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

    /*!
     * Roles to get the data of the model.
    */
    enum Role
    {
      ProjectTypeRole = Qt::UserRole, //! the project type (e.g., local, cloud, etc.)
      ProjectTitleRole,               //! the project title
      ProjectPathRole,                //! the project path
      ProjectThumbnailRole,           //! the project thumbnail
      ProjectLastOpenedRole,          //! the project last opened date/time
      CloudProjectRole,               //! a pointer to the cloud project object (or null for non-cloud projects)
    };
    Q_ENUM( Role )

    explicit QfProjectListModel( QObject *parent = nullptr );

    QHash<int, QByteArray> roleNames() const override;

    int rowCount( const QModelIndex &parent ) const override;
    QVariant data( const QModelIndex &index, int role ) const override;

    /**
     * Reloads the model.
     */
    Q_INVOKABLE void reloadModel();

    /**
     * Adds a project to the recent project list.
     * \param title the project title
     * \param path the project path
     */
    Q_INVOKABLE void addRecentProject( const QString &title, const QString &path );

    /**
     * Removes a project from recent project list.
     * \param path the project path
     */
    Q_INVOKABLE void removeRecentProject( const QString &path );

    Q_INVOKABLE void saveProjectThumbnail( QgsProject *project, QgsQuickMapCanvasMap *mapCanvas );

    /**
     * Returns the source cloud projects model from which the filtered list is derived.
     */
    QfCloudProjectsModel *cloudProjectsModel() const;

    /**
     * Sets the source cloud projects model from which the filtered list is derived.
     * \param projectsModel the source cloud project model
     */
    void setCloudProjectsModel( QfCloudProjectsModel *cloudProjectsModel );

  signals:
    /**
     * Emitted when the cloud projects model has changed.
     */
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


/**
 * \ingroup gui
 */
class QfProjectSortFilterListModel : public QSortFilterProxyModel
{
    Q_OBJECT

    Q_PROPERTY( QfProjectListModel *projectListModel READ projectListModel WRITE setProjectListModel NOTIFY projectListModelChanged )
    Q_PROPERTY( int limit READ limit WRITE setLimit NOTIFY limitChanged )
    Q_PROPERTY( bool showOpenedOnly READ showOpenedOnly WRITE setShowOpenedOnly NOTIFY showOpenedOnlyChanged )

  public:
    explicit QfProjectSortFilterListModel( QObject *parent = nullptr );

    int rowCount( const QModelIndex &parent ) const override;

    /**
     * Reloads the model.
     */
    Q_INVOKABLE void reloadModel();

    /**
     * Returns the project list model used to filter and sort from.
     */
    QfProjectListModel *projectListModel() const;

    /**
     * Sets the project list model used to filter and sort from.
     */
    void setProjectListModel( QfProjectListModel *projectListModel );

    /**
     * Returns the limit of rows returned by the model.
     */
    int limit() const;

    /**
     * Sets the limit of rows returned by the model.
     */
    void setLimit( int limit );

    /**
     * Returns whether projects that have not been opened yet will be
     * filtered out of the list.
     */
    bool showOpenedOnly() const;

    /**
     * Sets whether projects that have not been opened yet will be
     * filtered out of the list.
     */
    void setShowOpenedOnly( bool showOpenedOnly );

  protected:
    bool lessThan( const QModelIndex &sourceLeft, const QModelIndex &sourceRight ) const override;
    virtual bool filterAcceptsRow( int source_row, const QModelIndex &source_parent ) const override;

  signals:
    /**
     * Emitted when the project list model has changed.
     */
    void projectListModelChanged();

    /**
     * Emitted when the limit property has changed.
     */
    void limitChanged();

    /**
     * Emitted when show opened only property has changed.
     */
    void showOpenedOnlyChanged();

  private:
    QfProjectListModel *mProjectListModel = nullptr;
    int mLimit = 0;
    bool mShowOpenedOnly = false;
};

#endif // QFPROJECTLISTMODEL_H
