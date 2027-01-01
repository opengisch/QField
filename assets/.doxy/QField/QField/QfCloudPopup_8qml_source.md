

# File QfCloudPopup.qml

[**File List**](files.md) **>** [**app**](dir_5194e5fea318fda12687127c23f8aba1.md) **>** [**qml**](dir_408f7dc2ccecf14179dc3d37678eaa5b.md) **>** [**QfCloudPopup.qml**](QfCloudPopup_8qml.md)

[Go to the documentation of this file](QfCloudPopup_8qml.md)


```C++
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Shapes
import org.qfield.core
import org.qfield.app
import org.qfield.gui

Popup {
  id: popup
  padding: 0
  leftPadding: mainWindow.sceneLeftMargin
  rightPadding: mainWindow.sceneRightMargin
  closePolicy: isSynchronizing ? Popup.NoAutoClose : Popup.CloseOnPressOutside

  property QfCloudStatus cloudServiceStatus: null
  property string pendingAction: ""
  property string pendingCreationTitle: ""
  property string pendingUploadPath: ""
  property string lastSubscriptionUser: ""
  property bool isSynchronizing: false
  readonly property bool isUploading: !!(cloudProjectsModel.currentProject && cloudProjectsModel.currentProject.status === QfCloudProject.Pushing && !isSynchronizing)

  property date currentDateTime: new Date()

  onAboutToShow: {
    currentDateTime = new Date();

    if (cloudConnection.status === QfCloudConnection.LoggedIn) {
      if (QfCloudUtils.hasPendingAttachments(cloudConnection.username)) {
        delayedPendingAttachmentsUploadTimer.stop();
        platformUtilities.uploadPendingAttachments(cloudConnection);
      }
    }
  }

  onAboutToHide: {
    pendingAction = "";
    pendingCreationTitle = "";
    pendingUploadPath = "";
    cloudifyError.titleText = "";
    swipeView.currentIndex = 1;
  }

  Page {
    id: page
    anchors.fill: parent

    header: QfPageHeader {
      title: {
        switch (swipeView.currentIndex) {
        case 0:
          return qsTr('Danger Zone');
        case 2:
          return qsTr('Local changes');
        default:
          return qsTr('QFieldCloud');
        }
      }

      showBackButton: !popup.isSynchronizing
      showCancelButton: false
      showApplyButton: false

      busyIndicatorState: cloudProjectsModel.currentProject && cloudConnection.status === QfCloudConnection.Connecting ? 'on' : 'off'

      topMargin: mainWindow.sceneTopMargin

      onFinished: popup.goBack()
    }

    focus: true

    Keys.onReleased: event => {
      if (event.key === Qt.Key_Back || event.key === Qt.Key_Escape) {
        event.accepted = true;
        popup.goBack();
      }
    }

    RowLayout {
      id: connectionInformation
      anchors.top: parent.top
      anchors.left: parent.left
      anchors.right: parent.right

      QfMeterBar {
        id: storageMeterBar
        Layout.fillWidth: true
        Layout.margins: 10
        Layout.alignment: Qt.AlignVCenter
        visible: false
      }

      Item {
        Layout.fillWidth: true
        visible: !storageMeterBar.visible
      }

      Rectangle {
        id: cloudAvatarRect
        Layout.alignment: Qt.AlignHCenter | Qt.AlignVCenter
        Layout.margins: 10
        visible: !connectionSettings.visible
        width: 48
        height: 48
        radius: width / 2
        color: QfTheme.controlBackgroundAlternateColor

        Rectangle {
          id: cloudAvatarMask
          anchors.centerIn: parent
          width: cloudAvatar.width
          height: cloudAvatar.height
          radius: width / 2
          color: "white"
          visible: false
          layer.enabled: true
        }

        Image {
          id: cloudAvatar
          anchors.centerIn: parent
          fillMode: Image.PreserveAspectCrop
          smooth: true
          source: cloudConnection.avatarUrl !== '' ? cloudConnection.avatarUrl : 'qrc:/images/nyuki.svg'
          width: 48
          height: 48
          sourceSize.width: width * screen.devicePixelRatio
          sourceSize.height: height * screen.devicePixelRatio

          layer.enabled: true
          layer.samples: 4
          layer.smooth: true
          layer.effect: QfOpacityMask {
            maskSource: cloudAvatarMask
          }

          onStatusChanged: {
            // In case the avatar URL fails to load or the image is corrupted, revert to our lovely Nyuki
            if (status == Image.Error) {
              source = 'qrc:/images/nyuki.svg';
            }
          }

          MouseArea {
            anchors.fill: parent

            onClicked: {
              if (cloudConnection.status !== QfCloudConnection.LoggedIn || !cloudProjectsModel.currentProject || cloudProjectsModel.currentProject.status !== QfCloudProject.Idle)
                return;
              connectionSettings.visible = !connectionSettings.visible;
              storageMeterBar.visible = Qt.binding(() => (storageMeterBar.value > 0 || storageMeterBar.loading) && !connectionSettings.visible);
            }
          }
        }
      }
    }

    SwipeView {
      id: swipeView
      anchors.top: connectionInformation.bottom
      anchors.left: parent.left
      anchors.right: parent.right
      anchors.bottom: parent.bottom
      clip: true
      interactive: false
      currentIndex: 1

      onCurrentIndexChanged: {
        if (currentIndex === 2) {
          cloudPendingChanges.deltaFileWrapper = cloudProjectsModel.layerObserver.deltaFileWrapper;
        } else {
          cloudPendingChanges.deltaFileWrapper = null;
        }
      }

      QfCloudDangerZone {
        onDiscardRequested: revertDialog.open()
        onResetRequested: resetDialog.open()
      }

      ScrollView {
        id: scrollView

        ScrollBar.horizontal: QfScrollBar {}
        ScrollBar.vertical: QfScrollBar {}
        contentWidth: mainGrid.width
        contentHeight: mainGrid.height
        padding: 0
        bottomPadding: uploadFeedback.isVisible ? uploadFeedback.height + 20 : 0
        clip: true

        GridLayout {
          id: mainGrid
          width: popup.width - popup.leftPadding - popup.rightPadding
          columns: 1
          columnSpacing: 2
          rowSpacing: 2

          QfCloudStatusBanner {
            cloudServiceStatus: popup.cloudServiceStatus
            Layout.margins: 10
            visible: cloudServiceStatus && cloudServiceStatus.hasProblem && !connectionSettings.visible
          }

          Text {
            id: wrongAccountText
            visible: cloudProjectsModel.currentProjectId != '' && cloudProjectsModel.currentProject && cloudProjectsModel.currentProjectId !== cloudProjectsModel.currentProject.id
            font: QfTheme.tipFont
            color: QfTheme.secondaryTextColor
            text: qsTr('This QFieldCloud project was first downloaded with another cloud account. Please sign in with the original account for this project to use the QFieldCloud functionality.')

            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
            Layout.margins: 10
          }

          Text {
            id: statusText
            visible: (cloudProjectsModel.currentProject && (cloudProjectsModel.currentProject.status === QfCloudProject.Downloading || (cloudProjectsModel.currentProject.status === QfCloudProject.Pushing && popup.isSynchronizing))) || (cloudProjectCreationConnection.target && (cloudProjectCreationConnection.target.status === QfCloudProject.Downloading))
            font: QfTheme.tipFont
            color: QfTheme.secondaryTextColor
            text: {
              let status = QfCloudProject.Idle;
              let packagingStatus = QfCloudProject.PackagingFinishedStatus;
              let downloadProgress = 0.0;
              let downloadBytesTotal = 0;
              let deltaFilePushStatus = QfCloudProject.DeltaFileLocalStatus;
              if (cloudProjectsModel.currentProject) {
                status = cloudProjectsModel.currentProject.status;
                packagingStatus = cloudProjectsModel.currentProject.packagingStatus;
                downloadProgress = cloudProjectsModel.currentProject.downloadProgress;
                downloadBytesTotal = cloudProjectsModel.currentProject.downloadBytesTotal;
                deltaFilePushStatus = cloudProjectsModel.currentProject.deltaFilePushStatus;
              } else if (cloudProjectCreationConnection.target) {
                status = cloudProjectCreationConnection.target.status;
                packagingStatus = cloudProjectCreationConnection.target.packagingStatus;
                downloadProgress = cloudProjectCreationConnection.target.downloadProgress;
                downloadBytesTotal = cloudProjectCreationConnection.target.downloadBytesTotal;
                deltaFilePushStatus = cloudProjectCreationConnection.target.deltaFilePushStatus;
              } else {
                return '';
              }
              switch (status) {
              case QfCloudProject.Downloading:
                if (packagingStatus === QfCloudProject.PackagingBusyStatus) {
                  return qsTr('QFieldCloud is packaging the latest data just for you; this might take some time, please hold tight');
                } else {
                  if (packagingStatus === QfCloudProject.PackagingFinishedStatus || downloadProgress > 0.0) {
                    if (downloadBytesTotal > 0) {
                      return qsTr('Downloading, %1% of %2 fetched').arg(Math.round(downloadProgress * 100)).arg(QfFileUtils.representFileSize(downloadBytesTotal));
                    } else {
                      return qsTr('Downloading, %1% fetched').arg(Math.round(downloadProgress * 100));
                    }
                  } else {
                    return qsTr('Reaching out to QFieldCloud to download project');
                  }
                }
              case QfCloudProject.Pushing:
                switch (deltaFilePushStatus) {
                case QfCloudProject.DeltaFileLocalStatus:
                  return qsTr('Pushing changes, %1%…').arg(Math.round(cloudProjectsModel.currentProject.pushDeltaProgress * 100));
                default:
                  return qsTr('QFieldCloud is applying the latest pushed changes. This might take some time, please hold tight…');
                }
              default:
                '';
              }
              return '';
            }

            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            Layout.topMargin: 60
            Layout.bottomMargin: 20
          }

          Item {
            id: cloudAnimation

            readonly property real progress: {
              const project = cloudProjectsModel.currentProject ? cloudProjectsModel.currentProject : cloudProjectCreationConnection.target;
              if (!project) {
                return 0.0;
              }
              switch (project.status) {
              case QfCloudProject.Downloading:
                return project.downloadProgress;
              case QfCloudProject.Pushing:
                return project.deltaFilePushStatus === QfCloudProject.DeltaFileLocalStatus ? project.pushDeltaProgress : 0.0;
              default:
                return 0.0;
              }
            }

            Layout.alignment: Qt.AlignHCenter | Qt.AlignVCenter
            Layout.margins: 10
            width: 128
            height: 128
            visible: statusText.visible

            Shape {
              id: cloudOutline
              anchors.centerIn: parent
              width: 24
              height: 24
              scale: parent.width / width
              preferredRendererType: Shape.CurveRenderer

              ShapePath {
                strokeColor: Qt.hsla(cloudOutlinePath.strokeColor.hslHue, cloudOutlinePath.strokeColor.hslSaturation, cloudOutlinePath.strokeColor.hslLightness, 0.2)
                strokeWidth: cloudOutlinePath.strokeWidth
                fillColor: "transparent"

                PathSvg {
                  id: cloudOutlineSvg
                  path: "M19.35 10.04C21.95 10.22 24 12.36 24 15C24 17.76 21.76 20 19 20H6C2.69 20 0 17.31 0 14C0 10.91 2.34 8.36 5.35 8.04C6.6 5.64 9.11 4 12 4C15.64 4 18.67 6.59 19.35 10.04Z"
                }
              }

              ShapePath {
                id: cloudOutlinePath

                property real animatedProgress: cloudAnimation.progress
                property real indeterminateTrimOffset: 0
                property real colorPhase: cloudAnimation.progress > 0 ? animatedProgress : 0
                readonly property color fromColor: QfTheme.mainColor
                readonly property color toColor: QfTheme.cloudColor

                strokeColor: Qt.hsla(fromColor.hslHue + (toColor.hslHue - fromColor.hslHue) * colorPhase, fromColor.hslSaturation + (toColor.hslSaturation - fromColor.hslSaturation) * colorPhase, fromColor.hslLightness + (toColor.hslLightness - fromColor.hslLightness) * colorPhase, 1)
                strokeWidth: 4 / cloudOutline.scale
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                trim.end: cloudAnimation.progress > 0 ? animatedProgress : 0.25
                trim.offset: cloudAnimation.progress > 0 ? 0 : indeterminateTrimOffset

                Behavior on animatedProgress {
                  NumberAnimation {
                    duration: 500
                    easing.type: Easing.OutQuart
                  }
                }

                NumberAnimation on indeterminateTrimOffset {
                  running: cloudAnimation.visible && cloudAnimation.progress === 0
                  from: 0
                  to: 1
                  duration: 2000
                  loops: Animation.Infinite
                }

                PathSvg {
                  path: cloudOutlineSvg.path
                }
              }
            }

            Image {
              id: statusIcon
              anchors.fill: parent
              anchors.margins: 20
              fillMode: Image.PreserveAspectFit
              smooth: true
              source: {
                let status = QfCloudProject.Idle;
                let packagingStatus = QfCloudProject.PackagingFinishedStatus;
                let deltaFilePushStatus = QfCloudProject.DeltaFileLocalStatus;
                if (cloudProjectsModel.currentProject) {
                  status = cloudProjectsModel.currentProject.status;
                  packagingStatus = cloudProjectsModel.currentProject.packagingStatus;
                  deltaFilePushStatus = cloudProjectsModel.currentProject.deltaFilePushStatus;
                } else if (cloudProjectCreationConnection.target) {
                  status = cloudProjectCreationConnection.target.status;
                  packagingStatus = cloudProjectCreationConnection.target.packagingStatus;
                  deltaFilePushStatus = cloudProjectCreationConnection.target.deltaFilePushStatus;
                } else {
                  return '';
                }
                switch (status) {
                case QfCloudProject.Downloading:
                  switch (packagingStatus) {
                  case QfCloudProject.PackagingFinishedStatus || cloudProjectsModel.currentProject.downloadProgress > 0.0:
                    return QfTheme.getThemeVectorIcon('ic_cloud_download_24dp');
                  default:
                    return QfTheme.getThemeVectorIcon('ic_cloud_active_24dp');
                  }
                case QfCloudProject.Pushing:
                  switch (deltaFilePushStatus) {
                  case QfCloudProject.DeltaFileLocalStatus:
                    return QfTheme.getThemeVectorIcon('ic_cloud_upload_24dp');
                  default:
                    return QfTheme.getThemeVectorIcon('ic_cloud_active_24dp');
                  }
                default:
                  '';
                }
                return '';
              }

              sourceSize.width: width * screen.devicePixelRatio
              sourceSize.height: height * screen.devicePixelRatio
            }
          }

          QfCollapsibleMessage {
            id: transferError

            property bool hasError: false

            visible: hasError && cloudProjectsModel.currentProject && cloudProjectsModel.currentProject.status === QfCloudProject.Idle && !connectionSettings.visible

            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 10

            color: QfTheme.darkRed
            detailsColor: QfTheme.secondaryTextColor
            font: QfTheme.tipFont
            iconSource: QfTheme.getThemeVectorIcon('ic_error_outline_24dp')
          }

          ColumnLayout {
            id: localProjectGrid
            visible: !connectionSettings.visible && !cloudProjectsModel.currentProject && !statusText.visible
            Layout.margins: 10
            Layout.maximumWidth: 525
            Layout.alignment: Qt.AlignHCenter
            spacing: 10

            readonly property bool isCloudifying: cloudProjectsModel.isCreating || !!cloudProjectCreationConnection.target
            readonly property real cloudifyProgress: cloudProjectCreationConnection.target ? cloudProjectCreationConnection.target.uploadProgress : 0

            QfContainerCard {
              id: cloudifyCard
              Layout.fillWidth: true
              accentColor: QfTheme.cloudColor
              iconSource: QfTheme.getThemeVectorIcon('ic_cloud_active_24dp')
              title: qsTr('Cloudify project')
              description: localProjectGrid.isCloudifying ? qsTr('Uploading the current project to QFieldCloud.') : qsTr('The current project is not stored on QFieldCloud. Storing projects on QFieldCloud offers seamless synchronization, offline editing, and team management.') + (Qt.platform.os !== "ios" ? ' <a href="https://qfield.cloud/">' + qsTr('Learn more about QFieldCloud') + '</a>.' : '')

              QfCollapsibleMessage {
                id: cloudifyError
                Layout.fillWidth: true
                Layout.topMargin: 4
                visible: titleText !== ''
                color: QfTheme.darkRed
                font: QfTheme.tipFont
                iconSource: QfTheme.getThemeVectorIcon('ic_error_outline_24dp')
              }

              QfButton {
                Layout.fillWidth: true
                Layout.topMargin: 4
                bgcolor: QfTheme.cloudColor
                color: enabled ? QfTheme.light : QfTheme.mainTextDisabledColor
                text: localProjectGrid.isCloudifying ? (localProjectGrid.cloudifyProgress > 0 ? qsTr('Cloudifying %1%').arg(Math.round(localProjectGrid.cloudifyProgress * 100)) : qsTr('Cloudifying')) : qsTr('Cloudify project')
                enabled: !localProjectGrid.isCloudifying
                showProgress: localProjectGrid.isCloudifying
                progressValue: localProjectGrid.cloudifyProgress
                progressColor: QfTheme.cloudColor

                onClicked: {
                  if (qgisProject.fileName != "") {
                    cloudify(QfProjectUtils.title(qgisProject), QfFileUtils.absolutePath(qgisProject.fileName));
                  }
                }
              }
            }
          }

          ColumnLayout {
            id: cloudProjectGrid
            Layout.margins: 10
            Layout.maximumWidth: 525
            Layout.alignment: Qt.AlignHCenter
            visible: !connectionSettings.visible && cloudProjectsModel.currentProject && (cloudProjectsModel.currentProject.status === QfCloudProject.Idle || popup.isUploading)

            readonly property bool hasDeltaFileWrapper: !!cloudProjectsModel.layerObserver.deltaFileWrapper
            readonly property bool hasDeltaError: hasDeltaFileWrapper && cloudProjectsModel.layerObserver.deltaFileWrapper.hasError
            readonly property int changesCount: hasDeltaFileWrapper ? cloudProjectsModel.layerObserver.deltaFileWrapper.count : 0
            readonly property int addedCount: hasDeltaFileWrapper ? cloudProjectsModel.layerObserver.deltaFileWrapper.addedCount : 0
            readonly property int editedCount: hasDeltaFileWrapper ? cloudProjectsModel.layerObserver.deltaFileWrapper.editedCount : 0
            readonly property int deletedCount: hasDeltaFileWrapper ? cloudProjectsModel.layerObserver.deltaFileWrapper.deletedCount : 0
            readonly property bool isProjectIdle: !!(cloudProjectsModel.currentProject && cloudProjectsModel.currentProject.status === QfCloudProject.Idle)
            readonly property bool canUpload: isProjectIdle && changesCount > 0 && !hasDeltaError
            readonly property bool canSynchronize: isProjectIdle && hasDeltaFileWrapper && !hasDeltaError

            Text {
              id: changesText
              visible: cloudProjectGrid.hasDeltaError
              font: QfTheme.tipFont
              color: QfTheme.errorColor
              text: visible ? qsTr('The locally stored cloud project has been corrupted') + '\n' + cloudProjectsModel.layerObserver.deltaFileWrapper.errorString : ''
              wrapMode: Text.WordWrap
              horizontalAlignment: Text.AlignHCenter
              Layout.bottomMargin: 20
              Layout.fillWidth: true
            }

            ColumnLayout {
              id: cloudActions
              Layout.fillWidth: true
              Layout.bottomMargin: 5
              spacing: 10
              visible: cloudProjectGrid.hasDeltaFileWrapper && !cloudProjectGrid.hasDeltaError

              ColumnLayout {
                id: localChanges
                Layout.fillWidth: true
                spacing: 2
                visible: cloudProjectGrid.changesCount > 0

                Text {
                  Layout.fillWidth: true
                  font: QfTheme.tipFont
                  color: QfTheme.mainTextColor
                  text: qsTr('Local changes')
                }

                RowLayout {
                  Layout.fillWidth: true
                  spacing: 8

                  Flow {
                    Layout.fillWidth: true
                    spacing: 4

                    Repeater {
                      model: [
                        {
                          "count": cloudProjectGrid.addedCount,
                          "label": qsTr('%n addition(s)', '', cloudProjectGrid.addedCount),
                          "color": QfTheme.mainColor,
                          "backgroundColor": Qt.rgba(QfTheme.mainColor.r, QfTheme.mainColor.g, QfTheme.mainColor.b, 0.12)
                        },
                        {
                          "count": cloudProjectGrid.editedCount,
                          "label": qsTr('%n edit(s)', '', cloudProjectGrid.editedCount),
                          "color": QfTheme.secondaryTextColor,
                          "backgroundColor": QfTheme.groupBoxBackgroundColor
                        },
                        {
                          "count": cloudProjectGrid.deletedCount,
                          "label": qsTr('%n deletion(s)', '', cloudProjectGrid.deletedCount),
                          "color": QfTheme.errorColor,
                          "backgroundColor": Qt.rgba(QfTheme.errorColor.r, QfTheme.errorColor.g, QfTheme.errorColor.b, 0.12)
                        }
                      ]

                      Rectangle {
                        width: changeCountChip.width + 20
                        height: changeCountChip.height + 10
                        radius: height / 2
                        color: modelData.backgroundColor
                        visible: modelData.count > 0

                        Row {
                          id: changeCountChip
                          anchors.centerIn: parent
                          spacing: 5

                          Rectangle {
                            anchors.verticalCenter: parent.verticalCenter
                            width: 6
                            height: 6
                            radius: width / 2
                            color: modelData.color
                          }

                          Text {
                            anchors.verticalCenter: parent.verticalCenter
                            font: QfTheme.tinyFont
                            color: modelData.color
                            text: modelData.label
                          }
                        }

                        MouseArea {
                          anchors.fill: parent
                          onClicked: swipeView.currentIndex = 2
                        }
                      }
                    }
                  }

                  QfToolButton {
                    id: showLocalChangesDetails
                    Layout.alignment: Qt.AlignTop
                    width: 36
                    height: 36
                    padding: 0
                    clip: true
                    rotation: 180
                    iconSource: QfTheme.getThemeVectorIcon('ic_arrow_left_white_24dp')
                    iconColor: QfTheme.mainTextColor
                    bgcolor: 'transparent'

                    onClicked: swipeView.currentIndex = 2
                  }
                }
              }

              QfContainerCard {
                id: uploadCard
                Layout.fillWidth: true
                accentColor: QfTheme.cloudColor
                iconSource: QfTheme.getThemeVectorIcon('ic_cloud_upload_24dp')
                title: qsTr('Upload local changes')
                indicatorVisible: cloudProjectGrid.changesCount > 0
                indicatorCount: cloudProjectGrid.changesCount
                description: qsTr('Sends your edits and attachments to the cloud without downloading project updates. Fast and low on data.')
                footnote: {
                  if (!cloudProjectsModel.currentProject) {
                    return '';
                  }
                  const uploadedAt = cloudProjectsModel.currentProject.lastLocalPushDeltas;
                  const timeDeltaMinutes = parseInt(Math.max(popup.currentDateTime - uploadedAt, 0) / (60 * 1000));
                  if (isNaN(timeDeltaMinutes)) {
                    return qsTr('No changes uploaded yet');
                  } else if (timeDeltaMinutes < 1) {
                    return qsTr('Last uploaded just now');
                  } else if (timeDeltaMinutes < 60) {
                    return qsTr('Last uploaded %1 minutes ago').arg(timeDeltaMinutes);
                  } else if (uploadedAt.toLocaleDateString() === popup.currentDateTime.toLocaleDateString()) {
                    return qsTr('Last uploaded today at %1').arg(uploadedAt.toLocaleTimeString(Qt.locale(), Locale.ShortFormat));
                  }
                  return qsTr('Last uploaded on %1').arg(uploadedAt.toLocaleString(Qt.locale(), Locale.ShortFormat));
                }

                QfButton {
                  readonly property real pushProgress: popup.isUploading && cloudProjectsModel.currentProject.pushDeltaProgress < 1 ? cloudProjectsModel.currentProject.pushDeltaProgress : 0

                  Layout.fillWidth: true
                  Layout.topMargin: 4
                  bgcolor: QfTheme.cloudColor
                  color: enabled ? QfTheme.light : QfTheme.mainTextDisabledColor
                  text: {
                    if (popup.isUploading) {
                      return pushProgress > 0 ? qsTr('Uploading %1%').arg(Math.round(pushProgress * 100)) : qsTr('Uploading');
                    }
                    return qsTr('Upload');
                  }
                  enabled: cloudProjectGrid.canUpload
                  showProgress: popup.isUploading
                  progressValue: pushProgress
                  progressColor: QfTheme.cloudColor

                  onClicked: projectPush(false)
                }

                Rectangle {
                  Layout.fillWidth: true
                  Layout.topMargin: 12
                  Layout.bottomMargin: 6
                  Layout.preferredHeight: 1

                  color: QfTheme.controlBorderColor
                }

                RowLayout {
                  Layout.fillWidth: true
                  spacing: 4

                  Label {
                    id: autoPushText
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    font: QfTheme.tipFont
                    wrapMode: Text.WordWrap
                    color: autoPush.checked ? QfTheme.mainTextColor : QfTheme.secondaryTextColor

                    text: qsTr('Auto-upload every %n minute(s)', '', 0 + (cloudProjectsModel.currentProject ? cloudProjectsModel.currentProject.autoPushIntervalMins : 0))

                    MouseArea {
                      anchors.fill: parent
                      onClicked: {
                        if (cloudProjectsModel.currentProject) {
                          if (!!cloudProjectsModel.currentProject.forceAutoPush) {
                            displayToast(qsTr('The current project does not allow for auto-upload to be turned off'));
                          } else {
                            cloudProjectsModel.currentProject.autoPushEnabled = !autoPush.checked;
                          }
                        }
                      }
                    }
                  }

                  QfSwitch {
                    id: autoPush

                    verticalPadding: 0

                    Layout.preferredWidth: 38
                    Layout.preferredHeight: 24
                    Layout.alignment: Qt.AlignVCenter
                    enabled: !(cloudProjectsModel.currentProject && cloudProjectsModel.currentProject.forceAutoPush)
                    checked: !!(cloudProjectsModel.currentProject && cloudProjectsModel.currentProject.autoPushEnabled)

                    onClicked: {
                      if (cloudProjectsModel.currentProject) {
                        cloudProjectsModel.currentProject.autoPushEnabled = checked;
                      }
                    }
                  }
                }
              }

              QfContainerCard {
                id: synchronizeCard
                Layout.fillWidth: true
                accentColor: QfTheme.mainColor
                iconSource: QfTheme.getThemeVectorIcon('ic_cloud_synchronize_24dp')
                title: qsTr('Synchronize project')
                indicatorVisible: cloudProjectsModel.currentProject && (cloudProjectsModel.currentProject.isOutdated || cloudProjectsModel.currentProject.isProjectOutdated)
                description: qsTr('Uploads your edits, then downloads the latest project from QFieldCloud so everything is up to date.')
                footnote: {
                  if (!cloudProjectsModel.currentProject) {
                    return '';
                  }
                  const synchronizedAt = cloudProjectsModel.currentProject.lastLocalExportedAt;
                  const timeDeltaMinutes = parseInt(Math.max(popup.currentDateTime - synchronizedAt, 0) / (60 * 1000));
                  if (isNaN(timeDeltaMinutes)) {
                    return '';
                  } else if (timeDeltaMinutes < 1) {
                    return qsTr('Last synchronized just now');
                  } else if (timeDeltaMinutes < 60) {
                    return qsTr('Last synchronized %1 minutes ago').arg(timeDeltaMinutes);
                  } else if (synchronizedAt.toLocaleDateString() === popup.currentDateTime.toLocaleDateString()) {
                    return qsTr('Last synchronized today at %1').arg(synchronizedAt.toLocaleTimeString(Qt.locale(), Locale.ShortFormat));
                  }
                  return qsTr('Last synchronized on %1').arg(synchronizedAt.toLocaleString(Qt.locale(), Locale.ShortFormat));
                }

                QfButton {
                  Layout.fillWidth: true
                  Layout.topMargin: 4
                  bgcolor: "transparent"
                  color: QfTheme.mainColor
                  text: qsTr('Synchronize')
                  enabled: cloudProjectGrid.canSynchronize

                  onClicked: projectPush(true)
                }
              }
            }

            Timer {
              id: autoPushTimer
              running: !!(cloudProjectsModel.currentProject && cloudProjectsModel.currentProject.autoPushEnabled)
              interval: (cloudProjectsModel.currentProject ? cloudProjectsModel.currentProject.autoPushIntervalMins : 0) * 60 * 1000
              repeat: true

              onRunningChanged: {
                if (running && cloudProjectGrid.canUpload && cloudProjectsModel.currentProject) {
                  const dtStr = cloudProjectsModel.currentProject.lastLocalPushDeltas;
                  if (dtStr) {
                    const dt = new Date(dtStr);
                    const now = new Date();
                    if ((now - dt) >= interval) {
                      projectPush(false);
                    }
                  }
                }
              }

              onTriggered: {
                if (cloudProjectGrid.canUpload) {
                  projectPush(false);
                }
              }
            }

            RowLayout {
              Layout.topMargin: 5
              Layout.bottomMargin: 10
              Layout.alignment: Qt.AlignHCenter
              Layout.maximumWidth: uploadCard.width - 80
              spacing: 20

              ColumnLayout {
                Layout.preferredWidth: (uploadCard.width - 120) / 3
                Layout.alignment: Qt.AlignTop
                spacing: 5

                QfToolButton {
                  id: uploadHistoryEntryButton
                  Layout.alignment: Qt.AlignHCenter
                  round: true
                  bgcolor: Qt.rgba(QfTheme.cloudColor.r, QfTheme.cloudColor.g, QfTheme.cloudColor.b, 0.1)
                  iconSource: QfTheme.getThemeVectorIcon('ic_baseline-list_white_24dp')
                  iconColor: QfTheme.cloudColor

                  onClicked: showHistory()
                }

                Text {
                  Layout.fillWidth: true
                  font: QfTheme.tipFont
                  color: QfTheme.mainTextColor
                  horizontalAlignment: Text.AlignHCenter
                  wrapMode: Text.WordWrap
                  text: qsTr('Changes history')

                  MouseArea {
                    anchors.fill: parent
                    onClicked: showHistory()
                  }
                }
              }

              ColumnLayout {
                Layout.preferredWidth: (uploadCard.width - 120) / 3
                Layout.alignment: Qt.AlignTop
                spacing: 5

                QfToolButton {
                  id: attachmentsEntryButton
                  Layout.alignment: Qt.AlignHCenter
                  round: true
                  bgcolor: Qt.rgba(QfTheme.mainColor.r, QfTheme.mainColor.g, QfTheme.mainColor.b, 0.1)
                  iconSource: QfTheme.getThemeVectorIcon('ic_file_black_24dp')
                  iconColor: QfTheme.mainColor

                  onClicked: showAttachments()
                }

                Text {
                  Layout.fillWidth: true
                  font: QfTheme.tipFont
                  color: QfTheme.mainTextColor
                  horizontalAlignment: Text.AlignHCenter
                  wrapMode: Text.WordWrap
                  text: qsTr('Attachments history')

                  MouseArea {
                    anchors.fill: parent
                    onClicked: showAttachments()
                  }
                }
              }

              ColumnLayout {
                Layout.preferredWidth: (uploadCard.width - 120) / 3
                Layout.alignment: Qt.AlignTop
                spacing: 5

                QfToolButton {
                  id: dangerZoneEntryButton
                  Layout.alignment: Qt.AlignHCenter
                  round: true
                  bgcolor: Qt.rgba(QfTheme.darkRed.r, QfTheme.darkRed.g, QfTheme.darkRed.b, 0.1)
                  iconSource: QfTheme.getThemeVectorIcon('ic_error_outline_24dp')
                  iconColor: QfTheme.darkRed

                  onClicked: swipeView.currentIndex = 0
                }

                Text {
                  Layout.fillWidth: true
                  Layout.alignment: Qt.AlignHCenter
                  font: QfTheme.tipFont
                  color: QfTheme.mainTextColor
                  horizontalAlignment: Text.AlignHCenter
                  wrapMode: Text.WordWrap
                  text: qsTr('Danger zone')

                  MouseArea {
                    anchors.fill: parent
                    onClicked: swipeView.currentIndex = 0
                  }
                }
              }
            }
          }

          Item {
            id: connectionSettings
            Layout.fillWidth: true
            Layout.preferredHeight: swipeView.height - (connectionInformation.visible ? 10 : connectionInformation.childrenRect.height)
            Layout.margins: 0
            Layout.topMargin: connectionInformation.visible ? 10 : connectionInformation.childrenRect.height
            visible: (cloudProjectsModel.currentProjectId || popup.pendingAction != "") && cloudConnection.status !== QfCloudConnection.LoggedIn

            ScrollView {
              id: loginScrollView
              anchors.fill: parent
              ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
              ScrollBar.vertical: QfScrollBar {}
              contentWidth: qfieldCloudLogin.width
              contentHeight: qfieldCloudLogin.childrenRect.height
              clip: true

              QfCloudLogin {
                id: qfieldCloudLogin
                isVisible: connectionSettings.visible
                width: connectionSettings.width
                availableHeight: loginScrollView.availableHeight
                cloudServiceStatus: popup.cloudServiceStatus

                onIsRegistrationVisibleChanged: {
                  if (isRegistrationVisible || cloudConnection.status !== QfCloudConnection.LoggedIn) {
                    return;
                  }
                  if (popup.pendingAction == "connect") {
                    popup.visible = false;
                  } else {
                    connectionSettings.visible = false;
                  }
                }
              }
            }
          }
        }
      }

      Item {
        QfCloudPendingChanges {
          id: cloudPendingChanges
          anchors.fill: parent
          anchors.margins: 10
          isProjectBusy: !cloudProjectsModel.currentProject || cloudProjectsModel.currentProject.status !== QfCloudProject.Idle

          onRevertRequested: deltaUuid => {
            revertChangeDialog.deltaUuid = deltaUuid;
            revertChangeDialog.open();
          }
        }
      }
    }

    Rectangle {
      id: uploadFeedback

      property bool isVisible: uploadLabel.text !== ""

      anchors.left: parent.left
      anchors.right: parent.right
      anchors.bottom: parent.bottom
      anchors.margins: 10
      height: isVisible ? uploadLabel.contentHeight + uploadProgress.height + 25 : 0

      radius: 8
      color: QfTheme.groupBoxBackgroundColor
      clip: true
      opacity: isVisible ? 1 : 0

      Behavior on opacity {
        PropertyAnimation {
          easing.type: Easing.OutQuart
        }
      }

      Column {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 5

        Text {
          id: uploadLabel
          width: parent.width
          wrapMode: Text.WordWrap
          text: ""
          font: QfTheme.tipFont
          color: QfTheme.mainTextColor
        }

        ProgressBar {
          id: uploadProgress
          width: parent.width
          indeterminate: false
          from: 0
          to: 1
        }
      }
    }
  }

  Timer {
    id: delayedPendingAttachmentsUploadTimer
    interval: 300000
    repeat: false

    onTriggered: {
      if (QfCloudUtils.hasPendingAttachments(cloudConnection.username)) {
        platformUtilities.uploadPendingAttachments(cloudConnection);
      }
    }
  }

  Connections {
    target: iface

    function onLoadProjectEnded() {
      transferError.hasError = false;
    }
  }

  Connections {
    target: markupManager
    enabled: cloudProjectsModel.currentProjectId !== ""

    function onCollectionItemsChanged(uuid) {
      if (cloudProjectsModel.currentProject.userRole !== "reader") {
        const collectionPath = markupManager.collectionPath(uuid);
        if (collectionPath !== "") {
          QfCloudUtils.addPendingAttachments(cloudConnection.username, cloudProjectsModel.currentProjectId, [collectionPath], cloudConnection, true);
          delayedPendingAttachmentsUploadTimer.start();
        }
      }
    }
  }

  Connections {
    target: cloudConnection

    function onStatusChanged() {
      if (cloudConnection.status === QfCloudConnection.LoggedIn) {
        fetchSubscriptionInformation();
        if (popup.pendingAction === "cloudify") {
          popup.pendingAction = "";
          cloudify(pendingCreationTitle, pendingUploadPath);
        } else if (popup.pendingAction == "connect" && !qfieldCloudLogin.isRegistrationVisible) {
          popup.visible = false;
        }
      } else if (cloudConnection.status === QfCloudConnection.Disconnected) {
        lastSubscriptionUser = "";
        storageMeterBar.visible = false;
        storageMeterBar.value = 0;
      }
    }

    function onPendingAttachmentsUploadStatus(fileName, fileProgress, uploadPending) {
      let text = qsTr("Uploading %1").arg(fileName);
      if (uploadPending > 0) {
        text += " — " + qsTr("%n file(s) remaining", "", uploadPending);
      }
      uploadLabel.text = text;
      uploadProgress.value = fileProgress;
    }

    function onPendingAttachmentsUploadFinished() {
      uploadLabel.text = "";
    }

    function onSubscriptionInformationReceived(subscriptionInformation) {
      storageMeterBar.loading = false;
      if (subscriptionInformation.storageTotal > 0) {
        showStorageBar(subscriptionInformation.storageUsed, subscriptionInformation.storageTotal, subscriptionInformation.plan, subscriptionInformation.storageThresholdWarning, subscriptionInformation.storageThresholdCritical);
      }
    }
  }

  Connections {
    target: cloudProjectsModel

    function onPushFinished(projectId, isDownloadingProject, hasError, error) {
      if (projectId === cloudProjectsModel.currentProjectId && !isDownloadingProject) {
        popup.isSynchronizing = false;
      }

      if (hasError) {
        if (error.qfcCode === QfCloudError.ErrorCode.ObjectNotFound) {
          transferError.hasError = false;
          displayToast(qsTr("The project was not found or could not be accessed remotely"), 'error');
          return;
        }
        transferError.hasError = true;
        if (transferError.visible) {
          transferError.titleText = error.category !== "" ? error.category : error.message;
          transferError.detailsText = error.rawMessage;
          transferError.externalLink = error.documentationLink;
        }
      } else {
        transferError.hasError = false;
      }
    }

    function onProjectDownloaded(projectId, projectName, projectOwner, hasError, error) {
      if (projectId === cloudProjectsModel.currentProjectId) {
        popup.isSynchronizing = false;
      }
      if (hasError) {
        if (error.qfcCode === QfCloudError.ErrorCode.OverQuota) {
          // Let the storage meter and the toast message inviting users to upgrade subscription
          transferError.hasError = false;
        } else {
          transferError.hasError = true;
          if (transferError.visible) {
            transferError.titleText = error.category !== "" ? error.category : error.message;
            transferError.detailsText = error.rawMessage;
            transferError.externalLink = error.documentationLink;
          }
        }
      } else {
        transferError.hasError = false;
      }

      const cloudProject = cloudProjectsModel.findProject(projectId);
      if (cloudProject.packagedLayerErrors.length !== 0) {
        cloudPackageLayersFeedback.packagedLayersListViewModel = cloudProject.packagedLayerErrors;
        cloudPackageLayersFeedback.visible = true;
      }
    }

    function onProjectCreated(projectId, fromProjectId, hasError, error) {
      if (pendingUploadPath == "") {
        return;
      }
      if (!qfieldCloudPopup.visible) {
        qfieldCloudPopup.visible = true;
      }
      if (hasError) {
        cloudifyError.titleText = error.message;
        return;
      }
      const createdCloudProject = cloudProjectsModel.findProject(projectId);
      if (createdCloudProject) {
        cloudProjectCreationConnection.target = createdCloudProject;
        createdCloudProject.uploadLocalPath(pendingUploadPath, true);
        pendingUploadPath = "";
        pendingCreationTitle = "";
      }
    }
  }

  Connections {
    id: cloudProjectCreationConnection
    target: null

    function onUploadFinished(error) {
      if (error.hasError) {
        cloudifyError.titleText = error.message;
        cloudProjectCreationConnection.target = null;
        return;
      }
      cloudProjectCreationConnection.target.packageAndDownload();
    }

    function onDownloadFinished(error) {
      if (error.hasError) {
        displayToast(error.message, 'error');
      }
      iface.loadFile(cloudProjectCreationConnection.target.localPath, cloudProjectCreationConnection.target.name);
      cloudProjectCreationConnection.target = null;
      popup.close();
    }
  }

  QfDialog {
    id: revertDialog
    parent: mainWindow.contentItem

    property int selectedCount: 0
    property bool isDeleted: false

    title: qsTr("Discard local changes")
    Label {
      width: parent.width
      wrapMode: Text.WordWrap
      text: qsTr("Should local changes be discarded?")
    }

    onAccepted: {
      revertLocalChangesFromCurrentProject();
      swipeView.currentIndex = 1;
    }
    onRejected: {
      visible = false;
      popup.focus = true;
    }
  }

  QfDialog {
    id: revertChangeDialog
    parent: mainWindow.contentItem

    property string deltaUuid: ""

    title: qsTr("Discard local change")
    Label {
      width: parent.width
      wrapMode: Text.WordWrap
      text: qsTr("Should this local change be discarded?")
    }

    onAccepted: {
      if (!cloudProjectsModel.currentProject || cloudProjectsModel.currentProject.status !== QfCloudProject.Idle) {
        displayToast(qsTr("Can't discard change as project is busy"), 'warning');
      } else if (!cloudProjectsModel.revertLocalChangeFromCurrentProject(deltaUuid)) {
        displayToast(qsTr('Failed to discard change'), 'error');
      }
    }
    onRejected: {
      visible = false;
      popup.focus = true;
    }
  }

  QfDialog {
    id: resetDialog
    parent: mainWindow.contentItem

    property int selectedCount: 0
    property bool isDeleted: false

    title: qsTr("Reset cloud project")
    Label {
      width: parent.width
      wrapMode: Text.WordWrap
      text: qsTr("Last warning, resetting the cloud project will erase any local changes, are you sure you want to go ahead?")
    }

    onAccepted: {
      resetCurrentProject();
      swipeView.currentIndex = 1;
    }
    onRejected: {
      visible = false;
      popup.focus = true;
    }
  }

  function goBack() {
    if (isSynchronizing) {
      return;
    }
    if (qfieldCloudLogin.isRegistrationVisible || qfieldCloudLogin.isPasswordResetVisible) {
      qfieldCloudLogin.goBack();
    } else if (swipeView.currentIndex !== 1) {
      swipeView.currentIndex = 1;
    } else if (connectionSettings.visible) {
      if (cloudConnection.status === QfCloudConnection.LoggedIn) {
        connectionSettings.visible = false;
      } else {
        popup.close();
      }
    } else {
      popup.close();
    }
  }

  function show() {
    if (opened) {
      return;
    }
    if (cloudConnection.status === QfCloudConnection.Disconnected && cloudConnection.isReachable) {
      if ((cloudConnection.hasToken || cloudConnection.hasProviderConfiguration)) {
        cloudConnection.login();
      }
      cloudConnection.getServerInformation();
    }
    if (cloudConnection.status === QfCloudConnection.LoggedIn) {
      fetchSubscriptionInformation();
    }
    if (cloudConnection.status === QfCloudConnection.Connecting) {
      displayToast(qsTr('Connecting...'));
    } else if (cloudProjectsModel.currentProject && cloudProjectsModel.currentProject.isProjectOutdated) {
      displayToast(qsTr('This project has an updated project file on the cloud, you are advised to synchronize.'), 'attention');
    } else if (cloudProjectsModel.currentProject && cloudProjectsModel.currentProject.isOutdated) {
      displayToast(qsTr('This project has updated data on the cloud, you should synchronize.'));
    }
    open();
  }

  function projectPush(shouldDownloadUpdates) {
    if (shouldDownloadUpdates && storageMeterBar.value >= 1.0) {
      if (storageMeterBar.relatedUrl != "") {
        displayToast(qsTr("Project %1 cannot be packaged as your available storage is full.").arg(QfProjectUtils.title(qgisProject)), 'info', qsTr('Upgrade storage'), function () {
          Qt.openUrlExternally(storageMeterBar.relatedUrl);
        });
      } else {
        displayToast(qsTr("Project %1 cannot be packaged as the project owner's available storage is full.").arg(QfProjectUtils.title(qgisProject)), 'warning');
      }
      return;
    }

    if (cloudProjectsModel.currentProject && cloudProjectsModel.currentProject.status === QfCloudProject.Idle) {
      popup.isSynchronizing = shouldDownloadUpdates;
      cloudProjectsModel.projectPush(cloudProjectsModel.currentProjectId, shouldDownloadUpdates);
    }
  }

  function revertLocalChangesFromCurrentProject() {
    if (cloudProjectsModel.currentProject && cloudProjectsModel.currentProject.status === QfCloudProject.Idle) {
      if (cloudProjectsModel.revertLocalChangesFromCurrentProject()) {
        displayToast(qsTr('Local changes discarded'));
      } else {
        displayToast(qsTr('Failed to discard changes'), 'error');
      }
    } else {
      displayToast(qsTr('No changes to discard'));
    }
  }

  function resetCurrentProject() {
    cloudProjectsModel.discardLocalChangesFromCurrentProject(cloudProjectsModel.currentProjectId);
    cloudProjectsModel.projectPackageAndDownload(cloudProjectsModel.currentProjectId);
  }

  function cloudify(title, path) {
    if (!opened) {
      show();
    }
    cloudifyError.titleText = QfCloudUtils.checkCloudifyFeasibility(path);
    if (cloudifyError.titleText !== '') {
      return;
    }
    pendingCreationTitle = title;
    pendingUploadPath = path;
    if (cloudConnection.status === QfCloudConnection.LoggedIn) {
      cloudProjectsModel.createProject(title);
    } else {
      popup.pendingAction = "cloudify";
    }
  }

  function fetchSubscriptionInformation() {
    if (cloudConnection.status === QfCloudConnection.LoggedIn) {
      const owner = cloudProjectsModel.currentProject ? cloudProjectsModel.currentProject.owner : cloudConnection.username;
      const isOwnSubscription = !cloudProjectsModel.currentProject || owner === cloudConnection.username;
      if (owner !== lastSubscriptionUser) {
        storageMeterBar.visible = false;
        storageMeterBar.value = 0;
      }
      if (isOwnSubscription) {
        storageMeterBar.loading = true;
        storageMeterBar.visible = true;
      }
      cloudConnection.getSubscriptionInformation(owner);
    }
  }

  function showStorageBar(usedBytes, totalBytes, plan, thresholdWarningBytes, thresholdCriticalBytes) {
    const owner = cloudProjectsModel.currentProject ? cloudProjectsModel.currentProject.owner : cloudConnection.username;
    lastSubscriptionUser = owner;
    const usageRatio = usedBytes / totalBytes;
    const warnRatio = thresholdWarningBytes > 0 ? 1.0 - (thresholdWarningBytes / totalBytes) : 0.8;
    const critRatio = thresholdCriticalBytes > 0 ? 1.0 - (thresholdCriticalBytes / totalBytes) : 0.95;
    storageMeterBar.value = usageRatio;
    storageMeterBar.usageText = qsTr("Used %1 of %2").arg(QfFileUtils.representFileSize(usedBytes, true)).arg(QfFileUtils.representFileSize(totalBytes, true));
    storageMeterBar.relatedUrl = Qt.platform.os !== "ios" ? QfCloudUtils.subscriptionManagementUrl(cloudConnection.url, plan, cloudProjectsModel.currentProject ? cloudProjectsModel.currentProject.owner : "", cloudConnection.username) : "";
    storageMeterBar.warningThreshold = warnRatio;
    storageMeterBar.criticalThreshold = critRatio;
    storageMeterBar.visible = true;
  }

  function showHistory() {
    if (cloudConnection.status === QfCloudConnection.LoggedIn && cloudProjectsModel.currentProject) {
      qfieldCloudDeltaHistory.model.cloudProjectId = cloudProjectsModel.currentProject.id;
      qfieldCloudDeltaHistory.open();
    }
  }

  function showAttachments() {
    if (cloudProjectsModel.currentProject) {
      qfieldCloudAttachmentsHistory.model.cloudProject = cloudProjectsModel.currentProject;
      qfieldCloudAttachmentsHistory.open();
    }
  }
}
```


