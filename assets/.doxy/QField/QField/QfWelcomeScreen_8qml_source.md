

# File QfWelcomeScreen.qml

[**File List**](files.md) **>** [**app**](dir_5194e5fea318fda12687127c23f8aba1.md) **>** [**qml**](dir_408f7dc2ccecf14179dc3d37678eaa5b.md) **>** [**QfWelcomeScreen.qml**](QfWelcomeScreen_8qml.md)

[Go to the documentation of this file](QfWelcomeScreen_8qml.md)


```C++
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Particles
import QtCore
import org.qfield.core
import org.qfield.gui

Page {
  id: welcomeScreen

  property bool firstShown: false
  property bool showNews: false

  property alias model: recentProjectsList.model

  signal showAbout
  signal showLocalDataPicker
  signal showQFieldCloudScreen
  signal showSettings
  signal showProjectCreationScreen

  visible: false
  focus: visible

  Settings {
    id: welcomeSettings
    category: 'QField'

    property string baseMapProject: ''
    property string defaultProject: ''
    property bool loadProjectOnLaunch: false
  }

  Rectangle {
    id: welcomeBackground
    objectName: "welcomeBackground"
    anchors.fill: parent
    gradient: Gradient {
      GradientStop {
        position: 0.0
        color: QfTheme.darkTheme ? "#99000000" : "#99A5A5A5"
      }
      GradientStop {
        position: 0.33
        color: QfTheme.mainBackgroundColor
      }
    }
  }

  Flickable {
    id: welcomeFlickable
    objectName: "welcomeFlickable"
    anchors.fill: parent
    anchors.topMargin: Math.max(mainWindow.sceneTopMargin + 58, (mainWindow.height - welcomeLayout.height) / 2 - 50)
    // Margins below are deliberately outside of the anchors for nicer content display
    leftMargin: mainWindow.sceneLeftMargin
    rightMargin: mainWindow.sceneRightMargin
    bottomMargin: mainWindow.sceneBottomMargin
    ScrollBar.vertical: QfScrollBar {
      opacity: active
      _maxSize: 4
      _minSize: 2

      Behavior on opacity {
        NumberAnimation {
          duration: 200
        }
      }
    }
    contentWidth: welcomeLayout.width
    contentHeight: welcomeLayout.height
    clip: true

    ColumnLayout {
      id: welcomeLayout
      objectName: "welcomeLayout"
      spacing: 4

      width: mainWindow.width - mainWindow.sceneLeftMargin - mainWindow.sceneRightMargin

      RowLayout {
        id: welcomeScreenLogoContainer
        objectName: "welcomeScreenLogoContainer"
        spacing: welcomeScreenLogo.imageSize / 4

        Layout.margins: 6
        Layout.topMargin: 0
        Layout.bottomMargin: 24
        Layout.alignment: Qt.AlignVCenter | Qt.AlignHCenter

        Layout.maximumWidth: Math.min(parent.width, welcomeScreenLogo.imageSize + welcomeScreenTitleMetrics.advanceWidth(welcomeScreenTitle.text) + spacing + 5)

        QfImageDial {
          id: welcomeScreenLogo
          objectName: "welcomeScreenLogo"

          property real imageSize: Math.min(48, mainWindow.width / 6)
          property real pressedValue: -1

          Layout.preferredWidth: imageSize
          Layout.preferredHeight: imageSize

          source: "qrc:/images/app_logo.svg"
          rotationOffset: 220
          value: 1

          onPressedChanged: {
            if (pressed) {
              pressedValue = -1;
            } else {
              if (pressedValue == -1 || Math.abs(value - pressedValue) < 0.05) {
                welcomeScreen.showAbout();
              }
              pressedValue = -1;
            }
          }

          onValueChanged: {
            if (pressed && pressedValue == -1) {
              pressedValue = value;
            }
          }
        }

        Text {
          id: welcomeScreenTitle
          objectName: "welcomeScreenTitle"

          Layout.fillWidth: true

          font.pointSize: welcomeScreenLogo.imageSize * 0.5
          font.bold: true
          color: QfTheme.mainTextColor
          text: Qfield.name
          wrapMode: Text.WordWrap
        }

        FontMetrics {
          id: welcomeScreenTitleMetrics
          font: welcomeScreenTitle.font
        }
      }

      ColumnLayout {
        id: welcomeCardContainer
        objectName: "welcomeCardContainer"
        Layout.alignment: Qt.AlignVCenter | Qt.AlignHCenter
        Layout.fillWidth: true
        Layout.maximumWidth: 410

        QfWelcomeCard {
          id: newsOptInView
          visible: false
          Layout.fillWidth: true
          Layout.margins: 6
          Layout.topMargin: 0
          Layout.bottomMargin: 24

          QfWelcomeCard.Panel {
            message: qsTr("%1 can display its latest news and useful tips on launch.").arg(Qfield.name)

            QfButton {
              Layout.fillWidth: true
              Layout.preferredHeight: 36
              Layout.preferredWidth: 0
              text: qsTr('I prefer not')
              bgcolor: "transparent"
              color: QfTheme.mainColor

              onClicked: {
                qfieldSettings.showNews = false;
                newsOptInView.visible = false;
              }
            }

            QfButton {
              Layout.fillWidth: true
              Layout.preferredHeight: 36
              Layout.preferredWidth: 0
              text: qsTr('I agree')

              onClicked: {
                qfieldSettings.showNews = true;
                newsOptInView.visible = false;
              }
            }
          }
        }

        QfWelcomeCard {
          id: newsView
          visible: newsParser.items.length > 0 && !(feedbackView.visible && !feedbackView.collapsed) && !(collectionView.visible && !collectionView.collapsed)
          interactive: count > 1
          uniformHeight: true
          Layout.fillWidth: true
          Layout.margins: 6
          Layout.topMargin: 0
          Layout.bottomMargin: newsPageIndicator.visible ? 0 : 24

          Repeater {
            model: newsParser.items

            QfWelcomeCard.Panel {
              required property var modelData

              closable: true
              collapseOnClose: false
              title: modelData.title
              message: QfStringUtils.snippet(modelData.description, 160)
              messageMaximumLineCount: 3
              imageSource: modelData.imageUrl

              onCloseClicked: newsParser.dismiss(modelData.uuid)

              QfButton {
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                text: qsTr("Read more")
                bgcolor: "transparent"
                color: QfTheme.mainColor

                onClicked: {
                  Qt.openUrlExternally(modelData.url);
                  newsParser.dismiss(modelData.uuid);
                }
              }
            }
          }
        }

        PageIndicator {
          id: newsPageIndicator
          visible: newsView.count > 1

          Layout.topMargin: 6
          Layout.bottomMargin: 8
          padding: 0
          Layout.alignment: Qt.AlignHCenter
          count: newsView.count
          currentIndex: newsView.currentIndex

          delegate: Rectangle {
            required property int index

            implicitWidth: 6
            implicitHeight: 6
            radius: 3
            color: QfTheme.mainColor
            opacity: index === newsPageIndicator.currentIndex ? 1 : 0.3
          }
        }

        QfWelcomeCard {
          id: feedbackView
          visible: false
          Layout.fillWidth: true
          Layout.margins: 6
          Layout.topMargin: 0
          Layout.bottomMargin: 24
          currentIndex: 1

          QfWelcomeCard.Panel {
            id: ohno
            closable: true
            message: qsTr("We're sorry to hear that. Click on the button below to comment or seek support.")

            QfButton {
              Layout.fillWidth: true
              Layout.preferredHeight: 36
              text: qsTr("Reach out")
              icon.source: QfTheme.getThemeVectorIcon('ic_create_white_24dp')

              onClicked: {
                Qt.openUrlExternally("https://www.qfield.org/");
                feedbackView.collapse();
              }
            }
          }

          QfWelcomeCard.Panel {
            id: intro
            closable: true
            title: qsTr("How's %1 working for you?").arg(Qfield.name)

            QfButton {
              Layout.fillWidth: true
              Layout.preferredHeight: 36
              Layout.preferredWidth: 0
              text: qsTr("Could be better")
              icon.source: QfTheme.getThemeVectorIcon('ic_thumb_down_white_24dp')
              display: AbstractButton.IconOnly
              bgcolor: "transparent"
              color: QfTheme.mainColor

              onClicked: {
                feedbackView.currentIndex = 0;
              }
            }

            QfButton {
              Layout.fillWidth: true
              Layout.preferredHeight: 36
              Layout.preferredWidth: 0
              text: qsTr("Loving it")
              icon.source: QfTheme.getThemeVectorIcon('ic_thumb_up_white_24dp')
              display: AbstractButton.IconOnly

              onClicked: {
                if (Qt.platform.os === "android" || Qt.platform.os === "ios" || Qt.platform.os === "windows") {
                  feedbackView.currentIndex = 2;
                } else {
                  feedbackView.collapse();
                }
              }
            }
          }

          QfWelcomeCard.Panel {
            id: ohyeah
            closable: true
            message: qsTr("That's great! We'd love for you to click on the button below and leave a review.")

            QfButton {
              Layout.fillWidth: true
              Layout.preferredHeight: 36
              text: qsTr("Rate us")
              icon.source: QfTheme.getThemeVectorIcon('ic_star_white_24dp')

              onClicked: {
                if (Qt.platform.os === "windows") {
                  Qt.openUrlExternally("https://apps.microsoft.com/detail/xp99h3bcx4bw7f");
                } else if (Qt.platform.os === "android") {
                  Qt.openUrlExternally("market://details?id=ch.opengis.qfield");
                } else if (Qt.platform.os === "ios") {
                  Qt.openUrlExternally("itms-apps://itunes.apple.com/app/qfield-for-qgis/id1531726814");
                }
                feedbackView.collapse();
              }
            }
          }
        }

        QfWelcomeCard {
          id: collectionView
          visible: false
          Layout.fillWidth: true
          Layout.margins: 6
          Layout.topMargin: 0
          Layout.bottomMargin: 24
          currentIndex: 1

          QfWelcomeCard.Panel {
            id: collectionOhno
            message: qsTr("Anonymized metrics collection has been disabled. You can re-enable through the settings panel.")
          }

          QfWelcomeCard.Panel {
            id: collectionIntro
            message: qsTr("To improve stability for everyone, %1 collects and sends anonymized metrics.").arg(Qfield.name)

            QfButton {
              Layout.fillWidth: true
              Layout.preferredHeight: 36
              Layout.preferredWidth: 0
              text: qsTr('I prefer not')
              bgcolor: "transparent"
              color: QfTheme.mainColor

              onClicked: {
                qfieldSettings.enableInfoCollection = false;
                collectionView.collapse();
              }
            }

            QfButton {
              Layout.fillWidth: true
              Layout.preferredHeight: 36
              Layout.preferredWidth: 0
              text: qsTr('I agree')

              onClicked: {
                qfieldSettings.enableInfoCollection = true;
                collectionView.collapse();
              }
            }
          }
        }
      }

      Text {
        id: welcomeText
        objectName: "welcomeText"
        visible: !feedbackView.visible && text !== ""
        Layout.leftMargin: 6
        Layout.rightMargin: 6
        Layout.topMargin: 2
        Layout.bottomMargin: 10
        Layout.fillWidth: true
        Layout.maximumWidth: 410
        Layout.alignment: Qt.AlignVCenter | Qt.AlignHCenter
        text: ""
        font: QfTheme.defaultFont
        color: QfTheme.mainTextColor
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
      }

      Item {
        id: welcomeContainer
        objectName: "welcomeContainer"
        Layout.leftMargin: 6
        Layout.rightMargin: 6
        Layout.topMargin: 8
        Layout.bottomMargin: 8
        Layout.fillWidth: true
        Layout.maximumWidth: 410
        Layout.preferredHeight: welcomeContent.height
        Layout.alignment: Qt.AlignVCenter | Qt.AlignHCenter

        ColumnLayout {
          id: welcomeContent
          objectName: "welcomeContent"
          width: parent.width
          spacing: 12

          Container {
            id: welcomeActionsContainer
            objectName: "welcomeActionsContainer"
            Layout.preferredWidth: Math.min(welcomeActionsListView.contentWidth, welcomeContent.width)
            Layout.preferredHeight: Math.max(welcomeActionCloud.height, welcomeActionLocalProjects.height, welcomeActionNewProject.height)
            Layout.alignment: Qt.AlignTop | Qt.AlignHCenter
            clip: true

            readonly property real itemWidth: count > 3 ? welcomeContent.width / 3.3 : welcomeContent.width / 3

            contentItem: ListView {
              id: welcomeActionsListView
              model: parent.contentModel
              width: parent.width
              height: parent.height
              orientation: ListView.Horizontal
              spacing: 0
              ScrollBar.horizontal: QfScrollBar {
                policy: contentWidth > width ? ScrollBar.AsNeeded : ScrollBar.AlwaysOff
              }
            }

            QfWelcomeAction {
              id: welcomeActionCloud
              objectName: "welcomeActionCloud"
              width: welcomeActionsContainer.itemWidth
              iconSource: QfTheme.getThemeVectorIcon("ic_cloud_active_24dp")
              iconColor: QfTheme.cloudColor
              label: qsTr("QFieldCloud\nprojects")
              onClicked: showQFieldCloudScreen()
            }

            QfWelcomeAction {
              id: welcomeActionLocalProjects
              objectName: "welcomeActionLocalProjects"
              width: welcomeActionsContainer.itemWidth
              iconSource: QfTheme.getThemeVectorIcon("ic_folder_open_black_24dp")
              iconColor: QfTheme.mainColor
              label: qsTr("Local projects and\n datasets")
              onClicked: {
                platformUtilities.requestStoragePermission();
                showLocalDataPicker();
              }
            }

            QfWelcomeAction {
              id: welcomeActionNewProject
              objectName: "welcomeActionNewProject"
              width: welcomeActionsContainer.itemWidth
              iconSource: QfTheme.getThemeVectorIcon("ic_add_white_24dp")
              iconColor: QfTheme.mainColor
              label: qsTr("Create new\nproject")
              onClicked: showProjectCreationScreen()
            }
          }

          Text {
            id: recentProjectsText
            objectName: "recentProjectsText"
            Layout.fillWidth: true
            Layout.topMargin: 18
            visible: recentProjectsList.count > 0
            font: QfTheme.strongTipFont
            color: QfTheme.mainTextColor
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: qsTr("Recently Opened")
          }

          Rectangle {
            id: recentProjectsContainer
            objectName: "recentProjectsContainer"
            Layout.fillWidth: true
            Layout.preferredHeight: recentProjectsList.height
            color: "transparent"

            ListView {
              id: recentProjectsList
              objectName: "recentProjectsList"
              ScrollBar.vertical: QfScrollBar {}
              flickableDirection: Flickable.AutoFlickIfNeeded
              boundsBehavior: Flickable.StopAtBounds
              clip: true
              width: parent.width
              height: contentItem.childrenRect.height

              delegate: QfProjectThumbnail {
                property string path: ProjectPath
                property var type: ProjectType
                property int changesCount: CloudProject ? CloudProject.deltasCount : 0
                property bool isOutdated: CloudProject ? CloudProject.isOutdated : false
                readonly property bool showSync: isOutdated
                readonly property bool showPush: changesCount > 0

                objectName: "loadProjectItem_1" // todo, suffix with e.g. ProjectTitle
                previewImageSource: welcomeScreen.visible && ProjectThumbnail !== "" ? QfUrlUtils.fromString(ProjectThumbnail) : ''
                showType: true

                primaryBadge.badgeText.text: changesCount > 0 ? changesCount : ''
                primaryBadge.badgeText.color: QfTheme.light
                primaryBadge.visible: showSync || showPush
                primaryBadge.color: showSync ? QfTheme.mainColor : QfTheme.cloudColor
                primaryBadge.border.color: QfTheme.mainBackgroundColor
                primaryBadge.border.width: 1
                primaryBadge.enableGradient: showSync && showPush

                projectTypeSource: switch (ProjectType) {
                case QfProjectListModel.ProjectType.LocalProject:
                case QfProjectListModel.ProjectType.LinkProject:
                  return QfTheme.getThemeVectorIcon('ic_map_param_48dp');
                case QfProjectListModel.ProjectType.CloudProject:
                  return QfTheme.getThemeVectorIcon('ic_cloud_project_param_48dp');
                case QfProjectListModel.ProjectType.LocalDataset:
                  return QfTheme.getThemeVectorIcon('ic_file_param_48dp');
                default:
                  return '';
                }
                projectTitle.text: ProjectTitle
                projectNote: {
                  var notes = [];
                  if (index == 0) {
                    var firstRun = settings && !settings.value("/QField/FirstRunFlag", false);
                    if (!firstRun && firstShown === false)
                      notes.push(qsTr("Last session"));
                  }
                  if (ProjectPath === welcomeSettings.defaultProject) {
                    notes.push(qsTr("Default project"));
                  }
                  if (ProjectPath === welcomeSettings.baseMapProject) {
                    notes.push(qsTr("Base map"));
                  }
                  if (notes.length > 0) {
                    return notes.join('; ');
                  } else {
                    return "";
                  }
                }
              }

              MouseArea {
                property Item pressedItem
                anchors.fill: parent
                onClicked: mouse => {
                  var item = recentProjectsList.itemAt(mouse.x, mouse.y);
                  if (item) {
                    switch (item.type) {
                    case QfProjectListModel.ProjectType.CloudProject:
                      if (cloudConnection.hasToken && cloudConnection.status !== QfCloudConnection.LoggedIn && cloudConnection.isReachable) {
                        cloudConnection.login();
                      }
                      iface.loadFile(item.path, item.projectTitle.text);
                      break;
                    case QfProjectListModel.ProjectType.LocalProject:
                    case QfProjectListModel.ProjectType.LocalDataset:
                      iface.loadFile(item.path, item.projectTitle.text);
                      break;
                    case QfProjectListModel.ProjectType.LinkProject:
                      iface.importUrl(item.path, item.projectTitle.text, true);
                      break;
                    }
                  }
                }
                onPressed: mouse => {
                  var item = recentProjectsList.itemAt(mouse.x, mouse.y);
                  if (item) {
                    pressedItem = item;
                    pressedItem.isPressed = true;
                  }
                }
                onCanceled: {
                  if (pressedItem) {
                    pressedItem.isPressed = false;
                    pressedItem = null;
                  }
                }
                onReleased: {
                  if (pressedItem) {
                    pressedItem.isPressed = false;
                    pressedItem = null;
                  }
                }
                onPressAndHold: mouse => {
                  var item = recentProjectsList.itemAt(mouse.x, mouse.y);
                  if (item) {
                    recentProjectActions.recentProjectPath = item.path;
                    recentProjectActions.recentProjectType = item.type;
                    recentProjectActions.popup(mouse.x, mouse.y);
                  }
                }
              }

              QfMenu {
                id: recentProjectActions

                property string recentProjectPath: ''
                property var recentProjectType: undefined

                title: qsTr('Recent Project Actions')

                topMargin: mainWindow.sceneTopMargin
                bottomMargin: mainWindow.sceneBottomMargin

                MenuItem {
                  id: defaultProject
                  visible: recentProjectActions.recentProjectType != QfProjectListModel.ProjectType.LinkProject

                  font: QfTheme.defaultFont
                  width: parent.width
                  height: visible ? 48 : 0
                  leftPadding: QfTheme.menuItemCheckLeftPadding
                  checkable: true
                  checked: recentProjectActions.recentProjectPath === welcomeSettings.defaultProject

                  text: qsTr("Default project")
                  onTriggered: {
                    welcomeSettings.defaultProject = recentProjectActions.recentProjectPath === welcomeSettings.defaultProject ? '' : recentProjectActions.recentProjectPath;
                  }
                }

                MenuItem {
                  id: baseMapProject
                  visible: recentProjectActions.recentProjectType != QfProjectListModel.ProjectType.LinkProject

                  font: QfTheme.defaultFont
                  width: parent.width
                  height: visible ? 48 : 0
                  leftPadding: QfTheme.menuItemCheckLeftPadding
                  checkable: true
                  checked: recentProjectActions.recentProjectPath === welcomeSettings.baseMapProject

                  text: qsTr("Individual datasets base map")
                  onTriggered: {
                    welcomeSettings.baseMapProject = recentProjectActions.recentProjectPath === welcomeSettings.baseMapProject ? '' : recentProjectActions.recentProjectPath;
                  }
                }

                MenuSeparator {
                  visible: baseMapProject.visible
                  width: parent.width
                  height: visible ? undefined : 0
                }

                MenuItem {
                  id: removeProject

                  font: QfTheme.defaultFont
                  width: parent.width
                  height: visible ? 48 : 0
                  leftPadding: QfTheme.menuItemIconlessLeftPadding

                  text: qsTr("Remove from recently opened")
                  onTriggered: {
                    projectListModel.removeRecentProject(recentProjectActions.recentProjectPath);
                  }
                }
              }
            }
          }

          RowLayout {
            id: reloadOnLaunchContainer
            objectName: "reloadOnLaunchContainer"
            Layout.leftMargin: 10
            Layout.rightMargin: 10
            Layout.bottomMargin: mainWindow.sceneBottomMargin

            Label {
              Layout.fillWidth: true
              Layout.alignment: Qt.AlignVCenter
              topPadding: 10
              bottomPadding: 10
              font: QfTheme.tipFont
              wrapMode: Text.WordWrap
              color: QfTheme.mainTextColor

              text: welcomeSettings.defaultProject != '' ? qsTr('Load default project on launch') : qsTr('Load last opened project on launch')

              MouseArea {
                anchors.fill: parent
                onClicked: reloadOnLaunchSwitch.checked = !reloadOnLaunchSwitch.checked
              }
            }

            QfSwitch {
              id: reloadOnLaunchSwitch
              Layout.preferredWidth: implicitContentWidth
              Layout.alignment: Qt.AlignVCenter
              width: implicitContentWidth

              checked: welcomeSettings.loadProjectOnLaunch
              onCheckedChanged: {
                welcomeSettings.loadProjectOnLaunch = checked;
              }
            }
          }
        }
      }
    }
  }

  Column {
    spacing: 4
    anchors {
      top: parent.top
      left: parent.left
      topMargin: mainWindow.sceneTopMargin + 4
      leftMargin: mainWindow.sceneLeftMargin + 4
    }

    QfActionButton {
      id: welcomeCurrentProjectActionButton
      objectName: "welcomeCurrentProjectActionButton"
      toolImage: QfTheme.getThemeVectorIcon('ic_arrow_left_white_24dp')
      toolText: qsTr('Return to map')
      backgroundless: true
      visible: qgisProject && !!qgisProject.homePath
      innerActionIcon.visible: false

      onClicked: {
        welcomeScreen.visible = false;
      }
    }

    QfToolButton {
      id: welcomeSettingsButton
      objectName: "welcomeSettingsButton"
      iconSource: QfTheme.getThemeVectorIcon('ic_tune_white_24dp')
      iconColor: QfTheme.mainTextColor
      bgcolor: "transparent"
      round: true

      onClicked: {
        showSettings();
      }
    }
  }

  QfToolButton {
    id: welcomeExitButton
    objectName: "welcomeExitButton"
    visible: (Qt.platform.os === "ios" || Qt.platform.os === "android" || mainWindow.sceneBorderless)
    anchors {
      top: parent.top
      right: parent.right
      topMargin: mainWindow.sceneTopMargin + 4
      rightMargin: mainWindow.sceneRightMargin + 4
    }
    iconSource: QfTheme.getThemeVectorIcon('ic_shutdown_24dp')
    iconColor: QfTheme.mainTextColor
    bgcolor: "transparent"
    round: true

    onClicked: {
      if (cloudConnection.isReachable && settings.valueBool("/QField/showPendingChangesDialog", true)) {
        const deltaFileWrapper = cloudProjectsModel.layerObserver.deltaFileWrapper;
        if (deltaFileWrapper && deltaFileWrapper.count > 0) {
          uploadLocalChangesDialog.open();
          return;
        }
      }
      mainWindow.closeAlreadyRequested = true;
      mainWindow.close();
    }
  }

  QfDialog {
    id: uploadLocalChangesDialog
    parent: mainWindow.contentItem
    closePolicy: Popup.NoAutoClose

    width: Math.min(mainWindow.width - QfTheme.popupScreenEdgeVerticalMargin * 2, 300)

    title: qsTr("Local changes")

    Column {
      width: parent.width
      spacing: 20

      Label {
        width: parent.width
        wrapMode: Text.WordWrap
        text: qsTr("Pending changes are present, do you want to upload them now or keep them pending and close the cloud project and app?")
      }

      CheckBox {
        id: dontShowAgainCheckBox
        text: qsTr("Don't show this again")
        font: QfTheme.defaultFont
      }
    }

    onAboutToShow: {
      standardButton(Dialog.Yes).text = qsTr("Upload now");
      standardButton(Dialog.No).text = qsTr("Close");
    }

    onAccepted: {
      settings.setValue("/QField/showPendingChangesDialog", !dontShowAgainCheckBox.checked);
      mainWindow.openCloudPopup();
    }

    onRejected: {
      settings.setValue("/QField/showPendingChangesDialog", !dontShowAgainCheckBox.checked);
      mainWindow.closeAlreadyRequested = true;
      mainWindow.close();
    }

    standardButtons: Dialog.Yes | Dialog.No
  }

  // Sparkles & unicorns
  Rectangle {
    anchors.fill: parent
    color: "#00000000"
    visible: welcomeScreenLogo.value < 0.1

    MouseArea {
      id: mouseArea
      anchors.fill: parent
      acceptedButtons: Qt.LeftButton | Qt.RightButton
      hoverEnabled: true
      propagateComposedEvents: true
      onReleased: mouse.accepted = false
      onDoubleClicked: mouse.accepted = false
      onPressAndHold: mouse.accepted = false
      onClicked: mouse => {
        burstSomeSparkles(mouse.x, mouse.y);
        mouse.accepted = false;
      }
      onPressed: mouse => {
        burstSomeSparkles(mouse.x, mouse.y);
        mouse.accepted = false;
      }
      onPositionChanged: mouse => {
        burstSomeSparkles(mouse.x, mouse.y);
        mouse.accepted = false;
      }
    }

    ParticleSystem {
      id: particles
      running: welcomeScreenLogo.value < 0.1
    }

    ParticleSystem {
      id: unicorns
      running: welcomeScreenLogo.value < 0.1
    }

    ImageParticle {
      anchors.fill: parent
      system: particles
      source: "qrc:///particleresources/star.png"
      sizeTable: "qrc:///images/sparkleSize.png"
      alpha: 1
      colorVariation: 0.3
    }

    ImageParticle {
      anchors.fill: parent
      system: unicorns
      source: "qrc:///images/icons/unicorn.png"
      alpha: 1
      redVariation: 0
      blueVariation: 0
      greenVariation: 0
      rotation: 0
      rotationVariation: 360
    }

    Emitter {
      id: emitterParticles
      x: -100
      y: -100
      system: particles
      emitRate: 60
      lifeSpan: 700
      size: 50
      sizeVariation: 10
      maximumEmitted: 100
      velocity: AngleDirection {
        angle: 0
        angleVariation: 360
        magnitude: 100
        magnitudeVariation: 50
      }
    }

    Emitter {
      id: emitterUnicorns
      x: -100
      y: -100
      system: unicorns
      emitRate: 20
      lifeSpan: 900
      size: 70
      sizeVariation: 10
      maximumEmitted: 100
      velocity: AngleDirection {
        angle: 90
        angleVariation: 20
        magnitude: 200
        magnitudeVariation: 50
      }
    }
  }

  function burstSomeSparkles(x, y) {
    emitterParticles.burst(50, x, y);
    emitterUnicorns.burst(1, x, y);
  }

  function adjustWelcomeScreen() {
    if (visible) {
      if (firstShown) {
        welcomeText.text = "";
      } else {
        var firstRun = !settings.valueBool("/QField/FirstRunDone", false);
        if (firstRun) {
          welcomeText.text = recentProjectsList.count > 0 ? qsTr("First time using this application? Try the sample projects listed below.") : "";
          settings.setValue("/QField/FirstRunDone", true);
          settings.setValue("/QField/showMapCanvasGuide", true);
        } else {
          welcomeText.text = "";
        }
      }
    }
  }

  QfNewsParser {
    id: newsParser
    feedUrl: "https://qfield.org/blog/feed.xml"
    enabled: welcomeScreen.showNews

    onEnabledChanged: {
      if (enabled) {
        fetch();
      }
    }
  }

  Component.onCompleted: {
    adjustWelcomeScreen();
    if (newsParser.enabled) {
      newsParser.fetch();
    }
    const runCount = settings.value("/QField/RunCount", 0) * 1;
    if (runCount > 0) {
      // Avoid throwing new guides to pre-existing users upgrading
      settings.setValue("/QField/showCloudButtonGuide", false);
    }
    const feedbackFormShown = settings.value("/QField/FeedbackFormShown", false);
    if (!feedbackFormShown) {
      let now = new Date();
      let dt = settings.value("/QField/FirstRunDate", "");
      if (dt != "") {
        dt = new Date(dt);
        let daysToPrompt = 30;
        let runsToPrompt = 5;
        if (runCount >= runsToPrompt && (now - dt) >= (daysToPrompt * 24 * 60 * 60 * 1000)) {
          if (Qfield.name === "QField") {
            feedbackView.visible = true;
          }
          settings.setValue("/QField/FeedbackFormShown", true);
        }
      } else {
        settings.setValue("/QField/FirstRunDate", now.toISOString());
      }
    }
    if (platformUtilities.capabilities & QfPlatformUtilities.SentryFramework) {
      var collectionFormShown = settings.value("/QField/CollectionFormShownV2", false);
      if (!collectionFormShown) {
        collectionView.visible = true;
        settings.setValue("/QField/CollectionFormShownV2", true);
      }
    }
    if (Qfield.name.indexOf("QField") >= 0 && !welcomeScreen.showNews && !collectionView.visible && !feedbackView.visible) {
      const newsFormShown = settings.value("/QField/NewsFormShown", false);
      if (!newsFormShown) {
        newsOptInView.visible = true;
        settings.setValue("/QField/NewsFormShown", true);
      }
    }
    settings.setValue("/QField/RunCount", runCount + 1);
    if (welcomeSettings.defaultProject != '') {
      if (!QfFileUtils.fileExists(welcomeSettings.defaultProject)) {
        welcomeSettings.defaultProject = '';
      }
    }
  }

  onVisibleChanged: {
    if (!visible) {
      welcomeText.text = "";
      feedbackView.visible = false;
      collectionView.visible = false;
      newsOptInView.visible = false;
      firstShown = true;
    }
  }

  Keys.onReleased: event => {
    if (event.key === Qt.Key_Back || event.key === Qt.Key_Escape) {
      if (qgisProject.fileName != '') {
        event.accepted = true;
        visible = false;
      } else {
        event.accepted = false;
      }
    }
  }
}
```


