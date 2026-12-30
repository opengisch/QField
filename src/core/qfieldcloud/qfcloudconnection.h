/***************************************************************************
    qfcloudconnection.cpp
    ---------------------
    begin                : January 2020
    copyright            : (C) 2020 by Matthias Kuhn
    email                : matthias at opengis dot ch
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef QFCLOUDCONNECTION_H
#define QFCLOUDCONNECTION_H

#include "qfcloudutils.h"
#include "qfnetworkmanager.h"
#include "qfnetworkreply.h"

#include <QJsonDocument>
#include <QNetworkInformation>
#include <QObject>
#include <QSet>
#include <QVariantMap>

#include <functional>

class QNetworkRequest;


/**
 * \ingroup core
 */
class QfAuthenticationProvider
{
    Q_GADGET

    Q_PROPERTY( QString id READ id );
    Q_PROPERTY( QString name READ name );
    Q_PROPERTY( QVariantMap details READ details );

  public:
    explicit QfAuthenticationProvider( const QString &id = QString(), const QString &name = QString(), const QVariantMap &details = QVariantMap() )
      : mId( id )
      , mName( name )
      , mDetails( details )
    {
    }

    QString id() const { return mId; }
    QString name() const { return mName; }
    QVariantMap details() const { return mDetails; }

  private:
    QString mId;
    QString mName;
    QVariantMap mDetails;
};

Q_DECLARE_METATYPE( QfAuthenticationProvider )


class QfCloudError
{
    Q_GADGET

    Q_PROPERTY( bool hasError READ hasError )
    Q_PROPERTY( QString message READ message )
    Q_PROPERTY( QString rawMessage READ rawMessage )
    Q_PROPERTY( QString category READ category )
    Q_PROPERTY( QString documentationLink READ documentationLink )
    Q_PROPERTY( int httpCode READ httpCode )
    Q_PROPERTY( ErrorCode qfcCode READ qfcCode )
    Q_PROPERTY( QNetworkReply::NetworkError networkError READ networkError )

  public:
    enum class ErrorCode
    {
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
      RestrictedProjectModification,
    };
    Q_ENUM( ErrorCode )

    QfCloudError() {};
    QfCloudError( const QString &errorMessage );
    QfCloudError( QNetworkReply *reply );

    bool hasError() const;
    QString category() const { return mCategory; }
    QString message() const { return mMessage; }
    QString rawMessage() const { return mRawMessage; }

    int httpCode() const { return mHttpCode; }
    ErrorCode qfcCode() const { return mQfcCode; }
    QNetworkReply::NetworkError networkError() const { return mNetworkError; }
    QString documentationLink() const;

    static ErrorCode stringToQfcCode( const QString &string );

    bool operator==( const QfCloudError &other ) const
    {
      return mNetworkError == other.mNetworkError && mHttpCode == other.mHttpCode && mRawMessage == other.mRawMessage;
    }

    bool operator!=( const QfCloudError &other ) const
    {
      return !operator==( other );
    }

  private:
    //! Contains a map of error codes and translated messages.
    static QMap<QfCloudError::ErrorCode, QString> sErrors;

    QString mCategory;
    QString mMessage;
    QString mRawMessage;

    int mHttpCode = 0;
    ErrorCode mQfcCode = ErrorCode::NoError;
    QNetworkReply::NetworkError mNetworkError = QNetworkReply::NetworkError::NoError;

    QString mPayload;
};

Q_DECLARE_METATYPE( QfCloudError )

/**
 * \ingroup core
 */
class QfCloudConnection : public QObject
{
    Q_OBJECT

    Q_PROPERTY( QString provider READ provider WRITE setProvider NOTIFY providerChanged )
    Q_PROPERTY( QString username READ username WRITE setUsername NOTIFY usernameChanged )
    Q_PROPERTY( QString password READ password WRITE setPassword NOTIFY passwordChanged )
    Q_PROPERTY( QString avatarUrl READ avatarUrl NOTIFY avatarUrlChanged )
    Q_PROPERTY( QString url READ url WRITE setUrl NOTIFY urlChanged )
    Q_PROPERTY( QString defaultUrl READ defaultUrl CONSTANT )
    Q_PROPERTY( QStringList urls READ urls NOTIFY urlsChanged )

    Q_PROPERTY( ConnectionStatus status READ status NOTIFY statusChanged )
    Q_PROPERTY( ConnectionState state READ state NOTIFY stateChanged )
    Q_PROPERTY( bool hasToken READ hasToken NOTIFY tokenChanged )
    Q_PROPERTY( bool hasProviderConfiguration READ hasProviderConfiguration NOTIFY providerConfigurationChanged )

    Q_PROPERTY( QList<QfAuthenticationProvider> availableProviders READ availableProviders NOTIFY availableProvidersChanged )
    Q_PROPERTY( bool isFetchingAvailableProviders READ isFetchingAvailableProviders NOTIFY isFetchingAvailableProvidersChanged )

    Q_PROPERTY( QfCloudUserInformation userInformation READ userInformation NOTIFY userInformationChanged )
    Q_PROPERTY( QfCloudServerInformation serverInformation READ serverInformation NOTIFY serverInformationChanged )

    Q_PROPERTY( bool isReachable READ isReachable NOTIFY isReachableChanged )

  public:
    enum class ConnectionStatus
    {
      Disconnected,
      Connecting,
      LoggedIn
    };
    Q_ENUM( ConnectionStatus )

    enum class ConnectionState
    {
      Idle,
      Busy
    };
    Q_ENUM( ConnectionState )

    QfCloudConnection();
    ~QfCloudConnection();

    //! Returns an error object.
    static QfCloudError error( QNetworkReply *reply );

    /**
     * Returns the currently set server connection URL.
     */
    QString url() const;

    /**
     * Sets the current server connection URL and saves it into QSettings.
     */
    void setUrl( const QString &url );

    /**
     * Default server connection URL, pointing to the production server.
     */
    static QString defaultUrl();

    /**
     * Returns the history of URLs successfully logged into.
     */
    QStringList urls() const;

    /**
     * Clears the history of URLs successfully logged into.
     */
    Q_INVOKABLE void clearUrlHistory();

    QString provider() const;
    void setProvider( const QString &provider );

    QString username() const;
    void setUsername( const QString &username );

    QString password() const;
    void setPassword( const QString &password );

    QString token() const;

    QString avatarUrl() const;

    QfCloudUserInformation userInformation() const;

    Q_INVOKABLE void login( const QString &password = QString() );
    Q_INVOKABLE void logout();

    Q_INVOKABLE void getUserOrganizations( const QString &user, bool showCreationOnly = false );
    Q_INVOKABLE void getSubscriptionInformation( const QString &user );

    Q_INVOKABLE void getServerInformation();

    //! Fetches a new captcha challenge for the signup form, emits signupCaptchaFinished once ready.
    Q_INVOKABLE void getSignupCaptcha();

    /**
     * Creates an account through the server signup form, then logs in with it.
     * Emits registrationFinished, with the validation messages keyed by field name when the server turned the account down.
     */
    Q_INVOKABLE void registerAccount( const QString &email, const QString &username, const QString &password, bool hasAcceptedTermsOfService, bool hasNewsletterSubscription, const QString &referralCode, const QString &captchaKey, const QString &captchaAnswer );

    /**
     * Asks the server to email a password reset link to \a email.
     * Emits passwordRequestFinished once the server answered.
     */
    Q_INVOKABLE void requestPasswordReset( const QString &email );

    /**
     * Returns the validation messages of a signup form page rendered by QFieldCloud, keyed by field name.
     * Both captcha inputs are reported under "captcha", several messages for one field are joined by a new line.
     */
    static QVariantMap signupFormErrors( const QString &html );

    QList<QfAuthenticationProvider> availableProviders() const;
    bool isFetchingAvailableProviders() const;

    QfCloudServerInformation serverInformation() const { return mServerInformation; }

    ConnectionStatus status() const;
    ConnectionState state() const;

    bool hasToken() { return !mToken.isEmpty(); }
    bool hasProviderConfiguration() { return !mProviderConfigId.isEmpty(); }

    /**
     * Sends a post request with the given \a parameters to the given \a endpoint.
     *
     * If this connection is not logged in, will return nullptr.
     * The returned reply needs to be deleted by the caller.
     */
    QfNetworkReply *post( const QString &endpoint, const QVariantMap &params = QVariantMap(), const QStringList &fileNames = QStringList() );

    /**
     * Sends a post \a request with the given \a parameters to the given \a endpoint.
     *
     * If this connection is not logged in, will return nullptr.
     * The returned reply needs to be deleted by the caller.
     */
    QfNetworkReply *post( QNetworkRequest &request, const QString &endpoint, const QVariantMap &params = QVariantMap(), const QStringList &fileNames = QStringList() );

    /**
     * Sends a get request to the given \a endpoint. Query can be passed via \a params, empty by default.
     *
     * If this connection is not logged in, will return nullptr.
     * The returned reply needs to be deleted by the caller.
     */
    QfNetworkReply *get( const QString &endpoint, const QVariantMap &params = QVariantMap() );

    /**
     * Sends a get \a request to a given \a endpoint. Additional query can be passed via \a params, empty by default.
     *
     * If this connection is not logged in, will return nullptr.
     * The returned reply needs to be deleted by the caller.
     */
    QfNetworkReply *get( QNetworkRequest &request, const QString &endpoint, const QVariantMap &params = QVariantMap() );
    QfNetworkReply *get( QNetworkRequest &request, const QUrl &url, const QVariantMap &params = QVariantMap() );

    /**
     * Sets authentication details on a \a request.
     */
    void setAuthenticationDetails( QNetworkRequest &request );

    /**
     * Uploads any pending attachments linked to the logged in user account.
     * \returns the number of attachments to be uploaded.
     */
    qsizetype uploadPendingAttachments();

    /**
     * Queues a project push request when the network is not reachable.
     *
     * The push will be automatically triggered once the connection is back online
     * and the user is logged in.
     */
    void queueProjectPush( const QString &projectId );

    /**
     * Returns whether the network is currently reachable.
     *
     * If reachability information is not available, this returns true to keep
     * the existing behavior unchanged.
     */
    bool isReachable() const;

  signals:
    void providerChanged();
    void usernameChanged();
    void passwordChanged();
    void avatarUrlChanged();
    void urlChanged();
    void urlsChanged();
    void statusChanged();
    void stateChanged();
    void tokenChanged();
    void providerConfigurationChanged();
    void userInformationChanged();
    void pendingAttachmentsUploadFinished( const QString &error = QString() );
    void pendingAttachmentsUploadStatus( const QString &fileName, double fileProgress, qsizetype uploadPending );
    void pendingAttachmentsAdded();
    void error();

    void loginFailed( const QString &reason );

    void availableProvidersChanged();
    void isFetchingAvailableProvidersChanged();
    void serverInformationChanged();

    void isReachableChanged();
    void queuedProjectPushRequested( const QString &projectId );

    void userOrganizationsReceived( const QStringList &organizations );
    void subscriptionInformationReceived( const QfCloudSubscriptionInformation &subscriptionInformation );

    void signupCaptchaFinished( const QString &key, const QString &imageUrl, const QString &error = QString() );
    void registrationFinished( const QVariantMap &errors = QVariantMap() );
    void passwordRequestFinished( const QString &error = QString() );

  private:
    void setStatus( ConnectionStatus status );
    void setState( ConnectionState state );
    void setToken( const QByteArray &token );
    void invalidateToken();
    void processPendingAttachments();
    void fetchLegacyAuthenticationProviders();

    //! Asks the server for a captcha challenge, assuming the CSRF cookie is already in the jar.
    void requestSignupCaptcha();

    //! Fetches the form at \a formPath when no CSRF cookie is around yet, then runs \a continuation with an empty error on success.
    void ensureCsrfToken( const QString &formPath, const std::function<void( const QString &error )> &continuation );

    //! Returns \a fields encoded as an HTML form submission body.
    static QByteArray encodeFormBody( const QList<QPair<QString, QString>> &fields );

    //! Submits \a body to the form at \a path the way a browser would, without following the redirect it answers with.
    QfNetworkReply *postForm( const QString &path, const QByteArray &body );

    //! Returns the CSRF token the server handed out for this connection, empty when there is none.
    QByteArray csrfToken() const;

    //! Returns the message to show for \a reply, spelling out a rate limit instead of the page the server answers with.
    static QString formErrorString( QNetworkReply *reply );

    void saveCookies();
    void restoreCookies();

    QString mUrl;

    QString mUsername;
    QString mPassword;
    QByteArray mToken;
    QString mTokenConfigId;

    QMap<QString, QfAuthenticationProvider> mAvailableProviders;
    bool mIsFetchingAvailableProviders = false;
    QString mProvider;
    QString mProviderConfigId;

    QfCloudServerInformation mServerInformation;

    QString mAvatarUrl;
    QfCloudUserInformation mUserInformation;
    ConnectionStatus mStatus = ConnectionStatus::Disconnected;
    ConnectionState mState = ConnectionState::Idle;

    int mPendingRequests = 0;

    qsizetype mUploadPendingCount = 0;
    qsizetype mUploadDoneCount = 0;
    qsizetype mUploadFailingCount = 0;

    void setClientHeaders( QNetworkRequest &request );

    QSet<QString> mQueuedProjectPushes;
    bool mIsFlushingQueuedProjectPushes = false;

    const QNetworkInformation *mNetworkInformation = nullptr;
    void tryFlushQueuedProjectPushes();
};

#endif // QFCLOUDCONNECTION_H
