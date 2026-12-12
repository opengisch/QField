

# Class QfCloudError



[**ClassList**](annotated.md) **>** [**QfCloudError**](classQfCloudError.md)






















## Public Types

| Type | Name |
| ---: | :--- |
| enum  | [**ErrorCode**](#enum-errorcode)  <br> |












## Public Properties

| Type | Name |
| ---: | :--- |
| property QString | [**category**](classQfCloudError.md#property-category-12)  <br> |
| property QString | [**documentationLink**](classQfCloudError.md#property-documentationlink-12)  <br> |
| property bool | [**hasError**](classQfCloudError.md#property-haserror-12)  <br> |
| property int | [**httpCode**](classQfCloudError.md#property-httpcode-12)  <br> |
| property QString | [**message**](classQfCloudError.md#property-message-12)  <br> |
| property QNetworkReply::NetworkError | [**networkError**](classQfCloudError.md#property-networkerror-12)  <br> |
| property ErrorCode | [**qfcCode**](classQfCloudError.md#property-qfccode-12)  <br> |
| property QString | [**rawMessage**](classQfCloudError.md#property-rawmessage-12)  <br> |








## Public Functions

| Type | Name |
| ---: | :--- |
|   | [**QfCloudError**](#function-qfclouderror-13) () <br> |
|   | [**QfCloudError**](#function-qfclouderror-23) (const QString & errorMessage) <br> |
|   | [**QfCloudError**](#function-qfclouderror-33) (QNetworkReply \* reply) <br> |
|  QString | [**category**](#function-category-22) () const<br> |
|  QString | [**documentationLink**](#function-documentationlink-22) () const<br> |
|  bool | [**hasError**](#function-haserror-22) () const<br> |
|  int | [**httpCode**](#function-httpcode-22) () const<br> |
|  QString | [**message**](#function-message-22) () const<br> |
|  QNetworkReply::NetworkError | [**networkError**](#function-networkerror-22) () const<br> |
|  bool | [**operator!=**](#function-operator) (const [**QfCloudError**](classQfCloudError.md) & other) const<br> |
|  bool | [**operator==**](#function-operator_1) (const [**QfCloudError**](classQfCloudError.md) & other) const<br> |
|  ErrorCode | [**qfcCode**](#function-qfccode-22) () const<br> |
|  QString | [**rawMessage**](#function-rawmessage-22) () const<br> |


## Public Static Functions

| Type | Name |
| ---: | :--- |
|  ErrorCode | [**stringToQfcCode**](#function-stringtoqfccode) (const QString & string) <br> |


























## Public Types Documentation




### enum ErrorCode 

```C++
enum QfCloudError::ErrorCode {
    NoError,
    UnknownError,
    StatusNotOk,
    EmptyContent,
    ObjectNotFound,
    ApiError,
    ValidationError,
    MultipleProjects,
    InvalidDeltafile,
    NoQgisProject,
    InvalidJob,
    QgisExportError,
    QgisCannotOpenProject,
    OverQuota,
    PermissionDeniedPlanInsufficient,
    NotAuthenticated,
    AuthenticationFailed,
    TokenAuthenticationFailed,
    TooManyFailedLoginAttempts,
    PermissionDenied,
    MultipleContents,
    RestrictedProjectModification
};
```




<hr>
## Public Properties Documentation




### property category [1/2]

```C++
QString QfCloudError::category;
```




<hr>



### property documentationLink [1/2]

```C++
QString QfCloudError::documentationLink;
```




<hr>



### property hasError [1/2]

```C++
bool QfCloudError::hasError;
```




<hr>



### property httpCode [1/2]

```C++
int QfCloudError::httpCode;
```




<hr>



### property message [1/2]

```C++
QString QfCloudError::message;
```




<hr>



### property networkError [1/2]

```C++
QNetworkReply::NetworkError QfCloudError::networkError;
```




<hr>



### property qfcCode [1/2]

```C++
ErrorCode QfCloudError::qfcCode;
```




<hr>



### property rawMessage [1/2]

```C++
QString QfCloudError::rawMessage;
```




<hr>
## Public Functions Documentation




### function QfCloudError [1/3]

```C++
inline QfCloudError::QfCloudError () 
```




<hr>



### function QfCloudError [2/3]

```C++
QfCloudError::QfCloudError (
    const QString & errorMessage
) 
```




<hr>



### function QfCloudError [3/3]

```C++
QfCloudError::QfCloudError (
    QNetworkReply * reply
) 
```




<hr>



### function category [2/2]

```C++
inline QString QfCloudError::category () const
```




<hr>



### function documentationLink [2/2]

```C++
QString QfCloudError::documentationLink () const
```




<hr>



### function hasError [2/2]

```C++
bool QfCloudError::hasError () const
```




<hr>



### function httpCode [2/2]

```C++
inline int QfCloudError::httpCode () const
```




<hr>



### function message [2/2]

```C++
inline QString QfCloudError::message () const
```




<hr>



### function networkError [2/2]

```C++
inline QNetworkReply::NetworkError QfCloudError::networkError () const
```




<hr>



### function operator!= 

```C++
inline bool QfCloudError::operator!= (
    const QfCloudError & other
) const
```




<hr>



### function operator== 

```C++
inline bool QfCloudError::operator== (
    const QfCloudError & other
) const
```




<hr>



### function qfcCode [2/2]

```C++
inline ErrorCode QfCloudError::qfcCode () const
```




<hr>



### function rawMessage [2/2]

```C++
inline QString QfCloudError::rawMessage () const
```




<hr>
## Public Static Functions Documentation




### function stringToQfcCode 

```C++
static ErrorCode QfCloudError::stringToQfcCode (
    const QString & string
) 
```




<hr>

------------------------------
The documentation for this class was generated from the following file `src/core/qfieldcloud/qfcloudconnection.h`

