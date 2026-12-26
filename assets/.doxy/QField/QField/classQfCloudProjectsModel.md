

# Class QfCloudProjectsModel



[**ClassList**](annotated.md) **>** [**QfCloudProjectsModel**](classQfCloudProjectsModel.md)








Inherits the following classes: QAbstractListModel














## Public Types

| Type | Name |
| ---: | :--- |
| enum  | [**ColumnRole**](#enum-columnrole)  <br> |
| enum  | [**ProjectsRequestAttribute**](#enum-projectsrequestattribute)  <br>_Attributes controlling fetching of projects._  |












## Public Properties

| Type | Name |
| ---: | :--- |
| property QSet&lt; QString &gt; | [**busyProjectIds**](classQfCloudProjectsModel.md#property-busyprojectids-12)  <br>_Currently busy project ids._  |
| property [**QfCloudConnection**](classQfCloudConnection.md) \* | [**cloudConnection**](classQfCloudProjectsModel.md#property-cloudconnection-12)  <br>_The current cloud connection._  |
| property [**QfCloudProject**](classQfCloudProject.md) \* | [**currentProject**](classQfCloudProjectsModel.md#property-currentproject-12)  <br>_The current cloud project. (null for non-cloud projects)._  |
| property QString | [**currentProjectId**](classQfCloudProjectsModel.md#property-currentprojectid-12)  <br>_The current cloud project id of the currently opened project (empty string for non-cloud projects)._  |
| property [**QgsGpkgFlusher**](classQgsGpkgFlusher.md) \* | [**gpkgFlusher**](classQfCloudProjectsModel.md#property-gpkgflusher-12)  <br>_The current geopackage flusher._  |
| property bool | [**hasTemplates**](classQfCloudProjectsModel.md#property-hastemplates-12)  <br> |
| property bool | [**isCreating**](classQfCloudProjectsModel.md#property-iscreating-12)  <br>_Returns TRUE whether the model is creating a project._  |
| property bool | [**isRefreshing**](classQfCloudProjectsModel.md#property-isrefreshing-12)  <br>_Returns TRUE whether the model is being refreshed._  |
| property [**QfLayerObserver**](classQfLayerObserver.md) \* | [**layerObserver**](classQfCloudProjectsModel.md#property-layerobserver-12)  <br>_The current layer observer._  |




## Public Signals

| Type | Name |
| ---: | :--- |
| signal void | [**busyProjectIdsChanged**](classQfCloudProjectsModel.md#signal-busyprojectidschanged)  <br> |
| signal void | [**cloudConnectionChanged**](classQfCloudProjectsModel.md#signal-cloudconnectionchanged)  <br> |
| signal void | [**currentProjectChanged**](classQfCloudProjectsModel.md#signal-currentprojectchanged)  <br> |
| signal void | [**currentProjectIdChanged**](classQfCloudProjectsModel.md#signal-currentprojectidchanged)  <br> |
| signal void | [**gpkgFlusherChanged**](classQfCloudProjectsModel.md#signal-gpkgflusherchanged)  <br> |
| signal void | [**hasTemplatesChanged**](classQfCloudProjectsModel.md#signal-hastemplateschanged)  <br> |
| signal void | [**isCreatingChanged**](classQfCloudProjectsModel.md#signal-iscreatingchanged)  <br> |
| signal void | [**isRefreshingChanged**](classQfCloudProjectsModel.md#signal-isrefreshingchanged)  <br> |
| signal void | [**layerObserverChanged**](classQfCloudProjectsModel.md#signal-layerobserverchanged)  <br> |
| signal void | [**localProjectsUpdated**](classQfCloudProjectsModel.md#signal-localprojectsupdated)  <br> |
| signal void | [**projectAppended**](classQfCloudProjectsModel.md#signal-projectappended) (const QString & projectId, const bool hasError=false, const [**QfCloudError**](classQfCloudError.md) & error=[**QfCloudError**](classQfCloudError.md)()) <br> |
| signal void | [**projectCreated**](classQfCloudProjectsModel.md#signal-projectcreated) (const QString & projectId, const QString & fromProjectId, const bool hasError, const [**QfCloudError**](classQfCloudError.md) & error=[**QfCloudError**](classQfCloudError.md)()) <br> |
| signal void | [**projectDownloaded**](classQfCloudProjectsModel.md#signal-projectdownloaded) (const QString & projectId, const QString & projectName, const QString & projectOwner, const bool hasError=false, const [**QfCloudError**](classQfCloudError.md) & error=[**QfCloudError**](classQfCloudError.md)()) <br> |
| signal void | [**projectUploaded**](classQfCloudProjectsModel.md#signal-projectuploaded) (const QString & projectId) <br> |
| signal void | [**projectsAppended**](classQfCloudProjectsModel.md#signal-projectsappended) (const QString & owner, const QString & search, const bool hasError=false, const [**QfCloudError**](classQfCloudError.md) & error=[**QfCloudError**](classQfCloudError.md)()) <br> |
| signal void | [**pushFinished**](classQfCloudProjectsModel.md#signal-pushfinished) (const QString & projectId, bool isDownloadingProject, bool hasError=false, const [**QfCloudError**](classQfCloudError.md) & error=[**QfCloudError**](classQfCloudError.md)()) <br> |
| signal void | [**warning**](classQfCloudProjectsModel.md#signal-warning) (const QString & message) <br> |




## Public Functions

| Type | Name |
| ---: | :--- |
|   | [**QfCloudProjectsModel**](#function-qfcloudprojectsmodel) () <br> |
|  Q\_INVOKABLE void | [**appendProject**](#function-appendproject) (const QString & projectId, bool forceRefresh=false) <br>_Fetches a cloud project for a given_ _projectId_ _and appends it to the model._ |
|  Q\_INVOKABLE void | [**appendProjects**](#function-appendprojects) (const QString & owner, const QString & search, int projectFetchOffset=0) <br>_Fetches all cloud projects tied to a given_ _search_ _term and/or__owner_ _name._ |
|  QSet&lt; QString &gt; | [**busyProjectIds**](#function-busyprojectids-22) () const<br>_Returns a set containing the currently busy project ids._  |
|  [**QfCloudConnection**](classQfCloudConnection.md) \* | [**cloudConnection**](#function-cloudconnection-22) () const<br>_Returns the currently used cloud connection._  |
|  Q\_INVOKABLE void | [**createProject**](#function-createproject) (const QString & name, const QString & description=QString(), const QString & fromProjectId=QString(), const QString & owner=QString()) <br> |
|  [**QfCloudProject**](classQfCloudProject.md) \* | [**currentProject**](#function-currentproject-22) () const<br>_Returns the cloud project of the currently oepened project or NULL for non-cloud projects._  |
|  QString | [**currentProjectId**](#function-currentprojectid-22) () const<br>_Returns the cloud project id of the currently opened project._  |
|  QVariant | [**data**](#function-data) (const QModelIndex & index, int role) override const<br>_Returns the data at given_ _index_ _with given__role_ _._ |
|  Q\_INVOKABLE bool | [**discardLocalChangesFromCurrentProject**](#function-discardlocalchangesfromcurrentproject) () <br>_Discards the delta records of the current cloud project._  |
|  Q\_INVOKABLE [**QfCloudProject**](classQfCloudProject.md) \* | [**findProject**](#function-findproject) (const QString & projectId) const<br>_Return the cloud project for a given_ _projectId_ _._ |
|  [**QgsGpkgFlusher**](classQgsGpkgFlusher.md) \* | [**gpkgFlusher**](#function-gpkgflusher-22) () const<br>_Returns the geopackage flusher._  |
|  bool | [**hasTemplates**](#function-hastemplates-22) () const<br> |
|  bool | [**isCreating**](#function-iscreating-22) () const<br>_Returns TRUE whether the model is being refreshed._  |
|  bool | [**isRefreshing**](#function-isrefreshing-22) () const<br>_Returns TRUE whether the model is being refreshed._  |
|  [**QfLayerObserver**](classQfLayerObserver.md) \* | [**layerObserver**](#function-layerobserver-22) () const<br>_Returns the currently used layer observer._  |
|  Q\_INVOKABLE void | [**projectCancelDownload**](#function-projectcanceldownload) (const QString & projectId) <br>_Cancels ongoing cloud project download with_ _projectId_ _._ |
|  Q\_INVOKABLE void | [**projectPackageAndDownload**](#function-projectpackageanddownload) (const QString & projectId) <br>_Downloads a cloud project with given_ _projectId_ _and all of its files._ |
|  Q\_INVOKABLE void | [**projectPush**](#function-projectpush) (const QString & projectId, const bool shouldDownloadUpdates) <br>_Pushes all local deltas for given_ _projectId_ _. If__shouldDownloadUpdates_ _is true, also calls_`downloadProject` _._ |
|  Q\_INVOKABLE void | [**refreshProjectsList**](#function-refreshprojectslist) (bool shouldResetModel=true, int projectFetchOffset=0) <br> |
|  Q\_INVOKABLE void | [**removeLocalProject**](#function-removelocalproject) (const QString & projectId) <br>_Remove local cloud project with given_ _projectId_ _from the device storage._ |
|  Q\_INVOKABLE bool | [**revertLocalChangeFromCurrentProject**](#function-revertlocalchangefromcurrentproject) (const QString & deltaUuid) <br>_Reverts a single delta of the current cloud project with the given_ _deltaUuid_ _, along with the later deltas of the same feature._ |
|  Q\_INVOKABLE bool | [**revertLocalChangesFromCurrentProject**](#function-revertlocalchangesfromcurrentproject) () <br>_Reverts the deltas of the current cloud project. The changes would applied in reverse order and opposite methods, e.g. "delete" becomes "create"._  |
|  QHash&lt; int, QByteArray &gt; | [**roleNames**](#function-rolenames) () override const<br>_Returns the model role names._  |
|  int | [**rowCount**](#function-rowcount) (const QModelIndex & parent) override const<br>_Returns number of rows._  |
|  void | [**setCloudConnection**](#function-setcloudconnection) ([**QfCloudConnection**](classQfCloudConnection.md) \* cloudConnection) <br>_Sets the cloud connection._  |
|  void | [**setCurrentProjectId**](#function-setcurrentprojectid) (const QString & currentProjectId) <br>_Sets the cloud project id of the currently opened project._  |
|  void | [**setGpkgFlusher**](#function-setgpkgflusher) ([**QgsGpkgFlusher**](classQgsGpkgFlusher.md) \* flusher) <br>_Sets the geopackage flusher._  |
|  void | [**setLayerObserver**](#function-setlayerobserver) ([**QfLayerObserver**](classQfLayerObserver.md) \* layerObserver) <br>_Sets the layer observer._  |
|  Q\_INVOKABLE QStringList | [**uniqueOwners**](#function-uniqueowners) () const<br>_Returns a list of unique project owners, excluding projects where the user has access only through public visibility._  |




























## Public Types Documentation




### enum ColumnRole 

```C++
enum QfCloudProjectsModel::ColumnRole {
    IdRole = Qt::UserRole + 1,
    OwnerRole,
    PublicRole,
    FeaturedRole,
    NameRole,
    DescriptionRole,
    ModificationRole,
    CheckoutRole,
    StatusRole,
    ProjectOutdatedRole,
    ProjectFileOutdatedRole,
    ErrorStatusRole,
    ErrorRole,
    DownloadProgressRole,
    DownloadSizeRole,
    PackagingStatusRole,
    PackagedLayerErrorsRole,
    PushDeltaProgressRole,
    PushDeltaStatusRole,
    LocalDeltasCountRole,
    LocalPathRole,
    LastLocalExportedAtRole,
    LastLocalPushDeltasRole,
    UserRoleRole,
    UserRoleOriginRole,
    ProjectTypeRole
};
```




<hr>



### enum ProjectsRequestAttribute 

_Attributes controlling fetching of projects._ 
```C++
enum QfCloudProjectsModel::ProjectsRequestAttribute {
    FetchPublicProjects = QNetworkRequest::User + 1,
    ProjectsFetchOffset = QNetworkRequest::User + 2,
    ResetModel = QNetworkRequest::User + 3,
    ProjectId = QNetworkRequest::User + 4,
    ProjectOwnerName = QNetworkRequest::User + 5,
    ProjectSearchTerm = QNetworkRequest::User + 6,
    FromProjectId = QNetworkRequest::User + 7
};
```




<hr>
## Public Properties Documentation




### property busyProjectIds [1/2]

_Currently busy project ids._ 
```C++
QSet<QString> QfCloudProjectsModel::busyProjectIds;
```




<hr>



### property cloudConnection [1/2]

_The current cloud connection._ 
```C++
QfCloudConnection * QfCloudProjectsModel::cloudConnection;
```




<hr>



### property currentProject [1/2]

_The current cloud project. (null for non-cloud projects)._ 
```C++
QfCloudProject * QfCloudProjectsModel::currentProject;
```




<hr>



### property currentProjectId [1/2]

_The current cloud project id of the currently opened project (empty string for non-cloud projects)._ 
```C++
QString QfCloudProjectsModel::currentProjectId;
```




<hr>



### property gpkgFlusher [1/2]

_The current geopackage flusher._ 
```C++
QgsGpkgFlusher * QfCloudProjectsModel::gpkgFlusher;
```




<hr>



### property hasTemplates [1/2]

```C++
bool QfCloudProjectsModel::hasTemplates;
```




<hr>



### property isCreating [1/2]

_Returns TRUE whether the model is creating a project._ 
```C++
bool QfCloudProjectsModel::isCreating;
```




<hr>



### property isRefreshing [1/2]

_Returns TRUE whether the model is being refreshed._ 
```C++
bool QfCloudProjectsModel::isRefreshing;
```




<hr>



### property layerObserver [1/2]

_The current layer observer._ 
```C++
QfLayerObserver * QfCloudProjectsModel::layerObserver;
```




<hr>
## Public Signals Documentation




### signal busyProjectIdsChanged 

```C++
void QfCloudProjectsModel::busyProjectIdsChanged;
```




<hr>



### signal cloudConnectionChanged 

```C++
void QfCloudProjectsModel::cloudConnectionChanged;
```




<hr>



### signal currentProjectChanged 

```C++
void QfCloudProjectsModel::currentProjectChanged;
```




<hr>



### signal currentProjectIdChanged 

```C++
void QfCloudProjectsModel::currentProjectIdChanged;
```




<hr>



### signal gpkgFlusherChanged 

```C++
void QfCloudProjectsModel::gpkgFlusherChanged;
```




<hr>



### signal hasTemplatesChanged 

```C++
void QfCloudProjectsModel::hasTemplatesChanged;
```




<hr>



### signal isCreatingChanged 

```C++
void QfCloudProjectsModel::isCreatingChanged;
```




<hr>



### signal isRefreshingChanged 

```C++
void QfCloudProjectsModel::isRefreshingChanged;
```




<hr>



### signal layerObserverChanged 

```C++
void QfCloudProjectsModel::layerObserverChanged;
```




<hr>



### signal localProjectsUpdated 

```C++
void QfCloudProjectsModel::localProjectsUpdated;
```




<hr>



### signal projectAppended 

```C++
void QfCloudProjectsModel::projectAppended;
```




<hr>



### signal projectCreated 

```C++
void QfCloudProjectsModel::projectCreated;
```




<hr>



### signal projectDownloaded 

```C++
void QfCloudProjectsModel::projectDownloaded;
```




<hr>



### signal projectUploaded 

```C++
void QfCloudProjectsModel::projectUploaded;
```




<hr>



### signal projectsAppended 

```C++
void QfCloudProjectsModel::projectsAppended;
```




<hr>



### signal pushFinished 

```C++
void QfCloudProjectsModel::pushFinished;
```




<hr>



### signal warning 

```C++
void QfCloudProjectsModel::warning;
```




<hr>
## Public Functions Documentation




### function QfCloudProjectsModel 

```C++
QfCloudProjectsModel::QfCloudProjectsModel () 
```




<hr>



### function appendProject 

_Fetches a cloud project for a given_ _projectId_ _and appends it to the model._
```C++
Q_INVOKABLE void QfCloudProjectsModel::appendProject (
    const QString & projectId,
    bool forceRefresh=false
) 
```




<hr>



### function appendProjects 

_Fetches all cloud projects tied to a given_ _search_ _term and/or__owner_ _name._
```C++
Q_INVOKABLE void QfCloudProjectsModel::appendProjects (
    const QString & owner,
    const QString & search,
    int projectFetchOffset=0
) 
```




<hr>



### function busyProjectIds [2/2]

_Returns a set containing the currently busy project ids._ 
```C++
QSet< QString > QfCloudProjectsModel::busyProjectIds () const
```




<hr>



### function cloudConnection [2/2]

_Returns the currently used cloud connection._ 
```C++
QfCloudConnection * QfCloudProjectsModel::cloudConnection () const
```




<hr>



### function createProject 

```C++
Q_INVOKABLE void QfCloudProjectsModel::createProject (
    const QString & name,
    const QString & description=QString(),
    const QString & fromProjectId=QString(),
    const QString & owner=QString()
) 
```



Transform a locally-stored project into a cloud project by uploading its content to the QFieldCloud server.


The converted project will then be removed from the local storage in favor of a newly packaged cloud project downloaded from the server.


The project is owned by _owner_, which defaults to the logged in user when left empty. 


        

<hr>



### function currentProject [2/2]

_Returns the cloud project of the currently oepened project or NULL for non-cloud projects._ 
```C++
QfCloudProject * QfCloudProjectsModel::currentProject () const
```




<hr>



### function currentProjectId [2/2]

_Returns the cloud project id of the currently opened project._ 
```C++
QString QfCloudProjectsModel::currentProjectId () const
```




<hr>



### function data 

_Returns the data at given_ _index_ _with given__role_ _._
```C++
QVariant QfCloudProjectsModel::data (
    const QModelIndex & index,
    int role
) override const
```




<hr>



### function discardLocalChangesFromCurrentProject 

_Discards the delta records of the current cloud project._ 
```C++
Q_INVOKABLE bool QfCloudProjectsModel::discardLocalChangesFromCurrentProject () 
```




<hr>



### function findProject 

_Return the cloud project for a given_ _projectId_ _._
```C++
Q_INVOKABLE QfCloudProject * QfCloudProjectsModel::findProject (
    const QString & projectId
) const
```




<hr>



### function gpkgFlusher [2/2]

_Returns the geopackage flusher._ 
```C++
inline QgsGpkgFlusher * QfCloudProjectsModel::gpkgFlusher () const
```




<hr>



### function hasTemplates [2/2]

```C++
bool QfCloudProjectsModel::hasTemplates () const
```



Returns TRUE if the source model contains at least one template project, regardless of the currently applied filters. 


        

<hr>



### function isCreating [2/2]

_Returns TRUE whether the model is being refreshed._ 
```C++
inline bool QfCloudProjectsModel::isCreating () const
```




<hr>



### function isRefreshing [2/2]

_Returns TRUE whether the model is being refreshed._ 
```C++
inline bool QfCloudProjectsModel::isRefreshing () const
```




<hr>



### function layerObserver [2/2]

_Returns the currently used layer observer._ 
```C++
QfLayerObserver * QfCloudProjectsModel::layerObserver () const
```




<hr>



### function projectCancelDownload 

_Cancels ongoing cloud project download with_ _projectId_ _._
```C++
Q_INVOKABLE void QfCloudProjectsModel::projectCancelDownload (
    const QString & projectId
) 
```




<hr>



### function projectPackageAndDownload 

_Downloads a cloud project with given_ _projectId_ _and all of its files._
```C++
Q_INVOKABLE void QfCloudProjectsModel::projectPackageAndDownload (
    const QString & projectId
) 
```




<hr>



### function projectPush 

_Pushes all local deltas for given_ _projectId_ _. If__shouldDownloadUpdates_ _is true, also calls_`downloadProject` _._
```C++
Q_INVOKABLE void QfCloudProjectsModel::projectPush (
    const QString & projectId,
    const bool shouldDownloadUpdates
) 
```




<hr>



### function refreshProjectsList 

```C++
Q_INVOKABLE void QfCloudProjectsModel::refreshProjectsList (
    bool shouldResetModel=true,
    int projectFetchOffset=0
) 
```



Requests the cloud projects list from the server. 

**Parameters:**


* `shouldResetModel` set to TRUE to reset the model 
* `projectFetchOffset` offset for pagination 




        

<hr>



### function removeLocalProject 

_Remove local cloud project with given_ _projectId_ _from the device storage._
```C++
Q_INVOKABLE void QfCloudProjectsModel::removeLocalProject (
    const QString & projectId
) 
```




<hr>



### function revertLocalChangeFromCurrentProject 

_Reverts a single delta of the current cloud project with the given_ _deltaUuid_ _, along with the later deltas of the same feature._
```C++
Q_INVOKABLE bool QfCloudProjectsModel::revertLocalChangeFromCurrentProject (
    const QString & deltaUuid
) 
```




<hr>



### function revertLocalChangesFromCurrentProject 

_Reverts the deltas of the current cloud project. The changes would applied in reverse order and opposite methods, e.g. "delete" becomes "create"._ 
```C++
Q_INVOKABLE bool QfCloudProjectsModel::revertLocalChangesFromCurrentProject () 
```




<hr>



### function roleNames 

_Returns the model role names._ 
```C++
QHash< int, QByteArray > QfCloudProjectsModel::roleNames () override const
```




<hr>



### function rowCount 

_Returns number of rows._ 
```C++
int QfCloudProjectsModel::rowCount (
    const QModelIndex & parent
) override const
```




<hr>



### function setCloudConnection 

_Sets the cloud connection._ 
```C++
void QfCloudProjectsModel::setCloudConnection (
    QfCloudConnection * cloudConnection
) 
```




<hr>



### function setCurrentProjectId 

_Sets the cloud project id of the currently opened project._ 
```C++
void QfCloudProjectsModel::setCurrentProjectId (
    const QString & currentProjectId
) 
```




<hr>



### function setGpkgFlusher 

_Sets the geopackage flusher._ 
```C++
void QfCloudProjectsModel::setGpkgFlusher (
    QgsGpkgFlusher * flusher
) 
```




<hr>



### function setLayerObserver 

_Sets the layer observer._ 
```C++
void QfCloudProjectsModel::setLayerObserver (
    QfLayerObserver * layerObserver
) 
```




<hr>



### function uniqueOwners 

_Returns a list of unique project owners, excluding projects where the user has access only through public visibility._ 
```C++
Q_INVOKABLE QStringList QfCloudProjectsModel::uniqueOwners () const
```




<hr>

------------------------------
The documentation for this class was generated from the following file `src/core/qfieldcloud/qfcloudprojectsmodel.h`

