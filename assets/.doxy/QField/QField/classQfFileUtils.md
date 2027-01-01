

# Class QfFileUtils



[**ClassList**](annotated.md) **>** [**QfFileUtils**](classQfFileUtils.md)








Inherits the following classes: QObject


































## Public Functions

| Type | Name |
| ---: | :--- |
|   | [**QfFileUtils**](#function-qffileutils) (QObject \* parent=nullptr) <br> |
|   | [**~QfFileUtils**](#function-qffileutils) () = default<br> |


## Public Static Functions

| Type | Name |
| ---: | :--- |
|  Q\_INVOKABLE QString | [**absolutePath**](#function-absolutepath) (const QString & filePath) <br>_Returns the absolute path of the folder containing the_ _filePath_ _._ |
|  Q\_INVOKABLE void | [**addImageMetadata**](#function-addimagemetadata) (const QString & imagePath, const [**QfGnssPositionInformation**](classQfGnssPositionInformation.md) & positionInformation) <br> |
|  Q\_INVOKABLE void | [**addImageStamp**](#function-addimagestamp) (const QString & imagePath, const QString & text, const QString & textFormat=QString(), Qgis::TextHorizontalAlignment horizontalAlignment=Qgis::TextHorizontalAlignment::Left, const QString & imageDecoration=QString()) <br> |
|  Q\_INVOKABLE void | [**applyImageSettings**](#function-applyimagesettings) (const QString & imagePath, int maximumSize, int compressionQuality=-1) <br> |
|  Q\_INVOKABLE bool | [**copyFile**](#function-copyfile) (const QString & filePath, const QString & destinationFilePath, bool overwrite=false) <br> |
|  bool | [**copyRecursively**](#function-copyrecursively) (const QString & sourceFolder, const QString & destFolder, QgsFeedback \* feedback=nullptr, bool wipeDestFolder=true) <br> |
|  Q\_INVOKABLE QVariantMap | [**deleteDirectory**](#function-deletedirectory) (const QString & path) <br> |
|  Q\_INVOKABLE QVariantMap | [**deleteFiles**](#function-deletefiles) (const QStringList & filePaths) <br> |
|  Q\_INVOKABLE QByteArray | [**fileChecksum**](#function-filechecksum) (const QString & fileName, const QCryptographicHash::Algorithm hashAlgorithm) <br> |
|  Q\_INVOKABLE QString | [**fileEtag**](#function-fileetag) (const QString & fileName, int partSize=8 \*1024 \*1024) <br> |
|  Q\_INVOKABLE bool | [**fileExists**](#function-fileexists) (const QString & filePath) <br>_Returns true if the_ _filePath_ _exists (false if it's a directory)_ |
|  Q\_INVOKABLE QString | [**fileName**](#function-filename) (const QString & filePath, bool includeSuffix=true) <br>_Returns the filename of a_ _filePath_ _- if no file name exists it's empty._ |
|  Q\_INVOKABLE qint64 | [**fileSize**](#function-filesize) (const QString & filePath) <br>_Returns the size in bytes of the_ _filePath_ _, or -1 if it does not exist._ |
|  Q\_INVOKABLE QString | [**fileSuffix**](#function-filesuffix) (const QString & filePath) <br>_Returns the suffix (extension)_  |
|  Q\_INVOKABLE QVariantMap | [**getFileInfo**](#function-getfileinfo) (const QString & filePath, bool fetchContent=false) <br> |
|  Q\_INVOKABLE bool | [**isDeletable**](#function-isdeletable) (const QString & filePath) <br> |
|  Q\_INVOKABLE bool | [**isImageMimeTypeSupported**](#function-isimagemimetypesupported) (const QString & mimeType) <br>_Returns TRUE if the provided mimetype is a supported image._  |
|  Q\_INVOKABLE bool | [**isWithinProjectDirectory**](#function-iswithinprojectdirectory) (const QString & filePath) <br> |
|  Q\_INVOKABLE QString | [**mimeTypeName**](#function-mimetypename) (const QString & filePath) <br>_Returns the mimetype of a filepath as string._  |
|  Q\_INVOKABLE QString | [**nativeSeparatorsPath**](#function-nativeseparatorspath) (const QString & filePath) <br>_Returns the_ _filePath_ _with '/' separators converted to separators that are appropriate for the underlying operating system._ |
|  Q\_INVOKABLE QByteArray | [**readFileContent**](#function-readfilecontent) (const QString & filePath) <br> |
|  Q\_INVOKABLE QString | [**representFileSize**](#function-representfilesize) (qint64 bytes, bool decimalRepresentation=false) <br>_Returns a human-friendly size from bytes._  |
|  Q\_INVOKABLE QStringList | [**safeUnzip**](#function-safeunzip) (const QString & zipFilename, const QString & dir, bool checkConsistency) <br> |
|  Q\_INVOKABLE bool | [**safeZip**](#function-safezip) (const QString & zipFilename, const QStringList & files, const QString & filesRoot, bool overwrite) <br> |
|  Q\_INVOKABLE QString | [**sanitizeFilePath**](#function-sanitizefilepath) (const QString & filePath, const QString & replacement=QLatin1String("\_")) <br>_Tries to convert the given_ _filePath_ _with path to a cross OS valid file name with path._ |
|  Q\_INVOKABLE QString | [**sanitizeFilePathPart**](#function-sanitizefilepathpart) (const QString & filePathPart, const QString & replacement=QLatin1String("\_")) <br>_Tries to convert the given_ _filePathPart_ _to a cross OS valid file name part._ |
|  QSet&lt; QString &gt; | [**sidecarFilesForPath**](#function-sidecarfilesforpath) (const QString & filePath) <br> |
|  bool | [**unzip**](#function-unzip) (const QString & zipFilename, const QString & dir, QStringList & files, bool checkConsistency) <br> |
|  Q\_INVOKABLE bool | [**writeFileContent**](#function-writefilecontent) (const QString & filePath, const QByteArray & content) <br> |
|  bool | [**zip**](#function-zip) (const QString & zipFilename, const QStringList & files, const QString & filesRoot, bool overwrite) <br> |


























## Public Functions Documentation




### function QfFileUtils 

```C++
explicit QfFileUtils::QfFileUtils (
    QObject * parent=nullptr
) 
```




<hr>



### function ~QfFileUtils 

```C++
QfFileUtils::~QfFileUtils () = default
```




<hr>
## Public Static Functions Documentation




### function absolutePath 

_Returns the absolute path of the folder containing the_ _filePath_ _._
```C++
static Q_INVOKABLE QString QfFileUtils::absolutePath (
    const QString & filePath
) 
```




<hr>



### function addImageMetadata 

```C++
static Q_INVOKABLE void QfFileUtils::addImageMetadata (
    const QString & imagePath,
    const QfGnssPositionInformation & positionInformation
) 
```



Adds positioning metadata to a given image. 

**Parameters:**


* `imagePath` the image path 
* `positionInformation` the GNSS position information used to add metadata details 




        

<hr>



### function addImageStamp 

```C++
static Q_INVOKABLE void QfFileUtils::addImageStamp (
    const QString & imagePath,
    const QString & text,
    const QString & textFormat=QString(),
    Qgis::TextHorizontalAlignment horizontalAlignment=Qgis::TextHorizontalAlignment::Left,
    const QString & imageDecoration=QString()
) 
```



Prints details to a given image. 

**Parameters:**


* `imagePath` the image path 
* `text` the details text 
* `project` an optional project from which custom stamping settings will be retrieved 




        

<hr>



### function applyImageSettings 

```C++
static Q_INVOKABLE void QfFileUtils::applyImageSettings (
    const QString & imagePath,
    int maximumSize,
    int compressionQuality=-1
) 
```



Applies a maximum size and compression quality to a given image. 

**Parameters:**


* `imagePath` the image file path 
* `maximumSize` the maximum width and height size, use 0 for no restriction 
* `compressionQuality` the compression quality (0 to 100), use -1 for no compression 




        

<hr>



### function copyFile 

```C++
static Q_INVOKABLE bool QfFileUtils::copyFile (
    const QString & filePath,
    const QString & destinationFilePath,
    bool overwrite=false
) 
```



Copies the file named _filePath_ to _destinationFilePath_. Use the optional _overwrite_ parameter to allow for the copying process to overwrite an already present destination file. 

**Returns:**

True if the copying operation was successful




**Note:**

Platform restrictions apply:
* On Android: Writing is only permitted within the app's internal storage or properly requested scoped storage locations.
* On iOS: Writing is restricted to the app's sandbox.
* Use [**QfPlatformUtilities.applicationDirectory()**](classQfPlatformUtilities.md#function-applicationdirectory) to get a safe write location. 







        

<hr>



### function copyRecursively 

```C++
static bool QfFileUtils::copyRecursively (
    const QString & sourceFolder,
    const QString & destFolder,
    QgsFeedback * feedback=nullptr,
    bool wipeDestFolder=true
) 
```




<hr>



### function deleteDirectory 

```C++
static Q_INVOKABLE QVariantMap QfFileUtils::deleteDirectory (
    const QString & path
) 
```



Deletes a directory. Only deletes files that pass [**isDeletable()**](classQfFileUtils.md#function-isdeletable) checks and are within the project or cloud directories. If all files within the directory were successfully deleted, the directory itself will be removed. 

**Returns:**

A map with file paths as keys and boolean success status as values 





        

<hr>



### function deleteFiles 

```C++
static Q_INVOKABLE QVariantMap QfFileUtils::deleteFiles (
    const QStringList & filePaths
) 
```



Deletes a list of files with security validation. Only deletes files that pass [**isDeletable()**](classQfFileUtils.md#function-isdeletable) checks and are within the project or cloud directories. 

**Parameters:**


* `filePaths` List of file paths to delete 



**Returns:**

A map with file paths as keys and boolean success status as values 





        

<hr>



### function fileChecksum 

```C++
static Q_INVOKABLE QByteArray QfFileUtils::fileChecksum (
    const QString & fileName,
    const QCryptographicHash::Algorithm hashAlgorithm
) 
```



Returns the checksum of a file. An empty QByteArray will be returned if it cannot be calculated. 

**Parameters:**


* `fileName` file name to get checksum of 
* `hashAlgorithm` hash algorithm (md5, sha1, sha256 etc) 



**Returns:**

QByteArray checksum value 





        

<hr>



### function fileEtag 

```C++
static Q_INVOKABLE QString QfFileUtils::fileEtag (
    const QString & fileName,
    int partSize=8 *1024 *1024
) 
```



Returns an Object Storage (S3) ETag of a file. An empty string will be returned if it cannot be calculated. 

**Parameters:**


* `fileName` file name to get checksum of 
* `partSize` maximum size used to divide the file content into parts 



**Returns:**

QString Etag value 





        

<hr>



### function fileExists 

_Returns true if the_ _filePath_ _exists (false if it's a directory)_
```C++
static Q_INVOKABLE bool QfFileUtils::fileExists (
    const QString & filePath
) 
```




<hr>



### function fileName 

_Returns the filename of a_ _filePath_ _- if no file name exists it's empty._
```C++
static Q_INVOKABLE QString QfFileUtils::fileName (
    const QString & filePath,
    bool includeSuffix=true
) 
```




<hr>



### function fileSize 

_Returns the size in bytes of the_ _filePath_ _, or -1 if it does not exist._
```C++
static Q_INVOKABLE qint64 QfFileUtils::fileSize (
    const QString & filePath
) 
```




<hr>



### function fileSuffix 

_Returns the suffix (extension)_ 
```C++
static Q_INVOKABLE QString QfFileUtils::fileSuffix (
    const QString & filePath
) 
```




<hr>



### function getFileInfo 

```C++
static Q_INVOKABLE QVariantMap QfFileUtils::getFileInfo (
    const QString & filePath,
    bool fetchContent=false
) 
```



Gets detailed information about a file including MD5 hash and metadata. Optionally includes the file content when fetchContent is true. This is useful for file validation, caching, and efficient file handling in QML. 

**Parameters:**


* `filePath` The path to the file 
* `fetchContent` Whether to include the file content in the returned information (default: false) 



**Returns:**

A map containing file metadata and optionally its content 





        

<hr>



### function isDeletable 

```C++
static Q_INVOKABLE bool QfFileUtils::isDeletable (
    const QString & filePath
) 
```



Checks if a file can be safely deleted. Security checks:
* File must be within application or cloud directories
* Only allows deletion of specific file types
* Prevents deletion of folders, project files 

**Parameters:**


  * `filePath` The path to check for deletion eligibility 



**Returns:**

True if the file can be safely deleted, false otherwise 







        

<hr>



### function isImageMimeTypeSupported 

_Returns TRUE if the provided mimetype is a supported image._ 
```C++
static Q_INVOKABLE bool QfFileUtils::isImageMimeTypeSupported (
    const QString & mimeType
) 
```




<hr>



### function isWithinProjectDirectory 

```C++
static Q_INVOKABLE bool QfFileUtils::isWithinProjectDirectory (
    const QString & filePath
) 
```



Checks if a file path is securely within the current project directory. Security measures:
* Prevents directory traversal attacks using path normalization
* Handles symbolic links that could escape project boundaries
* Supports cross-platform path comparisons (Windows, macOS, Linux, Android, iOS)
* Validates non-existent files safely for write operations
* Prevents partial directory matching by enforcing complete path containment






**Parameters:**


* `filePath` The path to check 



**Returns:**

True if the path is safely within the current project directory 





        

<hr>



### function mimeTypeName 

_Returns the mimetype of a filepath as string._ 
```C++
static Q_INVOKABLE QString QfFileUtils::mimeTypeName (
    const QString & filePath
) 
```




<hr>



### function nativeSeparatorsPath 

_Returns the_ _filePath_ _with '/' separators converted to separators that are appropriate for the underlying operating system._
```C++
static Q_INVOKABLE QString QfFileUtils::nativeSeparatorsPath (
    const QString & filePath
) 
```




<hr>



### function readFileContent 

```C++
static Q_INVOKABLE QByteArray QfFileUtils::readFileContent (
    const QString & filePath
) 
```



Reads the entire content of a file and returns it as a byte array. 

**Parameters:**


* `filePath` The path to the file to be read 



**Returns:**

The file content as a QByteArray 





        

<hr>



### function representFileSize 

_Returns a human-friendly size from bytes._ 
```C++
static Q_INVOKABLE QString QfFileUtils::representFileSize (
    qint64 bytes,
    bool decimalRepresentation=false
) 
```




<hr>



### function safeUnzip 

```C++
static Q_INVOKABLE QStringList QfFileUtils::safeUnzip (
    const QString & zipFilename,
    const QString & dir,
    bool checkConsistency
) 
```




<hr>



### function safeZip 

```C++
static Q_INVOKABLE bool QfFileUtils::safeZip (
    const QString & zipFilename,
    const QStringList & files,
    const QString & filesRoot,
    bool overwrite
) 
```




<hr>



### function sanitizeFilePath 

_Tries to convert the given_ _filePath_ _with path to a cross OS valid file name with path._
```C++
static Q_INVOKABLE QString QfFileUtils::sanitizeFilePath (
    const QString & filePath,
    const QString & replacement=QLatin1String("_")
) 
```




<hr>



### function sanitizeFilePathPart 

_Tries to convert the given_ _filePathPart_ _to a cross OS valid file name part._
```C++
static Q_INVOKABLE QString QfFileUtils::sanitizeFilePathPart (
    const QString & filePathPart,
    const QString & replacement=QLatin1String("_")
) 
```




<hr>



### function sidecarFilesForPath 

```C++
static QSet< QString > QfFileUtils::sidecarFilesForPath (
    const QString & filePath
) 
```



Returns the existing files accompanying _filePath_ which carry no meaning on their own and must therefore follow it wherever it goes - when shared, exported, moved into an attachment folder or deleted.


This extends QgsFileUtils::sidecarFilesForPath(), which resolves companion files by asking the registered data providers and so covers datasets only, with additional files that are relevant to QField. 


        

<hr>



### function unzip 

```C++
static bool QfFileUtils::unzip (
    const QString & zipFilename,
    const QString & dir,
    QStringList & files,
    bool checkConsistency
) 
```



Unzip a zip file in an output directory. 

**Parameters:**


* `zip` The zip filename 
* `dir` The output directory 
* `files` The absolute path of unzipped files 
* `checkConsistency` Perform additional stricter consistency checks on the archive, and error if they fail (since QGIS 3.30) 
* `restricted` 



**Returns:**

FALSE if the zip filename does not exist, the output directory does not exist or is not writable. 





        

<hr>



### function writeFileContent 

```C++
static Q_INVOKABLE bool QfFileUtils::writeFileContent (
    const QString & filePath,
    const QByteArray & content
) 
```



Writes content to a file. 

**Parameters:**


* `filePath` The path to the file to be written 
* `content` The content to write to the file 



**Returns:**

True if the write operation was successful, false otherwise




**Note:**

Platform restrictions apply:
* On Android: Writing is only permitted within the app's internal storage or properly requested scoped storage locations.
* On iOS: Writing is restricted to the app's sandbox.
* Use [**QfPlatformUtilities.applicationDirectory()**](classQfPlatformUtilities.md#function-applicationdirectory) to get a safe write location. 







        

<hr>



### function zip 

```C++
static bool QfFileUtils::zip (
    const QString & zipFilename,
    const QStringList & files,
    const QString & filesRoot,
    bool overwrite
) 
```



Zip the list of files in the zip file. If the zip file already exists (and overwrite is false) or is empty, an error is returned. If an input file does not exist, an error is also returned. 

**Parameters:**


* `zip` The zip filename 
* `files` The absolute path to files to embed within the zip 
* `overwrite` Set to true to allow overwriting existing files 



**Returns:**

True if the operation was successful 





        

<hr>

------------------------------
The documentation for this class was generated from the following file `src/core/utils/qffileutils.h`

