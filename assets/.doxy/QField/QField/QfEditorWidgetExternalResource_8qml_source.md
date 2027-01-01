

# File QfEditorWidgetExternalResource.qml

[**File List**](files.md) **>** [**editorwidgets**](dir_aa4aab3cdee284f0e217d9df55b13787.md) **>** [**QfEditorWidgetExternalResource.qml**](QfEditorWidgetExternalResource_8qml.md)

[Go to the documentation of this file](QfEditorWidgetExternalResource_8qml.md)


```C++
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Window
import QtMultimedia
import org.qgis
import org.qfield.core
import org.qfield.gui
import "ExternalResourceUtils.js" as ExternalResourceUtils

QfEditorWidgetBase {
  anchors.left: parent.left
  anchors.right: parent.right

  height: childrenRect.height + 4

  QfExpressionEvaluator {
    id: rootPathEvaluator
    project: qgisProject
    appExpressionContextScopesGenerator: appScopesGenerator
  }

  property string prefixToRelativePath: {
    if (qgisProject == undefined)
      return "";
    let path = "";
    if (config["RelativeStorage"] === 1 || externalStorage.type != "") {
      path = qgisProject.homePath;
      if (!path.endsWith("/"))
        path = path + "/";
    } else if (config["RelativeStorage"] === 2) {
      const collection = config["PropertyCollection"];
      const props = collection["properties"];
      if (props) {
        if (props["propertyRootPath"]) {
          const rootPathProps = props["propertyRootPath"];
          rootPathEvaluator.expressionText = rootPathProps["expression"];
        }
      }
      rootPathEvaluator.feature = currentFeature;
      rootPathEvaluator.layer = currentLayer;
      const evaluatedFilepath = rootPathEvaluator.evaluate().replace("\\", "/");
      if (evaluatedFilepath) {
        path = evaluatedFilepath;
      } else {
        path = config["DefaultRoot"] ? config["DefaultRoot"] : qgisProject.homePath;
        if (!path.endsWith("/"))
          path = path + "/";
      }
    }

    // since we've hardcoded the project path by default so far, let's maintain that until we improve things in qfieldsync
    if (path == "") {
      path = qgisProject.homePath;
      if (!path.endsWith("/"))
        path = path + "/";
    }
    return path;
  }

  property QfResourceSource __resourceSource
  property QfViewStatus __viewStatus

  // DocumentViewer enum values matching QgsExternalResourceWidget::DocumentViewerContent, check
  // https://github.com/qgis/QGIS/blob/6ca6cf1bab8e017355f7631115cf48bc3c6a4601/src/gui/qgsexternalresourcewidget.h#L72-L79
  enum DocumentViewer {
    DocumentFile,    // 0
    DocumentImage,   // 1
    DocumentWeb,     // 2
    DocumentAudio,   // 3
    DocumentVideo    // 4
  }

  property int documentViewer: config.DocumentViewer
  readonly property list<string> acceptedTypes: ExternalResourceUtils.getAttachmentAcceptedTypes(currentLayer, field.name)
  // Accepted types, when set, take precedence over the viewer type to pick the quick action
  readonly property string quickActionType: {
    const captureType = ExternalResourceUtils.getAttachmentCaptureType(acceptedTypes);
    if (captureType !== '') {
      return captureType;
    }
    switch (documentViewer) {
    case QfEditorWidgetExternalResource.DocumentImage:
      return 'image';
    case QfEditorWidgetExternalResource.DocumentVideo:
      return 'video';
    case QfEditorWidgetExternalResource.DocumentAudio:
      return 'audio';
    case QfEditorWidgetExternalResource.DocumentFile:
      return 'file';
    }
    return '';
  }

  property bool isImage: false
  property bool isAudio: false
  property bool isVideo: false

  //to not break any binding of image.source
  property var currentValue: value
  onCurrentValueChanged: {
    if (currentValue != undefined && currentValue !== '') {
      const isHttp = value.startsWith('http://') || value.startsWith('https://');
      const fullValue = isHttp ? value : prefixToRelativePath + value;
      if (!isHttp && !QfFileUtils.fileExists(fullValue)) {
        prepareValue("");
        if (externalStorage.type != "") {
          if (config["StorageAuthConfigId"] !== "" && !QfAuthUtils.isAuthenticationConfigurationAvailable(config["StorageAuthConfigId"])) {
            mainWindow.displayToast(qsTr("The external storage's authentication configuration ID is missing, please insure it is imported into %1").arg(Qfield.name), "error", qsTr("Learn more"), function () {
              Qt.openUrlExternally('https://docs.qfield.org/how-to/advanced-how-tos/authentication/');
            });
          } else {
            const storageUrl = config["StorageUrl"] !== undefined ? config["StorageUrl"] : "";
            const normalizedUrl = storageUrl !== "" && !storageUrl.endsWith("/") ? storageUrl + "/" : storageUrl;
            externalStorage.fetch(normalizedUrl + value, config["StorageAuthConfigId"]);
            fetchingIndicator.running = true;
          }
        } else if (cloudProjectsModel.currentProject && cloudProjectsModel.currentProject.attachmentsOnDemandEnabled) {
          cloudProjectConnection.target = cloudProjectsModel.currentProject;
          cloudProjectConnection.downloadAttachmentFileName = value;
          cloudProjectsModel.currentProject.downloadAttachment(value);
          fetchingIndicator.running = true;
        }
      } else {
        prepareValue(fullValue);
      }
    } else {
      prepareValue("");
    }
  }

  property string audioSourcePath: ''

  function prepareValue(fullValue) {
    if (fullValue != "" && !config.UseLink) { // coercion needed
      const mimeType = QfFileUtils.mimeTypeName(fullValue);
      isImage = mimeType.startsWith("image/") && QfFileUtils.isImageMimeTypeSupported(mimeType);
      isAudio = mimeType.startsWith("audio/");
      isVideo = mimeType.startsWith("video/");
    } else {
      isImage = false;
      isAudio = false;
      isVideo = false;
    }

    if (isImage) {
      mediaFrame.height = 200;

      image.visible = true;
      image.opacity = 1;
      image.anchors.topMargin = 0;
      image.source = QfUrlUtils.fromString(fullValue);
      geoTagBadge.visible = true;
      geoTagBadge.hasGeoTag = ExifTools.hasGeoTag(fullValue);

      player.sourceUrl = '';
      player.firstFrameDrawn = false;

      audioSourcePath = '';
    } else if (isAudio) {
      mediaFrame.height = 148;

      image.visible = false;
      image.opacity = 0.5;
      image.source = '';
      geoTagBadge.visible = false;

      player.firstFrameDrawn = false;
      player.sourceUrl = QfUrlUtils.fromString(fullValue);

      audioSourcePath = fullValue;
      audioAnalyzer.analyze(player.sourceUrl);
    } else if (isVideo) {
      mediaFrame.height = 48;

      image.visible = false;
      image.opacity = 0.5;
      image.source = '';
      geoTagBadge.visible = false;

      player.firstFrameDrawn = false;
      player.sourceUrl = QfUrlUtils.fromString(fullValue);

      audioSourcePath = '';
    } else {
      mediaFrame.height = 48;

      image.source = '';
      image.visible = documentViewer == QfEditorWidgetExternalResource.DocumentImage;
      image.opacity = 0.15;
      geoTagBadge.visible = false;

      player.sourceUrl = '';
      player.firstFrameDrawn = false;

      audioSourcePath = '';
    }
  }

  QfExternalStorage {
    id: externalStorage
    type: config["StorageType"] !== undefined ? config["StorageType"] : ""

    onFetchedContentChanged: {
      fetchingIndicator.running = false;
      prepareValue(fetchedContent);
    }

    onLastErrorChanged: {
      fetchingIndicator.running = false;
      mainWindow.displayToast(lastError, "error");
    }
  }

  QfExpressionEvaluator {
    id: expressionEvaluator
    feature: currentFeature
    layer: currentLayer
    project: qgisProject
    appExpressionContextScopesGenerator: appScopesGenerator
    expressionText: ExternalResourceUtils.getAttachmentNaming(currentLayer, field.name)
  }

  QfAudioAnalyzer {
    id: audioAnalyzer
    barCount: 80
    onReady: bars => {
      audioWaveformRepeater.model = Array.from(bars);
    }
  }

  function getResourceFilePath() {
    return ExternalResourceUtils.getAttachmentFilePath(expressionEvaluator.evaluate(), documentViewer, QfFileUtils);
  }

  Label {
    id: linkField

    property bool hasValue: currentValue !== undefined && currentValue != ""
    property bool isVisible: hasValue && !isImage && !isAudio && !isVideo && !fetchingIndicator.running

    topPadding: 10
    bottomPadding: 10
    height: fontMetrics.height + 30
    visible: isVisible

    anchors.left: parent.left
    anchors.right: quickActionButton.left
    color: {
      if ((!isEditable && isEditing) || isNull || isEmpty) {
        return QfTheme.mainTextDisabledColor;
      }
      return QfFileUtils.fileExists(prefixToRelativePath + value) ? QfTheme.mainColor : QfTheme.secondaryTextColor;
    }

    text: {
      if (isEmpty) {
        return qsTr("Empty");
      } else if (isNull) {
        return qsTr("NULL");
      }
      let fieldValue = qsTr('No Value');
      if (hasValue) {
        fieldValue = prefixToRelativePath + currentValue;
        if (QfUrlUtils.isRelativeOrFileUrl(fieldValue)) {
          fieldValue = config.FullUrl ? fieldValue : QfFileUtils.fileName(fieldValue);
        }
        fieldValue = QfStringUtils.insertLinks(fieldValue);
      }
      return fieldValue;
    }

    font.pointSize: QfTheme.defaultFont.pointSize
    font.italic: !hasValue
    font.underline: QfFileUtils.fileExists(prefixToRelativePath + value) || QfFileUtils.fileExists(value)
    verticalAlignment: Text.AlignVCenter
    elide: Text.ElideMiddle

    MouseArea {
      anchors.fill: parent

      onClicked: {
        if (!value)
          return;
        if (!QfUrlUtils.isRelativeOrFileUrl(value)) {
          // matches `http://...` but not `file://...` paths
          Qt.openUrlExternally(value);
        } else if (QfFileUtils.fileExists(prefixToRelativePath + value)) {
          __viewStatus = platformUtilities.open(prefixToRelativePath + value, isEnabled, this);
        }
      }
    }
  }

  FontMetrics {
    id: fontMetrics
    font: linkField.font
  }

  Rectangle {
    id: mediaFrame
    width: parent.width - quickActionButton.width - (isEnabled ? 5 : 0)
    height: 48
    visible: !linkField.isVisible
    color: QfTheme.controlBorderColor
    radius: 5
    clip: true

    Rectangle {
      id: roundMask
      anchors.fill: parent
      anchors.margins: 1
      radius: mediaFrame.radius
      color: "white"
      visible: false
      layer.enabled: true
    }

    BusyIndicator {
      id: fetchingIndicator
      anchors.centerIn: parent
      anchors.margins: 5
      width: parent.height
      height: parent.height
      running: false
      visible: running
    }

    Image {
      id: image

      visible: false
      anchors.centerIn: parent
      width: isImage ? parent.width : 24
      height: isImage ? parent.height : 24
      opacity: 0.25
      autoTransform: true
      fillMode: Image.PreserveAspectFit
      horizontalAlignment: Image.AlignHCenter
      verticalAlignment: Image.AlignVCenter

      source: ''
      cache: false

      layer.enabled: true
      layer.samples: 4
      layer.smooth: true
      layer.effect: QfOpacityMask {
        maskSource: roundMask
      }

      Image {
        id: geoTagBadge
        property bool hasGeoTag: false
        visible: false
        anchors.bottom: image.bottom
        anchors.right: image.right
        anchors.rightMargin: 10
        anchors.bottomMargin: 12
        fillMode: Image.PreserveAspectFit
        width: 24
        height: 24
        source: hasGeoTag ? QfTheme.getThemeVectorIcon("ic_geotag_white_24dp") : QfTheme.getThemeVectorIcon("ic_geotag_missing_white_24dp")
        sourceSize.width: 24 * Screen.devicePixelRatio
        sourceSize.height: 24 * Screen.devicePixelRatio
      }

      QfDropShadow {
        anchors.fill: geoTagBadge
        visible: geoTagBadge.visible
        horizontalOffset: 0
        verticalOffset: 0
        radius: 6.0
        color: "#DD000000"
        source: geoTagBadge
      }
    }

    Item {
      id: audioWaveformArea
      anchors.left: parent.left
      anchors.right: parent.right
      anchors.top: parent.top
      anchors.bottom: playerControls.visible ? playerControls.top : parent.bottom
      anchors.leftMargin: 12
      anchors.rightMargin: 12
      anchors.topMargin: 8
      anchors.bottomMargin: 4
      visible: isAudio && audioSourcePath !== ''
      clip: true

      Row {
        id: audioWaveformBars
        anchors.centerIn: parent
        width: parent.width
        height: parent.height * 0.65
        spacing: 2

        property int barCount: audioWaveformRepeater.count
        property real barWidth: (audioWaveformArea.width - (spacing * barCount)) / barCount

        Repeater {
          id: audioWaveformRepeater
          model: [0]

          Rectangle {
            width: audioWaveformBars.barWidth
            height: audioWaveformBars.height * modelData
            radius: 1.5
            anchors.verticalCenter: parent.verticalCenter
            color: {
              if (player.active && player.item && player.item.duration > 0 && index < (player.item.position / player.item.duration * audioWaveformBars.barCount)) {
                return QfTheme.mainColor;
              }
              return QfTheme.mainTextDisabledColor;
            }
            opacity: {
              if (player.active && player.item && player.item.duration > 0 && index < (player.item.position / player.item.duration * audioWaveformBars.barCount)) {
                return 0.9;
              }
              return 0.35;
            }
          }
        }
      }

      Rectangle {
        visible: player.active && player.item && player.item.duration > 0 && player.item.position > 0
        x: audioWaveformBars.x + audioWaveformBars.width * (player.active && player.item && player.item.duration > 0 ? player.item.position / player.item.duration : 0)
        y: 0
        width: 2
        height: parent.height
        radius: 1
        color: QfTheme.mainColor
      }
    }

    Loader {
      id: player
      active: isAudio || isVideo

      property url sourceUrl: ''
      property bool firstFrameDrawn: false

      anchors.left: parent.left
      anchors.top: parent.top

      width: parent.width
      height: isVideo ? parent.height - 54 : 0

      sourceComponent: Component {
        Video {
          visible: isVideo
          anchors.fill: parent

          muted: false
          volume: 1.0
          source: player.sourceUrl

          onHasVideoChanged: {
            mediaFrame.height = hasVideo ? 254 : 48;
            if (!player.firstFrameDrawn && hasVideo) {
              play();
            }
          }

          onDurationChanged: {
            positionSlider.to = duration / 1000;
            positionSlider.value = 0;
            if (!player.firstFrameDrawn && hasVideo) {
              play();
            }
          }

          onPositionChanged: {
            if (!player.firstFrameDrawn && playbackState === MediaPlayer.PlayingState) {
              player.firstFrameDrawn = true;
              if (hasVideo) {
                pause();
              }
            }
            positionSlider.value = position / 1000;
          }
        }
      }
    }

    MouseArea {
      enabled: mediaFrame.visible
      width: parent.width
      height: playerControls.visible ? player.height - 54 : image.height

      onClicked: {
        if (QfFileUtils.fileExists(prefixToRelativePath + value)) {
          platformUtilities.requestStoragePermission();
          __viewStatus = platformUtilities.open(prefixToRelativePath + value, isEnabled, this);
        }
      }
    }

    QfToolButton {
      id: sketchButton
      anchors.top: image.top
      anchors.right: image.right
      visible: image.source !== '' && image.status === Image.Ready && isEnabled

      round: true
      iconSource: QfTheme.getThemeVectorIcon("ic_freehand_white_24dp")
      iconColor: QfTheme.toolButtonColor
      bgcolor: QfTheme.toolButtonBackgroundSemiOpaqueColor

      onClicked: {
        sketcherConnection.enabled = true;
        sketcher.loadImage(image.source);
        sketcher.open();
      }
    }

    Connections {
      id: sketcherConnection
      target: sketcher
      enabled: false

      function onFinished(path) {
        const filepath = QfStringUtils.replaceFilenameTags(getResourceFilePath(), path);
        platformUtilities.renameFile(path, prefixToRelativePath + filepath);

        // In order to insure an edited image gets refreshed in the feature form, reset the source
        image.source = '';
        image.source = QfUrlUtils.fromString(prefixToRelativePath + filepath);
        valueChangeRequested(filepath, false);
        enabled = false;
      }

      function onCancelled() {
        enabled = false;
      }
    }

    RowLayout {
      id: playerControls

      visible: player.active && player.item && player.item.duration > 0

      anchors.left: parent.left
      anchors.bottom: parent.bottom
      anchors.leftMargin: 5
      anchors.rightMargin: 5
      width: parent.width - 10

      QfToolButton {
        id: playButton

        iconSource: player.active && player.item.playbackState === MediaPlayer.PlayingState ? QfTheme.getThemeVectorIcon('ic_pause_black_24dp') : QfTheme.getThemeVectorIcon('ic_play_black_24dp')
        iconColor: QfTheme.mainTextColor
        bgcolor: "transparent"

        onClicked: {
          if (player.item.playbackState === MediaPlayer.PlayingState) {
            player.item.pause();
          } else {
            player.item.play();
          }
        }
      }

      Slider {
        id: positionSlider
        Layout.fillWidth: true

        from: 0
        to: 0

        enabled: to > 0

        onMoved: {
          player.item.seek(value * 1000);
        }
      }

      Label {
        id: durationLabel
        Layout.preferredWidth: durationLabelMetrics.boundingRect('00:00:00').width
        Layout.rightMargin: 14

        color: player.active && player.item.playbackState === MediaPlayer.PlayingState ? QfTheme.mainTextColor : QfTheme.mainTextDisabledColor
        font: QfTheme.tipFont
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter

        text: {
          if (player.active && player.item.duration > 0) {
            let seconds = Math.ceil(player.item.duration / 1000);
            let hours = Math.floor(seconds / 60 / 60) + '';
            seconds -= hours * 60 * 60;
            let minutes = Math.floor(seconds / 60) + '';
            seconds = (seconds - minutes * 60) + '';
            return hours.padStart(2, '0') + ':' + minutes.padStart(2, '0') + ':' + seconds.padStart(2, '0');
          } else {
            return '-';
          }
        }
      }

      FontMetrics {
        id: durationLabelMetrics
        font: durationLabel.font
      }
    }
  }

  QfToolButton {
    id: quickActionButton
    width: visible ? QfTheme.toolButtonSize : 0
    height: QfTheme.toolButtonSize

    visible: isEnabled && quickActionType !== '' && (quickActionType !== 'file' || platformUtilities.capabilities & QfPlatformUtilities.FilePicker)

    anchors.right: parent.right
    anchors.top: parent.top

    iconSource: {
      switch (quickActionType) {
      case 'video':
        return QfTheme.getThemeVectorIcon("ic_camera_video_black_24dp");
      case 'audio':
        return QfTheme.getThemeVectorIcon("ic_microphone_black_24dp");
      case 'file':
        return QfTheme.getThemeVectorIcon("ic_file_black_24dp");
      default:
        return QfTheme.getThemeVectorIcon("ic_camera_photo_black_24dp");
      }
    }
    iconColor: QfTheme.mainTextColor
    bgcolor: "transparent"

    onClicked: {
      switch (quickActionType) {
      case 'video':
        captureVideo();
        break;
      case 'audio':
        captureAudio();
        break;
      case 'file':
        attachFile();
        break;
      default:
        capturePhoto();
        break;
      }
    }
  }

  Loader {
    id: audioRecorderLoader
    sourceComponent: audioRecorderComponent
    active: false
  }

  Loader {
    id: cameraLoader
    property bool isVideo: false
    property var resourceLayer: currentLayer
    property var resourceFeature: currentFeature
    sourceComponent: cameraComponent
    active: false
  }

  Component {
    id: audioRecorderComponent

    QfAudioClipRecorder {
      z: 10000
      visible: false

      Component.onCompleted: {
        open();
      }

      onFinished: path => {
        const filepath = QfStringUtils.replaceFilenameTags(getResourceFilePath(), path);
        platformUtilities.renameFile(path, prefixToRelativePath + filepath);
        valueChangeRequested(filepath, false);
        close();
      }

      onCanceled: {
        close();
      }

      onClosed: {
        audioRecorderLoader.active = false;
      }
    }
  }

  Component {
    id: cameraComponent

    QfCamera {
      id: qfieldCamera
      visible: false

      allowCaptureModeToggle: ExternalResourceUtils.acceptsAttachmentType(acceptedTypes, 'image') && ExternalResourceUtils.acceptsAttachmentType(acceptedTypes, 'video')

      currentLayer: resourceLayer
      currentFeature: resourceFeature

      Component.onCompleted: {
        qfieldCamera.state = isVideo ? 'VideoCapture' : 'PhotoCapture';
        open();
      }

      onFinished: path => {
        const filepath = QfStringUtils.replaceFilenameTags(getResourceFilePath(), path);
        platformUtilities.renameFileWithSidecars(path, prefixToRelativePath + filepath);
        if (!QfFileUtils.mimeTypeName(path).startsWith("video/")) {
          const maximumWidhtHeight = iface.readProjectNumEntry("qfieldsync", "maximumImageWidthHeight", 0);
          const compressionQuality = iface.readProjectNumEntry("qfieldsync", "imageCompressionQuality", -1);
          if (maximumWidhtHeight > 0 || compressionQuality >= 0) {
            QfFileUtils.applyImageSettings(prefixToRelativePath + filepath, maximumWidhtHeight, compressionQuality);
          }
        }
        valueChangeRequested(filepath, false);
        close();
      }

      onCanceled: close()
      onClosed: cameraLoader.active = false
    }
  }

  Connections {
    target: __resourceSource
    function onResourceReceived(path) {
      if (path) {
        if (QfFileUtils.mimeTypeName(prefixToRelativePath + path).startsWith("image/")) {
          const maximumWidhtHeight = iface.readProjectNumEntry("qfieldsync", "maximumImageWidthHeight", 0);
          const compressionQuality = iface.readProjectNumEntry("qfieldsync", "imageCompressionQuality", -1);
          if (maximumWidhtHeight > 0 || compressionQuality >= 0) {
            QfFileUtils.applyImageSettings(prefixToRelativePath + path, maximumWidhtHeight, compressionQuality);
          }
        }
        valueChangeRequested(path, false);
      }
    }
  }

  Connections {
    target: __viewStatus

    function onFinished() {
      if (isImage) {
        // In order to make sure the image shown reflects edits, reset the source
        const imageSource = image.source;
        image.source = '';
        image.source = imageSource;
      }
    }

    function onStatusReceived(statusText) {
      if (statusText !== "") {
        displayToast(qsTr("Cannot handle this file type"), 'error');
      }
    }
  }

  QtObject {
    id: dummyTarget
  }
  Connections {
    id: cloudProjectConnection
    ignoreUnknownSignals: true
    target: dummyTarget

    property string downloadAttachmentFileName: ""

    function onDownloadAttachmentFinished(fileName, error) {
      if (downloadAttachmentFileName === fileName) {
        if (error.hasError) {
          displayToast(qsTr("QFieldCloud on-demand attachment error: ") + error.message, 'error');
        } else {
          prepareValue(prefixToRelativePath + fileName);
        }
        cloudProjectConnection.target = dummyTarget;
        fetchingIndicator.running = false;
      }
    }
  }

  function attachFile() {
    Qt.inputMethod.hide();
    platformUtilities.requestStoragePermission();
    const filepath = getResourceFilePath();
    let mimeTypes = ["*/*"];
    if (acceptedTypes.length > 0) {
      mimeTypes = ExternalResourceUtils.getAttachmentMimeTypes(acceptedTypes);
    } else if (documentViewer == QfEditorWidgetExternalResource.DocumentAudio) {
      mimeTypes = ["audio/*"];
    }
    __resourceSource = platformUtilities.getFile(qgisProject.homePath + '/', filepath, mimeTypes, this);
  }

  function attachGallery() {
    Qt.inputMethod.hide();
    platformUtilities.requestStoragePermission();
    const filepath = getResourceFilePath();
    const acceptsImage = ExternalResourceUtils.acceptsAttachmentType(acceptedTypes, 'image');
    const acceptsVideo = ExternalResourceUtils.acceptsAttachmentType(acceptedTypes, 'video');
    if (acceptedTypes.length > 0 && acceptsImage && acceptsVideo) {
      __resourceSource = platformUtilities.getGalleryMedia(qgisProject.homePath + '/', filepath, this);
    } else if (acceptsVideo && (!acceptsImage || documentViewer == QfEditorWidgetExternalResource.DocumentVideo)) {
      __resourceSource = platformUtilities.getGalleryVideo(qgisProject.homePath + '/', filepath, this);
    } else {
      __resourceSource = platformUtilities.getGalleryPicture(qgisProject.homePath + '/', filepath, this);
    }
  }

  function capturePhoto() {
    Qt.inputMethod.hide();
    if (platformUtilities.capabilities & QfPlatformUtilities.NativeCamera && settings.valueBool("nativeCamera2", true)) {
      let filepath = getResourceFilePath();
      // Pictures taken by cameras will always be JPG
      filepath = filepath.replace('{extension}', 'JPG');
      __resourceSource = platformUtilities.getCameraPicture(qgisProject.homePath + '/', filepath, QfFileUtils.fileSuffix(filepath), this);
    } else {
      platformUtilities.createDir(qgisProject.homePath, 'DCIM');
      cameraLoader.isVideo = false;
      cameraLoader.active = true;
    }
  }

  function captureVideo() {
    Qt.inputMethod.hide();
    if (platformUtilities.capabilities & QfPlatformUtilities.NativeCamera && settings.valueBool("nativeCamera2", true)) {
      let filepath = getResourceFilePath();
      // Video taken by cameras will always be MP4
      filepath = filepath.replace('{extension}', 'MP4');
      __resourceSource = platformUtilities.getCameraVideo(qgisProject.homePath + '/', filepath, QfFileUtils.fileSuffix(filepath), this);
    } else {
      platformUtilities.createDir(qgisProject.homePath, 'DCIM');
      cameraLoader.isVideo = true;
      cameraLoader.active = true;
    }
  }

  function captureAudio() {
    Qt.inputMethod.hide();
    audioRecorderLoader.active = true;
  }

  Component.onCompleted: {
    menu.addItem(capturePhotoMenuItem);
    menu.addItem(captureVideoMenuItem);
    menu.addItem(captureAudioMenuItem);
    menu.addItem(separatorGalleryItem);
    if (platformUtilities.capabilities & QfPlatformUtilities.FilePicker) {
      menu.addItem(attachFileMenuItem);
    }
    menu.addItem(attachGalleryMenuItem);
    menu.addItem(separatorDrawingItem);
    menu.addItem(attachDrawingMenuItem);
    hasMenu = true;
  }

  Item {
    visible: false

    MenuItem {
      id: capturePhotoMenuItem
      text: qsTr('Take a photo')
      enabled: ExternalResourceUtils.acceptsAttachmentType(acceptedTypes, 'image')
      visible: enabled

      font: QfTheme.defaultFont
      icon.source: QfTheme.getThemeVectorIcon("ic_camera_photo_black_24dp")
      height: visible ? 48 : 0
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: capturePhoto()
    }

    MenuItem {
      id: captureVideoMenuItem
      text: qsTr('Take a video')
      enabled: ExternalResourceUtils.acceptsAttachmentType(acceptedTypes, 'video')
      visible: enabled

      font: QfTheme.defaultFont
      icon.source: QfTheme.getThemeVectorIcon("ic_camera_video_black_24dp")
      height: visible ? 48 : 0
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: captureVideo()
    }

    MenuItem {
      id: captureAudioMenuItem
      text: qsTr('Record an audio clip')
      enabled: ExternalResourceUtils.acceptsAttachmentType(acceptedTypes, 'audio')
      visible: enabled

      font: QfTheme.defaultFont
      icon.source: QfTheme.getThemeVectorIcon("ic_microphone_black_24dp")
      height: visible ? 48 : 0
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: captureAudio()
    }

    MenuSeparator {
      id: separatorGalleryItem
      width: parent.width
    }

    MenuItem {
      id: attachGalleryMenuItem
      text: qsTr('Attach a gallery item')
      enabled: ExternalResourceUtils.acceptsAttachmentType(acceptedTypes, 'image') || ExternalResourceUtils.acceptsAttachmentType(acceptedTypes, 'video')
      visible: enabled

      font: QfTheme.defaultFont
      icon.source: QfTheme.getThemeVectorIcon("ic_gallery_black_24dp")
      height: visible ? 48 : 0
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: attachGallery()
    }

    MenuItem {
      id: attachFileMenuItem
      text: qsTr('Attach a file')

      font: QfTheme.defaultFont
      icon.source: QfTheme.getThemeVectorIcon("ic_file_black_24dp")
      height: 48
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: attachFile()
    }

    MenuSeparator {
      id: separatorDrawingItem
      enabled: ExternalResourceUtils.acceptsAttachmentType(acceptedTypes, 'image')
      visible: enabled
      width: parent.width
      height: enabled ? undefined : 0
    }

    MenuItem {
      id: attachDrawingMenuItem
      text: qsTr('Draw a sketch')
      enabled: ExternalResourceUtils.acceptsAttachmentType(acceptedTypes, 'image')
      visible: enabled

      font: QfTheme.defaultFont
      icon.source: QfTheme.getThemeVectorIcon("ic_freehand_white_24dp")
      height: visible ? 48 : 0
      leftPadding: QfTheme.menuItemLeftPadding

      onTriggered: {
        sketcherConnection.enabled = true;
        sketcher.clear();
        sketcher.open();
      }
    }
  }
}
```


