import QtQuick
import QtTest
import QtQuickAutofill
import org.qfield.core
import org.qfield.app
import org.qfield.gui

TestCase {
  name: "QFieldCloudAutofill"
  when: windowShown

  Window {
    id: testWindow
    width: 400
    height: 600
    visible: true
  }

  Component {
    id: loginFixture

    Item {
      width: 400
      height: 600

      property alias connection: cloudConnection
      property alias login: login
      property alias service: fakeAutofillService

      QtObject {
        id: cloudConnection

        property int status: QfCloudConnection.Disconnected
        property string defaultUrl: "https://app.qfield.cloud"
        property string url: defaultUrl
        property var urls: [defaultUrl]
        property string username: ""
        property string password: ""
        property string provider: ""
        property var availableProviders: []
        property var serverInformation: ({
            whitelabel: {
              logoMain: "",
              siteTitle: ""
            },
            signupUrl: "",
            signupMode: ""
          })

        signal loginFailed(string reason)

        function login(password) {
          if (password === "") {
            loginFailed("Password missing");
            return;
          }
          status = QfCloudConnection.Connecting;
        }

        function logout() {
          status = QfCloudConnection.Disconnected;
        }

        function getServerInformation() {
        }
      }

      QtObject {
        id: qfieldCloudStatus
        function refresh() {
        }
      }

      QtObject {
        id: fakeAutofillService
        property bool available: true
        property int commits: 0
        property int cancellations: 0
        function commit() {
          commits++;
        }
        function cancel() {
          cancellations++;
        }
      }

      QfCloudLogin {
        id: login
        width: parent.width
        isVisible: true
        autofillService: fakeAutofillService
      }
    }
  }

  Component {
    id: layerLoginFixture

    QfLayerLoginDialog {}
  }

  SignalSpy {
    id: layerLoginSpy
    signalName: "enter"
  }

  function fixture() {
    return createTemporaryObject(loginFixture, testWindow.contentItem);
  }

  function test_credentialsCommittedOnlyAfterSuccess() {
    const f = fixture();
    const username = findChild(f.login, "usernameField");
    const password = findChild(f.login, "passwordField");
    username.text = "user";
    password.text = "password";

    f.login.loginFormSumbitHandler();
    compare(f.connection.status, QfCloudConnection.Connecting);
    verify(username.visible);
    verify(password.visible);
    compare(username.enabled, false);
    compare(password.enabled, false);
    compare(f.service.commits, 0);

    f.connection.status = QfCloudConnection.LoggedIn;
    compare(f.service.commits, 1);
    compare(f.service.cancellations, 0);
    compare(f.login.autofillLoginPending, false);
    compare(password.visible, false);
  }

  function test_failedLoginCancelsSession() {
    const f = fixture();
    findChild(f.login, "usernameField").text = "user";
    findChild(f.login, "passwordField").text = "incorrect";
    f.login.loginFormSumbitHandler();
    f.connection.loginFailed("Wrong password");
    f.connection.status = QfCloudConnection.Disconnected;

    compare(f.service.commits, 0);
    compare(f.service.cancellations, 1);
    compare(f.login.autofillLoginPending, false);
  }

  function test_customServerDoesNotExposeCredentials() {
    const f = fixture();
    const username = findChild(f.login, "usernameField");
    const password = findChild(f.login, "passwordField");
    const server = findChild(f.login, "serverUrlComboBox");

    compare(username.Autofill.role, Autofill.Username);
    compare(password.Autofill.role, Autofill.Password);
    server.contentItem.text = "https://example.test";
    compare(username.Autofill.role, Autofill.None);
    compare(password.Autofill.role, Autofill.None);
    compare(f.service.cancellations, 1);

    password.text = "password";
    f.login.loginFormSumbitHandler();
    f.connection.status = QfCloudConnection.LoggedIn;
    compare(f.service.commits, 0);
  }

  function test_abandonedLoginCancelsSession() {
    const f = fixture();
    findChild(f.login, "usernameField").text = "user";
    findChild(f.login, "passwordField").text = "password";
    f.login.loginFormSumbitHandler();
    f.login.isVisible = false;

    compare(f.service.cancellations, 1);
    compare(f.login.autofillLoginPending, false);
    f.connection.status = QfCloudConnection.LoggedIn;
    compare(f.service.commits, 0);
  }

  function test_providerLoginDoesNotSaveCredentials() {
    const f = fixture();
    f.login.loginFormSubmitProvider("sso");
    f.connection.status = QfCloudConnection.LoggedIn;
    compare(f.service.commits, 0);
  }

  function test_unavailableAutofillKeepsExistingVisibility() {
    const f = fixture();
    f.service.available = false;
    findChild(f.login, "usernameField").text = "user";
    const password = findChild(f.login, "passwordField");
    password.text = "password";
    f.login.loginFormSumbitHandler();
    compare(password.visible, false);
    f.connection.status = QfCloudConnection.LoggedIn;
    compare(f.service.commits, 0);
  }

  function test_emptyUsernameDoesNotSaveTokenLogin() {
    const f = fixture();
    findChild(f.login, "passwordField").text = "password";
    f.login.loginFormSumbitHandler();
    f.connection.status = QfCloudConnection.LoggedIn;
    compare(f.service.commits, 0);
  }

  function test_loginWithPlatformAutofillService() {
    const f = fixture();
    f.login.autofillService = AutofillService;
    findChild(f.login, "usernameField").text = "user";
    findChild(f.login, "passwordField").text = "password";
    f.login.loginFormSumbitHandler();
    compare(f.connection.status, QfCloudConnection.Connecting);
    f.connection.status = QfCloudConnection.LoggedIn;
  }

  function test_layerLoginAutofillAndSubmit() {
    const dialog = createTemporaryObject(layerLoginFixture, testWindow.contentItem);
    verify(dialog);
    layerLoginSpy.target = dialog;
    layerLoginSpy.clear();
    const username = findChild(dialog, "usernameField");
    const password = findChild(dialog, "passwordField");
    compare(username.Autofill.role, Autofill.Username);
    compare(password.Autofill.role, Autofill.Password);
    username.text = "user";
    password.text = "password";
    dialog._processAuth();
    compare(layerLoginSpy.count, 1);
    compare(layerLoginSpy.signalArguments[0][0], "user");
    compare(layerLoginSpy.signalArguments[0][1], "password");
    compare(username.text, "");
    compare(password.text, "");
  }
}
