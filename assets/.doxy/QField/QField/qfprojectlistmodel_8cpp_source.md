

# File qfprojectlistmodel.cpp

[**File List**](files.md) **>** [**gui**](dir_99d0482cf009f9d97a0877749b817f19.md) **>** [**qfprojectlistmodel.cpp**](qfprojectlistmodel_8cpp.md)

[Go to the documentation of this file](qfprojectlistmodel_8cpp.md)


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

#include "qfcloudproject.h"
#include "qfield.h"
#include "qfplatformutilities.h"
#include "qfprojectlistmodel.h"
#include "qgsquickmapcanvasmap.h"

#include <QDir>
#include <QDirIterator>
#include <QJsonArray>
#include <QSettings>


QfProjectListModel::QfProjectListModel( QObject *parent )
  : QAbstractListModel( parent )
{
  QSettings settings;
  const bool sampleProjectsAdded = settings.value( QStringLiteral( "QField/recentProjectsAdded" ), false ).toBool();
  if ( !sampleProjectsAdded )
  {
    QList<Project> recents = recentProjects();
    const QString sampleProjectsDirectory = QfPlatformUtilities::instance()->systemLocalDataLocation( QLatin1String( "sample_projects" ) );
    const QString sampleProjectsJson = QStringLiteral( "%1/sample_projects.json" ).arg( sampleProjectsDirectory );
    if ( QFileInfo::exists( sampleProjectsJson ) )
    {
      bool sampleProjectsJsonIsValid = true;
      QFile sampleProjectsFile( sampleProjectsJson );
      QJsonDocument doc;
      if ( sampleProjectsFile.open( QIODevice::ReadOnly ) )
      {
        QJsonParseError error;
        doc = QJsonDocument::fromJson( sampleProjectsFile.readAll(), &error );
        if ( doc.isNull() || !doc.isArray() )
        {
          sampleProjectsJsonIsValid = false;
        }
      }
      else
      {
        sampleProjectsJsonIsValid = false;
      }

      if ( sampleProjectsJsonIsValid )
      {
        QDir applicationDir( QStringLiteral( "%1%2%3" ).arg( QfPlatformUtilities::instance()->applicationDirectory(), QDir::separator(), QStringLiteral( "Imported Projects" ) ) );

        const QJsonArray values = doc.array();
        for ( const QJsonValueConstRef &value : values )
        {
          if ( !value.isObject() )
          {
            continue;
          }

          const QJsonObject valueObject = value.toObject();
          const QString sampleProjectDirectory = QFileInfo( QUrl( valueObject.value( QStringLiteral( "link" ) ).toString() ).fileName() ).completeBaseName();
          QDirIterator sampleProjectIt = QDirIterator( applicationDir.absoluteFilePath( sampleProjectDirectory ), QStringList() << "*.qgz"
                                                                                                                                << "*.qgs",
                                                       QDir::Files | QDir::NoDotAndDotDot );
          if ( sampleProjectIt.hasNext() )
          {
            // Sample project already imported from a previous installation, use that
            sampleProjectIt.next();
            recents.append( Project( ProjectType::LocalProject,
                                     valueObject.value( QStringLiteral( "title" ) ).toString(),
                                     sampleProjectIt.fileInfo().absoluteFilePath(),
                                     getThumbnailForFilePath( sampleProjectIt.fileInfo().absoluteFilePath() ) ) );
          }
          else
          {
            recents.append( Project( ProjectType::LinkProject,
                                     valueObject.value( QStringLiteral( "title" ) ).toString(),
                                     valueObject.value( QStringLiteral( "link" ) ).toString(),
                                     QStringLiteral( "%1/%2" ).arg( sampleProjectsDirectory, valueObject.value( QStringLiteral( "thumbnail" ) ).toString() ) ) );
          }
        }
      }
    }
    updateRecentProjects( recents );
    settings.setValue( QStringLiteral( "QField/recentProjectsAdded" ), true );
  }

  reloadModel();
}

QHash<int, QByteArray> QfProjectListModel::roleNames() const
{
  QHash<int, QByteArray> roles = QAbstractListModel::roleNames();
  roles[ProjectTypeRole] = "ProjectType";
  roles[ProjectTitleRole] = "ProjectTitle";
  roles[ProjectPathRole] = "ProjectPath";
  roles[ProjectThumbnailRole] = "ProjectThumbnail";
  roles[ProjectLastOpenedRole] = "ProjectLastOpened";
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
        if ( !cloudProject->localPath().isEmpty() )
        {
          mProjects << Project( ProjectType::CloudProject, cloudProject->name(), cloudProject->localPath(), getThumbnailForFilePath( cloudProject->localPath() ) );
        }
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
                                                                                                               << "*.qgs",
                                   QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories );
    while ( createdProjectIt.hasNext() )
    {
      createdProjectIt.next();
      mProjects << Project( ProjectType::LocalProject, createdProjectIt.fileInfo().completeBaseName(), createdProjectIt.fileInfo().absoluteFilePath(), getThumbnailForFilePath( createdProjectIt.fileInfo().absoluteFilePath() ) );
    }

    QDirIterator importedProjectIt( dir.absoluteFilePath( QStringLiteral( "Imported Projects" ) ), QStringList() << "*.qgz"
                                                                                                                 << "*.qgs",
                                    QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories );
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
    QDirIterator importedDatasetIt( dir.absoluteFilePath( QStringLiteral( "Imported Datasets" ) ), datasetFilters, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories );
    while ( importedDatasetIt.hasNext() )
    {
      importedDatasetIt.next();
      mProjects << Project( ProjectType::LocalDataset, importedDatasetIt.fileInfo().completeBaseName(), importedDatasetIt.fileInfo().absoluteFilePath(), getThumbnailForFilePath( importedDatasetIt.fileInfo().absoluteFilePath() ) );
    }
  }

  // Recent cloud projects, non-cloud projects and datasets
  const QList<Project> recents = recentProjects();
  for ( const Project &recent : recents )
  {
    // Do not add non-existent projects (disconnected drive, deleted file, etc)
    QFileInfo fi( recent.path );
    if ( recent.type != ProjectType::LinkProject && !fi.exists() )
    {
      continue;
    }

    // Do not add cloud projects not tied to the current username
    if ( recent.type == CloudProject && ( localCloudUserDirectory.isEmpty() || !recent.path.startsWith( localCloudUserDirectory ) ) )
    {
      continue;
    }

    auto match = std::find_if( mProjects.begin(), mProjects.end(), [recent]( const Project &project ) { return project.path == recent.path; } );
    if ( match != mProjects.end() )
    {
      qsizetype idx = std::distance( mProjects.begin(), match );
      mProjects[idx].title = recent.title;
      mProjects[idx].lastOpened = recent.lastOpened;
    }
    else
    {
      mProjects << Project( recent.type, recent.title, recent.path, recent.thumbnail, recent.lastOpened );
    }
  }

  generateUniqueTitles();

  endResetModel();
}

void QfProjectListModel::generateUniqueTitles( bool resetTitles )
{
  QMap<QString, QString> originalTitles;
  if ( resetTitles )
  {
    QList<Project> recents = recentProjects();
    for ( Project &project : mProjects )
    {
      originalTitles[project.path] = project.title;

      switch ( project.type )
      {
        case ProjectType::CloudProject:
        {
          if ( QfCloudProject *cloudProject = getCloudProject( project ) )
          {
            project.title = cloudProject->name();
          }
          break;
        }

        case ProjectType::LocalProject:
        case ProjectType::LocalDataset:
        {
          auto match = std::find_if( recents.begin(), recents.end(), [project]( const Project &recent ) { return recent.path == project.path; } );
          if ( match != recents.end() )
          {
            project.title = match->title;
          }
          else
          {
            project.title = QFileInfo( project.path ).completeBaseName();
          }
        }

        case ProjectType::LinkProject:
        {
          break;
        }
      }
    }
  }

  QStringList titles;
  QStringList duplicateTitles;
  for ( int i = 0; i < 4; i++ )
  {
    for ( const Project &project : std::as_const( mProjects ) )
    {
      if ( project.type == ProjectType::LinkProject )
      {
        continue;
      }

      if ( !titles.contains( project.title, Qt::CaseInsensitive ) )
      {
        titles << project.title;
      }
      else
      {
        if ( !duplicateTitles.contains( project.title, Qt::CaseInsensitive ) )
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
      if ( project.type == ProjectType::LinkProject )
      {
        continue;
      }

      if ( duplicateTitles.contains( project.title, Qt::CaseInsensitive ) )
      {
        switch ( project.type )
        {
          case ProjectType::CloudProject:
          {
            if ( !mCloudProjectsModel )
            {
              break;
            }

            if ( QfCloudProject *cloudProject = getCloudProject( project ) )
            {
              project.title = QStringLiteral( "%1 / %2" ).arg( cloudProject->owner(), cloudProject->name() );
            }
            break;
          }

          case ProjectType::LocalProject:
          case ProjectType::LocalDataset:
          {
            QFileInfo fi( project.path );
            QString prefixedTitle = project.title;
            for ( int j = 0; j < i + 1; j++ )
            {
              fi = QFileInfo( fi.absolutePath() );
              if ( j >= i )
              {
                prefixedTitle = QStringLiteral( "%1/" ).arg( fi.fileName() ) + prefixedTitle;
              }
            }
            project.title = prefixedTitle;
            break;
          }

          case ProjectType::LinkProject:
          {
            break;
          }
        }
      }
    }

    titles.clear();
    duplicateTitles.clear();
  }

  if ( !originalTitles.isEmpty() )
  {
    for ( const auto &[path, title] : std::as_const( originalTitles ).asKeyValueRange() )
    {
      auto match = std::find_if( mProjects.begin(), mProjects.end(), [path, title]( const Project &project ) { return project.path == path && project.title != title; } );
      if ( match != mProjects.end() )
      {
        qsizetype idx = std::distance( mProjects.begin(), match );
        emit dataChanged( index( idx, 0 ), index( idx, 0 ), QList<int>() << Role::ProjectTitleRole );
      }
    }
  }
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

    case ProjectLastOpenedRole:
    {
      return mProjects.at( index.row() ).lastOpened;
    }

    case CloudProjectRole:
    {
      if ( QfCloudProject *cloudProject = getCloudProject( mProjects.at( index.row() ) ) )
      {
        return QVariant::fromValue( cloudProject );
      }

      return QVariant();
    }
  }

  return QVariant();
}

QfCloudProject *QfProjectListModel::getCloudProject( const Project &project ) const
{
  if ( !mCloudProjectsModel )
  {
    return nullptr;
  }

  const QString cloudProjectId = QfCloudUtils::getProjectId( project.path );
  if ( cloudProjectId.isEmpty() )
  {
    return nullptr;
  }

  return mCloudProjectsModel->findProject( cloudProjectId );
}

QString QfProjectListModel::getThumbnailForFilePath( const QString &filePath ) const
{
  QString projectThumbnail = QStringLiteral( "%1.png" ).arg( filePath );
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

  if ( !roles.contains( QfCloudProjectsModel::ColumnRole::LocalPathRole ) )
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

  if ( cloudProject->localPath().isEmpty() )
  {
    if ( match != mProjects.end() )
    {
      qsizetype idx = std::distance( mProjects.begin(), match );
      beginRemoveRows( QModelIndex(), idx, idx );
      mProjects.removeAt( idx );
      endRemoveRows();

      generateUniqueTitles( true );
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

      generateUniqueTitles( true );
    }
  }
}

void QfProjectListModel::addRecentProject( const QString &title, const QString &path )
{
  QList<Project> projects = recentProjects();
  for ( int idx = 0; idx < projects.count(); idx++ )
  {
    if ( projects.at( idx ).path == path )
    {
      projects.removeAt( idx );
      break;
    }
  }

  ProjectType type = ProjectType::LocalProject;
  if ( path.startsWith( QfCloudUtils::localCloudDirectory() ) )
  {
    type = ProjectType::CloudProject;
  }
  else
  {
    const QString suffix = QFileInfo( path ).suffix().toLower();
    if ( !SUPPORTED_PROJECT_EXTENSIONS.contains( suffix ) )
    {
      type = ProjectType::LocalDataset;
    }
  }

  Project project( type, title, path, getThumbnailForFilePath( path ), QDateTime::currentDateTime() );
  projects.prepend( project );
  updateRecentProjects( projects );

  auto match = std::find_if( mProjects.begin(), mProjects.end(), [path]( const Project &project ) { return project.path == path; } );
  if ( match != mProjects.end() )
  {
    qsizetype idx = std::distance( mProjects.begin(), match );
    mProjects[idx].title = project.title;
    mProjects[idx].lastOpened = project.lastOpened;
    emit dataChanged( index( idx, 0 ), index( idx, 0 ), QList<int>() << QfProjectListModel::Role::ProjectTitleRole << QfProjectListModel::Role::ProjectLastOpenedRole );
  }
  else
  {
    beginInsertRows( QModelIndex(), mProjects.size(), mProjects.size() );
    mProjects << project;
    endInsertRows();
  }

  generateUniqueTitles( true );
}

void QfProjectListModel::removeRecentProject( const QString &path )
{
  QList<Project> projects = recentProjects();
  bool removed = false;
  for ( int idx = 0; idx < projects.count(); idx++ )
  {
    if ( projects.at( idx ).path == path )
    {
      projects.removeAt( idx );
      removed = true;
      break;
    }
  }

  if ( removed )
  {
    updateRecentProjects( projects );
  }

  auto match = std::find_if( mProjects.begin(), mProjects.end(), [path]( const Project &project ) { return project.path == path; } );
  if ( match != mProjects.end() )
  {
    bool removeRow = false;
    if ( QFileInfo::exists( path ) )
    {
      QStringList applicationDirectories( QfPlatformUtilities::instance()->applicationDirectory() );
      applicationDirectories.append( QfPlatformUtilities::instance()->additionalApplicationDirectories() );
      removeRow = std::none_of( applicationDirectories.begin(), applicationDirectories.end(), [path]( const QString &applicationDirectory ) { return path.startsWith( applicationDirectory, Qt::CaseInsensitive ); } );
    }
    else
    {
      removeRow = true;
    }

    if ( removeRow )
    {
      qsizetype idx = std::distance( mProjects.begin(), match );
      beginRemoveRows( QModelIndex(), idx, idx );
      mProjects.removeAt( idx );
      endRemoveRows();

      generateUniqueTitles( true );
    }
    else
    {
      qsizetype idx = std::distance( mProjects.begin(), match );
      mProjects[idx].lastOpened = QDateTime();
      emit dataChanged( index( idx, 0 ), index( idx, 0 ), QList<int>() << QfProjectListModel::Role::ProjectLastOpenedRole );
    }
  }
}

QList<QfProjectListModel::Project> QfProjectListModel::recentProjects()
{
  QList<Project> projects;

  const QString localCloudDirectory = QfCloudUtils::localCloudDirectory();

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

    QDateTime lastOpened = settings.value( QStringLiteral( "lastOpened" ) ).toDateTime();
    if ( !lastOpened.isValid() )
    {
      // Last opened detail was not captured until QField 4.4, create a fake value to help sorting
      lastOpened = QDateTime::fromSecsSinceEpoch( projectKeys.count() - i );
    }

    ProjectType type = ProjectType::LocalProject;
    if ( path.startsWith( "http://", Qt::CaseInsensitive ) || path.startsWith( "https://", Qt::CaseInsensitive ) )
    {
      type = ProjectType::LinkProject;
    }
    else if ( path.startsWith( localCloudDirectory ) )
    {
      type = ProjectType::CloudProject;
    }
    else
    {
      const QString suffix = QFileInfo( path ).suffix().toLower();
      if ( !SUPPORTED_PROJECT_EXTENSIONS.contains( suffix ) )
      {
        type = ProjectType::LocalDataset;
      }
    }

    const QString thumbnail = type == ProjectType::LinkProject ? settings.value( QStringLiteral( "thumbnail" ) ).toString() : getThumbnailForFilePath( path );

    projects << Project( type, title, path, thumbnail, lastOpened );
    settings.endGroup();
  }
  settings.endGroup();
  return projects;
}

void QfProjectListModel::updateRecentProjects( const QList<Project> &projects )
{
  QSettings settings;
  settings.remove( QStringLiteral( "/qgis/recentProjects" ) );
  for ( int idx = 0; idx < projects.count(); idx++ )
  {
    settings.beginGroup( QStringLiteral( "/qgis/recentProjects/%1" ).arg( idx ) );
    settings.setValue( QStringLiteral( "title" ), projects.at( idx ).title );
    settings.setValue( QStringLiteral( "path" ), projects.at( idx ).path );
    settings.setValue( QStringLiteral( "thumbnail" ), projects.at( idx ).thumbnail );
    settings.setValue( QStringLiteral( "lastOpened" ), projects.at( idx ).lastOpened );
    settings.endGroup();
  }
}

void QfProjectListModel::saveProjectThumbnail( QgsProject *project, QgsQuickMapCanvasMap *mapCanvas )
{
  if ( !project || !mapCanvas || mapCanvas->isRendering() )
  {
    return;
  }

  const bool isDataset = project->readBoolEntry( QStringLiteral( "QField" ), QStringLiteral( "isDataset" ) );
  const QString filePath = isDataset ? project->readEntry( QStringLiteral( "QField" ), QStringLiteral( "datasetPath" ) ) : project->absoluteFilePath();
  if ( filePath.isEmpty() )
  {
    return;
  }

  const QImage grab = mapCanvas->image();
  if ( grab.isNull() )
  {
    return;
  }

  const int pixels = std::min( grab.width(), grab.height() );
  const QRect rect( ( grab.width() - pixels ) / 2, ( grab.height() - pixels ) / 2, pixels, pixels );
  const QImage image = grab.copy( rect );
  const QString imagePath = QStringLiteral( "%1.png" ).arg( filePath );
  image.save( imagePath );

  auto match = std::find_if( mProjects.begin(), mProjects.end(), [filePath]( const Project &project ) { return project.path == filePath; } );
  if ( match != mProjects.end() )
  {
    qsizetype idx = std::distance( mProjects.begin(), match );
    mProjects[idx].thumbnail = imagePath;
    emit dataChanged( index( idx, 0 ), index( idx, 0 ), QList<int>() << QfProjectListModel::Role::ProjectThumbnailRole );
  }
}

QfProjectSortFilterListModel::QfProjectSortFilterListModel( QObject *parent )
  : QSortFilterProxyModel( parent )
{
  setDynamicSortFilter( true );
  setSortLocaleAware( true );
  sort( 0 );
}

QfProjectListModel *QfProjectSortFilterListModel::projectListModel() const
{
  return mProjectListModel;
}

void QfProjectSortFilterListModel::setProjectListModel( QfProjectListModel *projectListModel )
{
  if ( mProjectListModel == projectListModel )
  {
    return;
  }

  mProjectListModel = projectListModel;
  setSourceModel( mProjectListModel );

  emit projectListModelChanged();
}

int QfProjectSortFilterListModel::limit() const
{
  return mLimit;
}

void QfProjectSortFilterListModel::setLimit( int limit )
{
  if ( mLimit == limit )
  {
    return;
  }

  beginFilterChange();
  mLimit = limit;
  endFilterChange();

  emit limitChanged();
}

bool QfProjectSortFilterListModel::showOpenedOnly() const
{
  return mShowOpenedOnly;
}

void QfProjectSortFilterListModel::setShowOpenedOnly( bool showOpenedOnly )
{
  if ( mShowOpenedOnly == showOpenedOnly )
  {
    return;
  }

  beginFilterChange();
  mShowOpenedOnly = showOpenedOnly;
  endFilterChange();

  emit showOpenedOnlyChanged();
}

int QfProjectSortFilterListModel::rowCount( const QModelIndex &parent ) const
{
  if ( !mProjectListModel || parent.isValid() )
  {
    return 0;
  }

  const int count = QSortFilterProxyModel::rowCount( parent );
  return mLimit > 0 ? std::min( count, mLimit ) : count;
}

void QfProjectSortFilterListModel::reloadModel()
{
  if ( !mProjectListModel )
  {
    beginResetModel();
    endResetModel();
    return;
  }

  mProjectListModel->reloadModel();
}

bool QfProjectSortFilterListModel::lessThan( const QModelIndex &sourceLeft, const QModelIndex &sourceRight ) const
{
  if ( !mProjectListModel )
  {
    return true;
  }

  if ( mShowOpenedOnly )
  {
    const QDateTime leftDateTime = mProjectListModel->data( sourceLeft, QfProjectListModel::Role::ProjectLastOpenedRole ).toDateTime();
    const QDateTime rightDateTime = mProjectListModel->data( sourceRight, QfProjectListModel::Role::ProjectLastOpenedRole ).toDateTime();
    if ( leftDateTime != rightDateTime )
    {
      return rightDateTime < leftDateTime;
    }
  }

  const QString leftTitle = mProjectListModel->data( sourceLeft, QfProjectListModel::Role::ProjectTitleRole ).toString().toLower();
  const QString rightTitle = mProjectListModel->data( sourceRight, QfProjectListModel::Role::ProjectTitleRole ).toString().toLower();
  int compare = QString::localeAwareCompare( leftTitle, rightTitle );
  return compare < 0;
}

bool QfProjectSortFilterListModel::filterAcceptsRow( int source_row, const QModelIndex &source_parent ) const
{
  if ( !mProjectListModel )
  {
    return false;
  }

  if ( mShowOpenedOnly )
  {
    const QDateTime lastOpened = mProjectListModel->data( mProjectListModel->index( source_row, 0 ), QfProjectListModel::Role::ProjectLastOpenedRole ).toDateTime();
    return lastOpened.isValid();
  }

  return true;
}
```


