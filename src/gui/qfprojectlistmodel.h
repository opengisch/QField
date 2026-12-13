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

#include <QAbstractListModel>
#include <QDateTime>
#include <qfcloudprojectsmodel.h>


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
      LinkProject,
      LocalDataset,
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
      CloudProjectRole,               //! a pointer to the cloud project object (or null for non-cloud projects)
    };
    Q_ENUM( Role )

    explicit QfProjectListModel( QObject *parent = nullptr );

    QHash<int, QByteArray> roleNames() const override;

    int rowCount( const QModelIndex &parent ) const override;
    QVariant data( const QModelIndex &index, int role ) const override;

    Q_INVOKABLE void reloadModel();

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
    void cloudProjectsModelChanged();

  private slots:
    void onCloudProjectsModelDataChanged( const QModelIndex &topLeft, const QModelIndex &bottomRight, const QVector<int> &roles );

  private:
    struct Project
    {
        Project( ProjectType type = ProjectType::LocalProject, const QString &title = QString(), const QString &path = QString(), const QString &thumbnail = QString() )
          : type( type )
          , title( title )
          , path( path )
          , thumbnail( thumbnail )
        {}

        ProjectType type = ProjectType::LocalProject;
        QString title;
        QString path;
        QString thumbnail;
        QDateTime lastOpened;
    };

    QString getThumbnailForFilePath( const QString &filePath ) const;

    QList<Project> mProjects;

    QfCloudProjectsModel *mCloudProjectsModel = nullptr;
};

#endif // QFPROJECTLISTMODEL_H
