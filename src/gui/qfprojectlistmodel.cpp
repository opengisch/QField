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

#include "qfcloudproject.h"
#include "qfield.h"
#include "qfplatformutilities.h"
#include "qfprojectlistmodel.h"

#include <QDir>
#include <QDirIterator>
#include <QSettings>


QfProjectListModel::QfProjectListModel( QObject *parent )
  : QAbstractListModel( parent )
{
  reloadModel();
}

QHash<int, QByteArray> QfProjectListModel::roleNames() const
{
  QHash<int, QByteArray> roles = QAbstractListModel::roleNames();
  roles[ProjectTypeRole] = "ProjectType";
  roles[ProjectTitleRole] = "ProjectTitle";
  roles[ProjectPathRole] = "ProjectPath";
  roles[ProjectThumbnailRole] = "ProjectThumbnail";
  roles[CloudProjectRole] = "CloudProject";
  return roles;
}

void QfProjectListModel::reloadModel()
{
  beginResetModel();

  mProjects.clear();

  // Cloud projects on device
  const QString localCloudDirectory = QfCloudUtils::localCloudDirectory();
  QString localCloudUserDirectory;
  if ( mCloudProjectsModel && mCloudProjectsModel->rowCount( QModelIndex() ) > 0 && mCloudProjectsModel->cloudConnection() && !mCloudProjectsModel->cloudConnection()->username().isEmpty() )
  {
    localCloudUserDirectory = QStringLiteral( "%1%2%3" ).arg( localCloudDirectory, QDir::separator(), mCloudProjectsModel->cloudConnection()->username() );
    QDirIterator cloudProjectIt( localCloudUserDirectory, QDir::Dirs | QDir::NoDotAndDotDot );
    while ( cloudProjectIt.hasNext() )
    {
      cloudProjectIt.next();
      const QString cloudProjectId = cloudProjectIt.fileName();
      if ( QfCloudProject *cloudProject = mCloudProjectsModel->findProject( cloudProjectId ) )
      {
        mProjects << Project( ProjectType::CloudProject, cloudProject->name(), cloudProject->localPath(), getThumbnailForFilePath( cloudProject->localPath() ) );
      }
    }
  }

  // Non-cloud projects and datasets on device
  QStringList applicationDirectories( QfPlatformUtilities::instance()->applicationDirectory() );
  applicationDirectories.append( QfPlatformUtilities::instance()->additionalApplicationDirectories() );
  for ( const QString &applicationDirectory : std::as_const( applicationDirectories ) )
  {
    QDir dir( applicationDirectory );
    QDirIterator createdProjectIt( dir.absoluteFilePath( QStringLiteral( "Created Projects" ) ), QStringList() << "*.qgz"
                                                                                                               << "*.qgs" );
    while ( createdProjectIt.hasNext() )
    {
      createdProjectIt.next();
      mProjects << Project( ProjectType::LocalProject, createdProjectIt.fileInfo().completeBaseName(), createdProjectIt.fileInfo().absoluteFilePath(), getThumbnailForFilePath( createdProjectIt.fileInfo().absoluteFilePath() ) );
    }

    QDirIterator importedProjectIt( dir.absoluteFilePath( QStringLiteral( "Imported Projects" ) ), QStringList() << "*.qgz"
                                                                                                                 << "*.qgs" );
    while ( importedProjectIt.hasNext() )
    {
      importedProjectIt.next();
      mProjects << Project( ProjectType::LocalProject, importedProjectIt.fileInfo().completeBaseName(), importedProjectIt.fileInfo().absoluteFilePath(), getThumbnailForFilePath( importedProjectIt.fileInfo().absoluteFilePath() ) );
    }

    QStringList datasetFilters = SUPPORTED_VECTOR_EXTENSIONS + SUPPORTED_RASTER_EXTENSIONS;
    for ( QString &datasetFilter : datasetFilters )
    {
      datasetFilter = QStringLiteral( "*.%1" ).arg( datasetFilter );
    }
    QDirIterator importedDatasetIt( dir.absoluteFilePath( QStringLiteral( "Imported Datasets" ) ), datasetFilters );
    while ( importedDatasetIt.hasNext() )
    {
      importedDatasetIt.next();
      mProjects << Project( ProjectType::LocalDataset, importedDatasetIt.fileInfo().completeBaseName(), importedDatasetIt.fileInfo().absoluteFilePath(), getThumbnailForFilePath( importedDatasetIt.fileInfo().absoluteFilePath() ) );
    }
  }

  // Recent cloud projects, non-cloud projects and datasets
  QSettings settings;
  settings.beginGroup( "/qgis/recentProjects" );
  const QStringList projectKeysList = settings.childGroups();
  QList<int> projectKeys;
  for ( const QString &key : projectKeysList )
  {
    projectKeys.append( key.toInt() );
  }

  for ( int i = 0; i < projectKeys.count(); i++ )
  {
    settings.beginGroup( QString::number( projectKeys.at( i ) ) );

    const QString title = settings.value( QStringLiteral( "title" ) ).toString();
    const QString path = settings.value( QStringLiteral( "path" ) ).toString();
    const QString thumbnail = settings.value( QStringLiteral( "thumbnail" ) ).toString();
    const bool isCloudProject = path.startsWith( localCloudDirectory );
    if ( isCloudProject && !path.startsWith( localCloudUserDirectory ) )
    {
      continue;
    }
    else if ( path.startsWith( "http://", Qt::CaseInsensitive ) || path.startsWith( "https://", Qt::CaseInsensitive ) )
    {
      mProjects << Project( ProjectType::LinkProject, title, path, thumbnail );
      continue;
    }

    const QFileInfo fi( path );
    if ( !fi.exists() )
    {
      return;
    }

    auto match = std::find_if( mProjects.begin(), mProjects.end(), [path]( const Project &project ) { return project.path == path; } );
    if ( match != mProjects.end() )
    {
      match->lastOpened = QDateTime::fromSecsSinceEpoch( projectKeys.count() - i );
      continue;
    }
    else if ( !isCloudProject )
    {
      mProjects << Project( ProjectType::LocalProject, title, path, thumbnail );
      mProjects.last().lastOpened = QDateTime::fromSecsSinceEpoch( projectKeys.count() - i );
    }
    settings.endGroup();
  }
  settings.endGroup();

  // De-duplicate titles
  QStringList titles;
  QStringList duplicateTitles;
  for ( int i = 0; i < 4; i++ )
  {
    for ( const Project &project : std::as_const( mProjects ) )
    {
      if ( project.type == ProjectType::CloudProject || project.type == ProjectType::LinkProject )
      {
        continue;
      }

      if ( !titles.contains( project.title ) )
      {
        titles << project.title;
      }
      else
      {
        if ( !duplicateTitles.contains( project.title ) )
        {
          duplicateTitles << project.title;
        }
      }
    }

    if ( duplicateTitles.isEmpty() )
    {
      break;
    }

    for ( Project &project : mProjects )
    {
      if ( duplicateTitles.contains( project.title ) )
      {
        QFileInfo fi( project.path );
        QString prefixedTitle = fi.completeBaseName();
        for ( int j = 0; j < i + 1; j++ )
        {
          fi = QFileInfo( fi.absolutePath() );
          prefixedTitle = QStringLiteral( "%1/" ).arg( fi.fileName() ) + prefixedTitle;
        }
        project.title = prefixedTitle;
      }
    }

    titles.clear();
    duplicateTitles.clear();
  }

  for ( const Project &project : std::as_const( mProjects ) )
  {
    qDebug() << project.title << ">>" << project.path;
  }

  endResetModel();
}

int QfProjectListModel::rowCount( const QModelIndex &parent ) const
{
  if ( parent.isValid() )
  {
    return 0;
  }

  return static_cast<int>( mProjects.size() );
}

QVariant QfProjectListModel::data( const QModelIndex &index, int role ) const
{
  if ( index.row() >= mProjects.size() || index.row() < 0 )
  {
    return QVariant();
  }

  switch ( static_cast<Role>( role ) )
  {
    case ProjectTypeRole:
    {
      return mProjects.at( index.row() ).type;
    }

    case ProjectTitleRole:
    {
      return mProjects.at( index.row() ).title;
    }

    case ProjectPathRole:
    {
      return mProjects.at( index.row() ).path;
    }

    case ProjectThumbnailRole:
    {
      return mProjects.at( index.row() ).thumbnail;
    }

    case CloudProjectRole:
    {
      if ( !mCloudProjectsModel )
      {
        return QVariant();
      }

      const QString cloudProjectId = QfCloudUtils::getProjectId( mProjects.at( index.row() ).path );
      if ( QfCloudProject *cloudProject = mCloudProjectsModel->findProject( cloudProjectId ) )
      {
        return QVariant::fromValue( cloudProject );
      }

      return QVariant();
    }
  }

  return QVariant();
}

QString QfProjectListModel::getThumbnailForFilePath( const QString &filePath ) const
{
  const QString projectThumbnail = QStringLiteral( "%1.png" ).arg( filePath );
  if ( QFileInfo::exists( projectThumbnail ) )
  {
    return projectThumbnail;
  }

  return QString();
}

QfCloudProjectsModel *QfProjectListModel::cloudProjectsModel() const
{
  return mCloudProjectsModel;
}

void QfProjectListModel::setCloudProjectsModel( QfCloudProjectsModel *cloudProjectsModel )
{
  if ( mCloudProjectsModel == cloudProjectsModel )
  {
    return;
  }

  if ( mCloudProjectsModel )
  {
    disconnect( mCloudProjectsModel, &QfCloudProjectsModel::localProjectsUpdated, this, &QfProjectListModel::reloadModel );
    disconnect( mCloudProjectsModel, &QAbstractListModel::modelReset, this, &QfProjectListModel::reloadModel );
    disconnect( mCloudProjectsModel, &QAbstractListModel::dataChanged, this, &QfProjectListModel::onCloudProjectsModelDataChanged );
  }

  mCloudProjectsModel = cloudProjectsModel;
  emit cloudProjectsModelChanged();

  if ( mCloudProjectsModel )
  {
    connect( mCloudProjectsModel, &QfCloudProjectsModel::localProjectsUpdated, this, &QfProjectListModel::reloadModel );
    connect( mCloudProjectsModel, &QAbstractListModel::modelReset, this, &QfProjectListModel::reloadModel );
    connect( mCloudProjectsModel, &QAbstractListModel::dataChanged, this, &QfProjectListModel::onCloudProjectsModelDataChanged );
  }
}

void QfProjectListModel::onCloudProjectsModelDataChanged( const QModelIndex &topLeft, const QModelIndex &bottomRight, const QVector<int> &roles )
{
  if ( !mCloudProjectsModel || !mCloudProjectsModel->cloudConnection() || mCloudProjectsModel->cloudConnection()->username().isEmpty() )
  {
    return;
  }

  if ( !roles.contains( QfCloudProjectsModel::ColumnRole::CheckoutRole ) || !roles.contains( QfCloudProjectsModel::ColumnRole::LocalPathRole ) )
  {
    return;
  }

  const QString cloudProjectId = mCloudProjectsModel->data( topLeft, QfCloudProjectsModel::ColumnRole::IdRole ).toString();
  const QfCloudProject *cloudProject = mCloudProjectsModel->findProject( cloudProjectId );
  if ( !cloudProject )
  {
    return;
  }

  QString localCloudProjectDirectory = QStringLiteral( "%1%2%3%2%4" ).arg( QfCloudUtils::localCloudDirectory(), QDir::separator(), mCloudProjectsModel->cloudConnection()->username(), cloudProjectId );
  auto match = std::find_if( mProjects.begin(), mProjects.end(), [localCloudProjectDirectory]( const Project &project ) { return project.path.startsWith( localCloudProjectDirectory ); } );

  if ( cloudProject->checkout() == QfCloudProject::ProjectCheckout::RemoteCheckout )
  {
    if ( match != mProjects.end() )
    {
      qsizetype idx = std::distance( mProjects.begin(), match );
      beginRemoveRows( QModelIndex(), idx, idx );
      mProjects.removeAt( idx );
      endRemoveRows();
    }
  }
  else
  {
    if ( match != mProjects.end() )
    {
      qsizetype idx = std::distance( mProjects.begin(), match );
      if ( mProjects.at( idx ).path != cloudProject->localPath() )
      {
        mProjects[idx].path = cloudProject->localPath();
        mProjects[idx].thumbnail = getThumbnailForFilePath( cloudProject->localPath() );
        emit dataChanged( index( idx, 0 ), index( idx, 0 ), QList<int>() << QfProjectListModel::Role::ProjectPathRole << QfProjectListModel::Role::ProjectThumbnailRole );
      }
    }
    else
    {
      beginInsertRows( QModelIndex(), mProjects.size(), mProjects.size() );
      mProjects << Project( ProjectType::CloudProject, cloudProject->name(), cloudProject->localPath(), getThumbnailForFilePath( cloudProject->localPath() ) );
      endInsertRows();
    }
  }
}
