import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuickAutofill
import org.qfield.core
import org.qfield.app
import org.qfield.gui

/**
 * \ingroup qml_app
 */
Item {
  id: qfieldCloudLogin

  property bool hasCredentialsAuthentication: true
  property bool isVisible: false
  property bool isServerUrlVisible: false
  property bool isRegistrationVisible: false
  property real availableHeight: 0
  property bool isPasswordResetVisible: false
  property QfCloudStatus cloudServiceStatus: null
  property var autofillService: AutofillService
  property bool autofillLoginPending: false
  readonly property bool defaultServerSelected: currentServerUrl() === cloudConnection.defaultUrl

  width: parent.width

  FontMetrics {
    id: fontMetrics
    font: QfTheme.defaultFont
  }

  ColumnLayout {
    id: connectionSettings
    anchors.horizontalCenter: parent.horizontalCenter
    width: Math.min(410, parent.width - 20)
    visible: !qfieldCloudLogin.isRegistrationVisible && !qfieldCloudLogin.isPasswordResetVisible

    ColumnLayout {
      Layout.fillWidth: true
      Layout.fillHeight: true
      Layout.minimumHeight: qfieldCloudLogin.availableHeight
      spacing: 10

      Image {
        id: logo

        property string defaultLogo: "qrc:/images/qfieldcloud_logo.svg"

        Layout.alignment: Qt.AlignVCenter | Qt.AlignHCenter
        Layout.topMargin: 10
        Layout.bottomMargin: 10
        Layout.maximumWidth: 210
        Layout.maximumHeight: 185
        fillMode: Image.PreserveAspectFit
        smooth: true
        mipmap: true
        source: cloudConnection.url !== cloudConnection.defaultUrl && cloudConnection.serverInformation.whitelabel.logoMain !== '' ? cloudConnection.serverInformation.whitelabel.logoMain : defaultLogo

        onStatusChanged: {
          // In case the whitelabel logo fails to load, revert to the default QFieldCloud logo
          if (status == Image.Error) {
            source = defaultLogo;
          }
        }
      }

      QfTextField {
        id: serverUrlField
        objectName: "serverUrlField"
        Layout.fillWidth: true
        visible: cloudConnection.status !== QfCloudConnection.LoggedIn && isServerUrlVisible
        enabled: cloudConnection.status === QfCloudConnection.Disconnected
        font: QfTheme.defaultFont
        rightPadding: serverMenuButton.width + leftPadding
        color: activeFocus ? usernameField.color : "transparent"
        placeholderText: activeFocus ? qsTr("Connect to (leave empty to use default)") : qsTr("Connect to")
        inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase | Qt.ImhPreferLowercase

        onTextEdited: {
          let cleanedUrl = currentServerUrl();
          if (cleanedUrl === "") {
            cleanedUrl = cloudConnection.defaultUrl;
          }

          if (cleanedUrl !== cloudConnection.url) {
            applyUrlTimer.restart();
          } else {
            applyUrlTimer.stop();
          }
        }

        onActiveFocusChanged: {
          if (activeFocus && text === cloudConnection.defaultUrl) {
            text = '';
          } else if (!activeFocus && text.trim() === "") {
            text = cloudConnection.defaultUrl;
          }
        }

        QfToolButton {
          id: serverMenuButton
          z: 1
          enabled: serverUrlField.enabled
          visible: enabled
          iconSource: QfTheme.getThemeVectorIcon('ic_dot_menu_black_24dp')
          iconColor: QfTheme.mainTextColor
          anchors.right: serverUrlField.right
          anchors.verticalCenter: serverUrlField.verticalCenter

          onClicked: {
            serverMenu.handleActiveFocus = serverUrlField.activeFocus;
            serverMenu.popup(0, 0);
          }
        }

        QfMenu {
          id: serverMenu

          property bool handleActiveFocus: false

          width: serverUrlField.width

          MenuItem {
            height: 48
            leftPadding: QfTheme.menuItemLeftPadding
            font: QfTheme.defaultFont
            text: userFriendlyUrl(cloudConnection.defaultUrl)

            onClicked: {
              if (currentServerUrl() !== cloudConnection.defaultUrl) {
                serverUrlField.text = cloudConnection.defaultUrl;
                applyUrlTimer.stop();
                applyUrlTimer.triggered();
              }
              if (serverMenu.handleActiveFocus) {
                usernameField.forceActiveFocus();
              }
            }
          }

          MenuSeparator {}

          Repeater {
            id: serverMenuHistory
            model: cloudConnection.urls.filter(item => item !== cloudConnection.defaultUrl)

            MenuItem {
              height: 48
              leftPadding: QfTheme.menuItemLeftPadding
              font: QfTheme.defaultFont
              text: userFriendlyUrl(modelData)

              onClicked: {
                if (currentServerUrl() !== modelData) {
                  serverUrlField.text = modelData;
                  applyUrlTimer.stop();
                  applyUrlTimer.triggered();
                }
                if (serverMenu.handleActiveFocus) {
                  usernameField.forceActiveFocus();
                }
              }
            }
          }

          MenuSeparator {
            visible: serverMenuHistory.count > 0
            height: serverMenuHistory.count === 0 ? 0 : undefined
          }

          MenuItem {
            enabled: serverMenuHistory.count > 0
            height: 48
            leftPadding: QfTheme.menuItemLeftPadding
            font: QfTheme.defaultFont
            text: qsTr("Clear history")

            onClicked: {
              cloudConnection.clearUrlHistory();
            }
          }
        }

        Timer {
          id: applyUrlTimer
          interval: 500
          repeat: false
          running: false

          onTriggered: {
            cloudConnection.url = currentServerUrl();
            cloudConnection.getServerInformation();
            loginFeedbackLabel.visible = false;
            loginFeedbackLabel.text = '';
            qfieldCloudStatus.refresh();
          }
        }

        Label {
          visible: !parent.activeFocus
          color: !parent.activeFocus ? usernameField.color : "transparent"
          anchors.fill: parent
          font: parent.font
          topPadding: parent.topPadding
          leftPadding: parent.leftPadding
          rightPadding: parent.rightPadding
          bottomPadding: parent.bottomPadding
          verticalAlignment: Text.AlignVCenter
          elide: Text.ElideRight
          text: userFriendlyUrl(serverUrlField.text)
        }
      }

      Text {
        id: serverInfoLabel
        visible: qfieldCloudLogin.isServerUrlVisible
        Layout.fillWidth: true
        Layout.bottomMargin: loginFeedbackLabel.visible ? 0 : 15
        text: {
          let parts = [];
          if (cloudConnection.url === cloudConnection.defaultUrl) {
            parts.push(qsTr("Default QFieldCloud server"));
          } else {
            parts.push(cloudConnection.serverInformation.whitelabel.siteTitle);
          }
          if (cloudConnection.status === QfCloudConnection.LoggedIn) {
            parts.push(userFriendlyUrl(cloudConnection.url));
          }
          return parts.join('\n');
        }
        horizontalAlignment: Text.AlignHCenter
        font: QfTheme.defaultFont
        color: QfTheme.secondaryTextColor
        wrapMode: Text.WordWrap
      }

      Text {
        id: loginFeedbackLabel
        objectName: "loginFeedbackLabel"
        Layout.fillWidth: true
        Layout.bottomMargin: 10
        visible: false
        horizontalAlignment: Text.AlignHCenter
        font: QfTheme.defaultFont
        color: QfTheme.errorColor
        wrapMode: Text.Wrap
        text: ""
      }

      QfTextField {
        id: usernameField
        objectName: "usernameField"
        Autofill.role: qfieldCloudLogin.defaultServerSelected ? Autofill.Username : Autofill.None
        inputMethodHints: Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase | Qt.ImhPreferLowercase
        Layout.fillWidth: true
        visible: (cloudConnection.status === QfCloudConnection.Disconnected || qfieldCloudLogin.autofillLoginPending) && qfieldCloudLogin.hasCredentialsAuthentication
        enabled: visible && cloudConnection.status === QfCloudConnection.Disconnected
        font: QfTheme.defaultFont
        horizontalAlignment: Text.AlignLeft
        placeholderText: qsTr("Username or email")

        onTextChanged: text = text.replace(/\s+/g, '')
        Keys.onReturnPressed: loginFormSumbitHandler()
      }

      QfTextField {
        id: passwordField
        objectName: "passwordField"
        Autofill.role: qfieldCloudLogin.defaultServerSelected ? Autofill.Password : Autofill.None
        echoMode: TextInput.Password
        inputMethodHints: Qt.ImhHiddenText | Qt.ImhNoPredictiveText | Qt.ImhSensitiveData | Qt.ImhNoAutoUppercase | Qt.ImhPreferLowercase
        Layout.fillWidth: true
        visible: (cloudConnection.status === QfCloudConnection.Disconnected || qfieldCloudLogin.autofillLoginPending) && qfieldCloudLogin.hasCredentialsAuthentication
        enabled: visible && cloudConnection.status === QfCloudConnection.Disconnected
        horizontalAlignment: Text.AlignLeft
        placeholderText: qsTr("Password")

        Keys.onReturnPressed: loginFormSumbitHandler()
      }

      Text {
        id: forgotPasswordLabel
        objectName: "forgotPasswordLabel"
        Layout.alignment: Qt.AlignRight
        Layout.bottomMargin: 10
        visible: passwordField.visible
        text: qsTr("Forgot your password?")
        font: QfTheme.tipFont
        color: QfTheme.cloudColor

        MouseArea {
          anchors.fill: parent

          onClicked: qfieldCloudLogin.isPasswordResetVisible = true
        }
      }

      QfCloudStatusBanner {
        cloudServiceStatus: qfieldCloudLogin.cloudServiceStatus
      }

      QfButton {
        id: signInButton
        objectName: "signInButton"
        Layout.fillWidth: true
        text: cloudConnection.status === QfCloudConnection.LoggedIn ? qsTr("Sign out") : cloudConnection.status === QfCloudConnection.Connecting ? qsTr("Signing in, please wait") : qsTr("Sign in")
        enabled: cloudConnection.status !== QfCloudConnection.Connecting
        visible: qfieldCloudLogin.hasCredentialsAuthentication || cloudConnection.status != QfCloudConnection.Disconnected
        bgcolor: QfTheme.cloudColor
        color: QfTheme.light
        progressColor: QfTheme.cloudColor
        showProgress: cloudConnection.status == QfCloudConnection.Connecting

        onClicked: loginFormSumbitHandler()
      }

      Label {
        Layout.fillWidth: true
        text: "- " + qsTr("or") + " -"
        font: QfTheme.tipFont
        color: QfTheme.secondaryTextColor
        horizontalAlignment: Qt.AlignHCenter
        visible: cloudConnection.status === QfCloudConnection.Disconnected && (qfieldCloudLogin.hasCredentialsAuthentication && availableProvidersRepeater.count >= 2)
      }

      Repeater {
        id: availableProvidersRepeater
        objectName: "availableProvidersRepeater"
        model: []

        QfButton {
          visible: modelData.id !== "credentials" && cloudConnection.status === QfCloudConnection.Disconnected
          Layout.fillWidth: true
          text: qsTr("Sign in using %1").arg(modelData.name)
          height: 48

          bgcolor: modelData.details.styles !== undefined ? QfTheme.darkTheme ? modelData.details.styles.dark.color_fill : modelData.details.styles.light.color_fill : QfTheme.mainColor
          borderColor: modelData.details.styles !== undefined ? QfTheme.darkTheme ? modelData.details.styles.dark.color_stroke : modelData.details.styles.light.color_stroke : QfTheme.mainColor
          color: modelData.details.styles !== undefined ? QfTheme.darkTheme ? modelData.details.styles.dark.color_text : modelData.details.styles.light.color_text : QfTheme.buttonColor
          icon.source: modelData.details.styles !== undefined ? QfTheme.darkTheme ? modelData.details.styles.dark.logo : modelData.details.styles.light.logo : ""
          icon.color: "transparent"

          onClicked: {
            loginFormSubmitProvider(modelData.id);
          }
        }
      }

      Text {
        id: cloudAccountSettingsLabel
        Layout.fillWidth: true
        Layout.topMargin: 16
        text: qsTr('Visit the %1settings page%2 to manage your account.').arg('<a href="' + cloudConnection.defaultUrl + '/settings/' + cloudConnection.username + '">').arg('</a>')
        horizontalAlignment: Text.AlignHCenter
        font: QfTheme.defaultFont
        color: QfTheme.mainTextColor
        textFormat: Text.RichText
        wrapMode: Text.WordWrap
        visible: Qt.platform.os !== "ios" && cloudConnection.status === QfCloudConnection.LoggedIn && cloudConnection.url === cloudConnection.defaultUrl

        onLinkActivated: link => {
          if (Qt.platform.os === "ios" || Qt.platform.os === "android") {
            browserPopup.url = link;
            browserPopup.fullscreen = true;
            browserPopup.open();
          } else {
            Qt.openUrlExternally(link);
          }
        }
      }

      QfButton {
        id: createAccountButton
        objectName: "createAccountButton"
        Layout.fillWidth: true
        text: qsTr("Create an account")
        visible: Qt.platform.os !== "ios" && cloudConnection.status === QfCloudConnection.Disconnected && cloudConnection.serverInformation.signupUrl !== ''
        bgcolor: "transparent"
        color: QfTheme.cloudColor
        borderColor: QfTheme.cloudColor

        onClicked: {
          if (cloudConnection.url.includes("qfield.cloud") && cloudConnection.serverInformation.signupMode === "form") {
            qfieldCloudLogin.isRegistrationVisible = true;
            return;
          }
          if (Qt.platform.os === "ios" || Qt.platform.os === "android") {
            browserPopup.url = cloudConnection.serverInformation.signupUrl;
            browserPopup.fullscreen = true;
            browserPopup.open();
          } else {
            Qt.openUrlExternally(cloudConnection.serverInformation.signupUrl);
          }
        }
      }

      Text {
        id: cloudIntroLabel
        visible: cloudConnection.status === QfCloudConnection.Disconnected
        Layout.fillWidth: true
        Layout.bottomMargin: loginFeedbackLabel.visible ? 0 : 15
        text: qsTr('The easiest way to collaborate and manage your projects across devices!') + (Qt.platform.os !== "ios" ? ' <a href="https://qfield.cloud/">' + qsTr('Learn more about QFieldCloud') + '</a>.' : '')
        horizontalAlignment: Text.AlignHCenter
        font: QfTheme.defaultFont
        color: QfTheme.secondaryTextColor
        textFormat: Text.RichText
        wrapMode: Text.WordWrap

        onLinkActivated: link => {
          Qt.openUrlExternally(link);
        }
      }

      Item {
        // spacer item
        Layout.fillWidth: true
        Layout.fillHeight: true
      }

      QfButton {
        Layout.fillWidth: true
        Layout.bottomMargin: 10
        visible: cloudConnection.status === QfCloudConnection.Disconnected && !qfieldCloudLogin.isServerUrlVisible
        color: QfTheme.secondaryTextColor
        bgcolor: "transparent"
        borderColor: "transparent"
        font: QfTheme.tipFont
        icon.source: QfTheme.getThemeVectorIcon('ic_swap_black_24dp')
        icon.color: QfTheme.secondaryTextColor
        text: qsTr("Use a different server")

        onClicked: {
          qfieldCloudLogin.isServerUrlVisible = true;
          serverUrlField.forceActiveFocus();
        }
      }
    }
  }

  Loader {
    id: registrationLoader
    width: qfieldCloudLogin.width
    height: item ? Math.max(item.implicitHeight, qfieldCloudLogin.availableHeight) : 0
    active: qfieldCloudLogin.isRegistrationVisible

    sourceComponent: Component {
      QfCloudRegister {
        onCancelled: qfieldCloudLogin.isRegistrationVisible = false
        onFinished: qfieldCloudLogin.isRegistrationVisible = false
      }
    }
  }

  Loader {
    id: passwordResetLoader
    width: qfieldCloudLogin.width
    height: item ? item.implicitHeight : 0
    active: qfieldCloudLogin.isPasswordResetVisible

    sourceComponent: Component {
      QfCloudPasswordReset {
        email: usernameField.text.indexOf('@') > -1 ? usernameField.text : ''

        onCancelled: qfieldCloudLogin.isPasswordResetVisible = false
      }
    }
  }

  Connections {
    target: cloudConnection

    function onLoginFailed(reason) {
      if (!qfieldCloudLogin.parent.visible) {
        return;
      }
      if (qfieldCloudLogin.autofillLoginPending) {
        qfieldCloudLogin.autofillService.cancel();
        qfieldCloudLogin.autofillLoginPending = false;
      }
      loginFeedbackLabel.visible = true;
      loginFeedbackLabel.text = reason;
    }

    function onStatusChanged() {
      switch (cloudConnection.status) {
      case QfCloudConnection.LoggedIn:
        if (qfieldCloudLogin.autofillLoginPending) {
          qfieldCloudLogin.autofillService.commit();
          qfieldCloudLogin.autofillLoginPending = false;
        }
        usernameField.text = cloudConnection.username;
        break;
      case QfCloudConnection.Connecting:
        loginFeedbackLabel.visible = false;
        loginFeedbackLabel.text = '';
        break;
      case QfCloudConnection.Disconnected:
        loginFeedbackLabel.visible = loginFeedbackLabel.text.length > 0;
        break;
      }
    }

    function onAvailableProvidersChanged() {
      let credentialAuthenticationAvailable = true;
      if (cloudConnection.availableProviders.length > 0) {
        credentialAuthenticationAvailable = false;
        for (const availableProvider of cloudConnection.availableProviders) {
          if (availableProvider.id === "credentials") {
            credentialAuthenticationAvailable = true;
            break;
          }
        }
      }
      qfieldCloudLogin.hasCredentialsAuthentication = credentialAuthenticationAvailable;
      availableProvidersRepeater.model = cloudConnection.availableProviders;
    }
  }

  onIsVisibleChanged: {
    if (isVisible) {
      if (serverUrlField.text !== cloudConnection.url) {
        serverUrlField.text = cloudConnection.url;
      }
      isServerUrlVisible = serverUrlField.text !== cloudConnection.defaultUrl;
      usernameField.text = cloudConnection.username;
      passwordField.text = cloudConnection.password;
    } else {
      if (cloudConnection.status !== QfCloudConnection.LoggedIn) {
        autofillService.cancel();
        autofillLoginPending = false;
      }
    }
  }

  onDefaultServerSelectedChanged: {
    if (isVisible && !defaultServerSelected)
      autofillService.cancel();
  }

  function goBack() {
    if (isRegistrationVisible) {
      registrationLoader.item.goBack();
    } else if (isPasswordResetVisible) {
      passwordResetLoader.item.goBack();
    }
  }

  function prefixUrlWithProtocol(url) {
    let cleanedUrl = url.trim();
    if (cleanedUrl.endsWith('/')) {
      cleanedUrl = cleanedUrl.slice(0, -1);
    }
    if (!cleanedUrl || cleanedUrl.startsWith('http://') || cleanedUrl.startsWith('https://'))
      return cleanedUrl;
    return 'https://' + cleanedUrl;
  }

  function loginFormSumbitHandler() {
    if (cloudConnection.status === QfCloudConnection.LoggedIn) {
      cloudConnection.logout();
    } else {
      qfieldCloudLogin.autofillLoginPending = qfieldCloudLogin.autofillService.available && qfieldCloudLogin.defaultServerSelected && usernameField.text !== "" && passwordField.text !== "";
      cloudConnection.username = usernameField.text;
      cloudConnection.provider = "";
      cloudConnection.url = currentServerUrl();
      cloudConnection.login(passwordField.text);
    }
  }

  function loginFormSubmitProvider(provider) {
    cloudConnection.provider = provider;
    cloudConnection.url = currentServerUrl();
    cloudConnection.login();
  }

  function currentServerUrl() {
    const cleanedText = serverUrlField.text.replace(/\s+/g, '');
    return cleanedText !== '' && prefixUrlWithProtocol(cleanedText) !== cloudConnection.defaultUrl ? prefixUrlWithProtocol(cleanedText) : cloudConnection.defaultUrl;
  }

  function userFriendlyUrl(rawUrl) {
    return rawUrl.replace(/^https?:\/\//i, '') + (rawUrl === cloudConnection.defaultUrl ? ' (' + qsTr("default") + ')' : '');
  }
}
