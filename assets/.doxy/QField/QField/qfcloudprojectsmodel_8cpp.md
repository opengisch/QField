

# File qfcloudprojectsmodel.cpp



[**FileList**](files.md) **>** [**core**](dir_aebb8dcc11953d78e620bbef0b9e2183.md) **>** [**qfieldcloud**](dir_d27ac98b23548f5810403c734ce9817b.md) **>** [**qfcloudprojectsmodel.cpp**](qfcloudprojectsmodel_8cpp.md)

[Go to the source code of this file](qfcloudprojectsmodel_8cpp_source.md)



* `#include "qfcloudconnection.h"`
* `#include "qfcloudproject.h"`
* `#include "qfcloudprojectsmodel.h"`
* `#include "qfcloudutils.h"`
* `#include "qfdeltafilewrapper.h"`
* `#include "qflayerobserver.h"`
* `#include <QDir>`
* `#include <QDirIterator>`
* `#include <QJsonArray>`
* `#include <QJsonDocument>`
* `#include <QJsonObject>`
* `#include <QNetworkReply>`
* `#include <QRegularExpression>`
* `#include <QSettings>`
* `#include <QTemporaryFile>`
* `#include <qgis.h>`
* `#include <qgsapplication.h>`
* `#include <qgsexpressioncontextutils.h>`
* `#include <qgslocalizeddatapathregistry.h>`
* `#include <qgsmessagelog.h>`
* `#include <qgsnetworkaccessmanager.h>`
* `#include <qgsproject.h>`
* `#include <qgsproviderregistry.h>`
* `#include <algorithm>`


































































------------------------------
The documentation for this class was generated from the following file `src/core/qfieldcloud/qfcloudprojectsmodel.cpp`

