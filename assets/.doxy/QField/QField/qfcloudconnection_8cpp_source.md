

# File qfcloudconnection.cpp

[**File List**](files.md) **>** [**core**](dir_aebb8dcc11953d78e620bbef0b9e2183.md) **>** [**qfieldcloud**](dir_d27ac98b23548f5810403c734ce9817b.md) **>** [**qfcloudconnection.cpp**](qfcloudconnection_8cpp.md)

[Go to the documentation of this file](qfcloudconnection_8cpp.md)


```C++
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

#include "qfcloudconnection.h"
#include "qfcloudutils.h"

#include <QDirIterator>
#include <QFile>
#include <QHttpMultiPart>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QNetworkCookie>
#include <QNetworkCookieJar>
#include <QRegularExpression>
#include <QSettings>
#include <QTextDocumentFragment>
#include <QTimer>
#include <QUrlQuery>
#include <qgsapplication.h>
#include <qgsauthmanager.h>
#include <qgsmessagelog.h>
#include <qgsnetworkaccessmanager.h>
#include <qgssettings.h>


QfCloudConnection::QfCloudConnection()
  : mUrl( QSettings().value( QStringLiteral( "/QFieldCloud/url" ), defaultUrl() ).toString() )
  , mUsername( QSettings().value( QStringLiteral( "/QFieldCloud/username" ) ).toString() )
  , mTokenConfigId( QSettings().value( QStringLiteral( "/QFieldCloud/tokenConfigId" ) ).toString() )
  , mProvider( QSettings().value( QStringLiteral( "/QFieldCloud/provider" ) ).toString() )
  , mProviderConfigId( QSettings().value( QStringLiteral( "/QFieldCloud/providerConfigId" ) ).toString() )
  , mServerInformation( QSettings().value( QStringLiteral( "/QFieldCloud/serverInformation" ) ).toMap() )
{
  if ( mUrl == defaultUrl() && mServerInformation.signupUrl.isEmpty() )
  {
    mServerInformation.signupUrl = QStringLiteral( "https://app.qfield.cloud/accounts/signup/" );
  }

  if ( !QgsApplication::authManager()->availableAuthMethodConfigs().contains( mProviderConfigId ) )
  {
    mProviderConfigId.clear();
    QSettings().remove( "/QFieldCloud/providerConfigId" );
  }

  if ( QgsApplication::authManager()->availableAuthMethodConfigs().contains( mTokenConfigId ) )
  {
    QgsAuthMethodConfig config;
    QgsApplication::authManager()->loadAuthenticationConfig( mTokenConfigId, config, true );
    mToken = config.config( "qfieldcloud-token" ).toLatin1();
  }
  else
  {
    mTokenConfigId.clear();
    QSettings().remove( "/QFieldCloud/tokenConfigId" );
  }

  QNetworkInformation::loadBackendByFeatures( QNetworkInformation::Feature::Reachability );
  mNetworkInformation = QNetworkInformation::instance();

  if ( mNetworkInformation )
  {
    connect( mNetworkInformation, &QNetworkInformation::reachabilityChanged, this,
             [this]( QNetworkInformation::Reachability ) {
               emit isReachableChanged();
               tryFlushQueuedProjectPushes();
             } );
  }

  restoreCookies();
}

QfCloudConnection::~QfCloudConnection()
{
  saveCookies();
}

void QfCloudConnection::queueProjectPush( const QString &projectId )
{
  if ( projectId.isEmpty() )
  {
    return;
  }

  mQueuedProjectPushes.insert( projectId );
  tryFlushQueuedProjectPushes();
}

void QfCloudConnection::tryFlushQueuedProjectPushes()
{
  if ( mIsFlushingQueuedProjectPushes )
  {
    return;
  }

  if ( mQueuedProjectPushes.isEmpty() )
  {
    return;
  }

  if ( status() != ConnectionStatus::LoggedIn )
  {
    return;
  }

  if ( !isReachable() )
  {
    return;
  }

  mIsFlushingQueuedProjectPushes = true;

  const QSet<QString> queued = mQueuedProjectPushes;
  mQueuedProjectPushes.clear();

  for ( const QString &id : queued )
  {
    emit queuedProjectPushRequested( id );
  }

  mIsFlushingQueuedProjectPushes = false;
}

bool QfCloudConnection::isReachable() const
{
  if ( !mNetworkInformation || !mNetworkInformation->supports( QNetworkInformation::Feature::Reachability ) )
  {
    // No backend or no reachability support, dont change behaviour
    return true;
  }

  switch ( mNetworkInformation->reachability() )
  {
    case QNetworkInformation::Reachability::Online:
    case QNetworkInformation::Reachability::Unknown:
      return true;

    case QNetworkInformation::Reachability::Local:
    case QNetworkInformation::Reachability::Site:
      return mUrl != defaultUrl();

    case QNetworkInformation::Reachability::Disconnected:
      return false;
  }

  return true;
}

QfCloudError QfCloudConnection::error( QNetworkReply *reply )
{
  return QfCloudError( reply );
}

QString QfCloudConnection::url() const
{
  return mUrl;
}

void QfCloudConnection::setUrl( const QString &url )
{
  if ( url == mUrl )
  {
    return;
  }

  if ( mStatus != ConnectionStatus::Disconnected )
  {
    // Disconnect from the previously used endpoint
    logout();
  }

  mUrl = url;
  QSettings().setValue( QStringLiteral( "/QFieldCloud/url" ), url );

  if ( mServerInformation != QfCloudServerInformation() )
  {
    mServerInformation = QfCloudServerInformation();
    QSettings().remove( QStringLiteral( "/QFieldCloud/serverInformation" ) );
    emit serverInformationChanged();
  }

  emit urlChanged();
  emit isReachableChanged();
}

QString QfCloudConnection::defaultUrl()
{
  return QStringLiteral( "https://app.qfield.cloud" );
}

QStringList QfCloudConnection::urls() const
{
  QStringList savedUrls = QSettings().value( QStringLiteral( "/QFieldCloud/urls" ) ).toStringList();
  if ( !savedUrls.contains( defaultUrl() ) )
  {
    savedUrls.prepend( defaultUrl() );
  }
  if ( !savedUrls.contains( mUrl ) )
  {
    savedUrls << mUrl;
  }
  return savedUrls;
}

void QfCloudConnection::clearUrlHistory()
{
  QSettings().setValue( QStringLiteral( "/QFieldCloud/urls" ), QStringList() );
  emit urlsChanged();
}

QString QfCloudConnection::avatarUrl() const
{
  return mAvatarUrl;
}

QString QfCloudConnection::provider() const
{
  return mProvider;
}

void QfCloudConnection::setProvider( const QString &provider )
{
  if ( mProvider == provider )
  {
    return;
  }

  mProvider = provider;
  QSettings().setValue( QStringLiteral( "/QFieldCloud/provider" ), provider );

  emit providerChanged();
}

QString QfCloudConnection::username() const
{
  return mUsername;
}

void QfCloudConnection::setUsername( const QString &username )
{
  if ( mUsername == username )
  {
    return;
  }

  mQueuedProjectPushes.clear();
  mUsername = username;

  if ( mStatus != ConnectionStatus::Disconnected )
  {
    // Disconnect from the previously used username
    logout();
  }

  emit usernameChanged();
}

QString QfCloudConnection::password() const
{
  return mPassword;
}

void QfCloudConnection::setPassword( const QString &password )
{
  if ( password == mPassword )
  {
    return;
  }

  mPassword = password;
  emit passwordChanged();
}

QString QfCloudConnection::token() const
{
  return mToken;
}

QfCloudUserInformation QfCloudConnection::userInformation() const
{
  return mUserInformation;
}

bool QfCloudConnection::isFetchingAvailableProviders() const
{
  return mIsFetchingAvailableProviders;
}

QList<QfAuthenticationProvider> QfCloudConnection::availableProviders() const
{
  return mAvailableProviders.values();
}

void QfCloudConnection::getServerInformation()
{
  if ( !mAvailableProviders.isEmpty() )
  {
    mAvailableProviders.clear();
    emit availableProvidersChanged();
  }

  mIsFetchingAvailableProviders = true;
  emit isFetchingAvailableProvidersChanged();

  QNetworkRequest request;
  request.setHeader( QNetworkRequest::ContentTypeHeader, "application/json" );
  request.setAttribute( QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::RedirectPolicy::NoLessSafeRedirectPolicy );
  QfNetworkReply *reply = get( request, "/api/v1/server/info/" );

  connect( reply, &QfNetworkReply::finished, this, [this, reply]() {
    QNetworkReply *rawReply = reply->currentRawReply();

    Q_ASSERT( reply->isFinished() );
    Q_ASSERT( rawReply );

    reply->deleteLater();
    rawReply->deleteLater();

    const int httpCode = rawReply->attribute( QNetworkRequest::HttpStatusCodeAttribute ).toInt();

    if ( rawReply->error() != QNetworkReply::NoError )
    {
      if ( httpCode == 404 )
      {
        fetchLegacyAuthenticationProviders();
        return;
      }

      mIsFetchingAvailableProviders = false;
      emit isFetchingAvailableProvidersChanged();
      return;
    }

    const QVariantMap payload = QJsonDocument::fromJson( rawReply->readAll() ).toVariant().toMap();

    const QfCloudServerInformation serverInformation( payload );
    if ( serverInformation != mServerInformation )
    {
      mServerInformation = serverInformation;
      QSettings().setValue( QStringLiteral( "/QFieldCloud/serverInformation" ), mServerInformation.toVariantMap() );
      emit serverInformationChanged();
    }

    const QVariantList providers = payload.value( QStringLiteral( "auth_providers" ) ).toList();
    for ( const QVariant &provider : providers )
    {
      const QVariantMap providerDetails = provider.toMap();
      const QString providerId = providerDetails.value( QStringLiteral( "id" ) ).toString();
      mAvailableProviders[providerId] = QfAuthenticationProvider( providerId, providerDetails.value( QStringLiteral( "name" ) ).toString(), providerDetails );
    }

    mIsFetchingAvailableProviders = false;
    emit isFetchingAvailableProvidersChanged();
    emit availableProvidersChanged();
  } );
}

void QfCloudConnection::fetchLegacyAuthenticationProviders()
{
  QNetworkRequest request;
  request.setHeader( QNetworkRequest::ContentTypeHeader, "application/json" );
  request.setAttribute( QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::RedirectPolicy::NoLessSafeRedirectPolicy );
  QfNetworkReply *reply = get( request, "/api/v1/auth/providers/" );

  connect( reply, &QfNetworkReply::finished, this, [this, reply]() {
    QNetworkReply *rawReply = reply->currentRawReply();

    Q_ASSERT( reply->isFinished() );
    Q_ASSERT( rawReply );

    reply->deleteLater();
    rawReply->deleteLater();

    mIsFetchingAvailableProviders = false;
    emit isFetchingAvailableProvidersChanged();

    if ( rawReply->error() != QNetworkReply::NoError )
    {
      return;
    }

    const QVariantList providers = QJsonDocument::fromJson( rawReply->readAll() ).toVariant().toList();
    for ( const QVariant &provider : providers )
    {
      const QVariantMap providerDetails = provider.toMap();
      const QString providerId = providerDetails.value( QStringLiteral( "id" ) ).toString();
      mAvailableProviders[providerId] = QfAuthenticationProvider( providerId, providerDetails.value( QStringLiteral( "name" ) ).toString(), providerDetails );
    }
    emit availableProvidersChanged();
  } );
}

void QfCloudConnection::getSignupCaptcha()
{
  ensureCsrfToken( QStringLiteral( "/accounts/signup/" ), [this]( const QString &error ) {
    if ( !error.isEmpty() )
    {
      emit signupCaptchaFinished( QString(), QString(), error );
      return;
    }

    requestSignupCaptcha();
  } );
}

void QfCloudConnection::ensureCsrfToken( const QString &formPath, const std::function<void( const QString &error )> &continuation )
{
  if ( !csrfToken().isEmpty() )
  {
    continuation( QString() );
    return;
  }

  // Loading the form is what makes the server hand out the CSRF cookie
  QNetworkRequest request;
  request.setAttribute( QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy );
  QfNetworkReply *reply = get( request, formPath );

  connect( reply, &QfNetworkReply::finished, this, [reply, continuation]() {
    QNetworkReply *rawReply = reply->currentRawReply();

    Q_ASSERT( reply->isFinished() );
    Q_ASSERT( rawReply );

    reply->deleteLater();
    rawReply->deleteLater();

    continuation( rawReply->error() != QNetworkReply::NoError ? formErrorString( rawReply ) : QString() );
  } );
}

QByteArray QfCloudConnection::encodeFormBody( const QList<QPair<QString, QString>> &fields )
{
  QByteArray body;
  for ( const QPair<QString, QString> &field : fields )
  {
    if ( !body.isEmpty() )
    {
      body.append( '&' );
    }

    body.append( QUrl::toPercentEncoding( field.first ) ).append( '=' ).append( QUrl::toPercentEncoding( field.second ) );
  }

  return body;
}

QString QfCloudConnection::formErrorString( QNetworkReply *reply )
{
  if ( reply->attribute( QNetworkRequest::HttpStatusCodeAttribute ).toInt() == 429 )
  {
    return tr( "Too many attempts, please wait a minute before trying again." );
  }

  return error( reply ).message();
}

QfNetworkReply *QfCloudConnection::postForm( const QString &path, const QByteArray &body )
{
  QNetworkRequest request( QUrl( mUrl + path ) );
  request.setHeader( QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded" );
  request.setRawHeader( "X-CSRFToken", csrfToken() );
  request.setRawHeader( "Referer", request.url().toEncoded() );
  // A redirect means accepted, a re-rendered form means rejected
  request.setAttribute( QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy );
  setClientHeaders( request );

  return QfNetworkManager::post( request, body );
}

void QfCloudConnection::requestSignupCaptcha()
{
  QNetworkRequest request;
  request.setRawHeader( "X-Requested-With", "XMLHttpRequest" );
  QfNetworkReply *reply = get( request, QStringLiteral( "/captcha/refresh/" ) );

  connect( reply, &QfNetworkReply::finished, this, [this, reply]() {
    QNetworkReply *rawReply = reply->currentRawReply();

    Q_ASSERT( reply->isFinished() );
    Q_ASSERT( rawReply );

    reply->deleteLater();
    rawReply->deleteLater();

    if ( rawReply->error() != QNetworkReply::NoError )
    {
      emit signupCaptchaFinished( QString(), QString(), formErrorString( rawReply ) );
      return;
    }

    const QJsonObject payload = QJsonDocument::fromJson( rawReply->readAll() ).object();
    const QString key = payload.value( QStringLiteral( "key" ) ).toString();
    const QString imageUrl = payload.value( QStringLiteral( "image_url" ) ).toString();

    if ( key.isEmpty() || imageUrl.isEmpty() )
    {
      emit signupCaptchaFinished( QString(), QString(), tr( "Captcha temporary unavailable, please retry later" ) );
      return;
    }

    emit signupCaptchaFinished( key, mUrl + imageUrl );
  } );
}

QVariantMap QfCloudConnection::signupFormErrors( const QString &html )
{
  // An invalid field sits in its own group, which may nest plain ones (e.g. the captcha)
  const QRegularExpression invalidGroupExpression( QStringLiteral( "<div class=\"form-group is-invalid[^\"]*\">" ) );
  const QRegularExpression fieldNameExpression( QStringLiteral( "name=\"([a-z0-9_]+)\"" ) );
  const QRegularExpression messageExpression( QStringLiteral( "<div class=\"invalid-feedback\">(.*?)</div>" ), QRegularExpression::DotMatchesEverythingOption );

  QList<qsizetype> groupStarts;
  QRegularExpressionMatchIterator groupIterator = invalidGroupExpression.globalMatch( html );
  while ( groupIterator.hasNext() )
  {
    groupStarts << groupIterator.next().capturedStart();
  }

  QVariantMap errors;
  for ( qsizetype index = 0; index < groupStarts.size(); index++ )
  {
    const qsizetype groupEnd = index + 1 < groupStarts.size() ? groupStarts.at( index + 1 ) : html.size();
    const QString group = html.mid( groupStarts.at( index ), groupEnd - groupStarts.at( index ) );

    const QRegularExpressionMatch fieldNameMatch = fieldNameExpression.match( group );
    if ( !fieldNameMatch.hasMatch() )
    {
      continue;
    }

    QString fieldName = fieldNameMatch.captured( 1 );
    if ( fieldName.startsWith( QStringLiteral( "captcha_" ) ) )
    {
      fieldName = QStringLiteral( "captcha" );
    }

    QStringList messages;
    QRegularExpressionMatchIterator messageIterator = messageExpression.globalMatch( group );
    while ( messageIterator.hasNext() )
    {
      messages << QTextDocumentFragment::fromHtml( messageIterator.next().captured( 1 ) ).toPlainText().trimmed();
    }

    if ( !messages.isEmpty() )
    {
      errors.insert( fieldName, messages.join( QStringLiteral( "\n" ) ) );
    }
  }

  return errors;
}

void QfCloudConnection::registerAccount( const QString &email, const QString &username, const QString &password, bool hasAcceptedTermsOfService, bool hasNewsletterSubscription, const QString &referralCode, const QString &captchaKey, const QString &captchaAnswer )
{
  QList<QPair<QString, QString>> fields = {
    { QStringLiteral( "email" ), email },
    { QStringLiteral( "username" ), username },
    { QStringLiteral( "password1" ), password },
    { QStringLiteral( "password2" ), password },
    { QStringLiteral( "timezone" ), QfCloudUtils::deviceTimeZoneId() },
    { QStringLiteral( "referral_code" ), referralCode },
    { QStringLiteral( "captcha_0" ), captchaKey },
    { QStringLiteral( "captcha_1" ), captchaAnswer },
  };

  if ( hasAcceptedTermsOfService )
  {
    fields.append( { QStringLiteral( "has_accepted_tos" ), QStringLiteral( "on" ) } );
  }
  if ( hasNewsletterSubscription )
  {
    fields.append( { QStringLiteral( "has_newsletter_subscription" ), QStringLiteral( "on" ) } );
  }

  QfNetworkReply *reply = postForm( QStringLiteral( "/accounts/signup/" ), encodeFormBody( fields ) );

  connect( reply, &QfNetworkReply::finished, this, [this, reply, username, password]() {
    QNetworkReply *rawReply = reply->currentRawReply();

    Q_ASSERT( reply->isFinished() );
    Q_ASSERT( rawReply );

    reply->deleteLater();
    rawReply->deleteLater();

    if ( rawReply->error() != QNetworkReply::NoError )
    {
      QVariantMap errors;
      errors.insert( QString(), formErrorString( rawReply ) );
      emit registrationFinished( errors );
      return;
    }

    const int httpCode = rawReply->attribute( QNetworkRequest::HttpStatusCodeAttribute ).toInt();
    if ( httpCode >= 300 && httpCode < 400 )
    {
      // With a web session around, the API enforces CSRF instead of taking our credentials
      const QList<QNetworkCookie> cookies = QgsNetworkAccessManager::instance()->cookieJar()->cookiesForUrl( mUrl );
      for ( const QNetworkCookie &cookie : cookies )
      {
        if ( cookie.name() == QLatin1String( "sessionid" ) )
        {
          QgsNetworkAccessManager::instance()->cookieJar()->deleteCookie( cookie );
        }
      }

      // A taken email gets the same answer as a new account, only the login tells them apart
      QObject *registrationContext = new QObject( this );
      connect( this, &QfCloudConnection::statusChanged, registrationContext, [this, registrationContext]() {
        if ( mStatus != ConnectionStatus::LoggedIn )
        {
          return;
        }

        emit registrationFinished();
        registrationContext->deleteLater();
      } );
      connect( this, &QfCloudConnection::loginFailed, registrationContext, [this, registrationContext]( const QString &reason ) {
        QVariantMap errors;
        errors.insert( QString(), tr( "%1\nIf this email already has an account, check your inbox for a message from QFieldCloud." ).arg( reason ) );
        emit registrationFinished( errors );
        registrationContext->deleteLater();
      } );

      setProvider( QString() );
      setUsername( username );
      login( password );
      return;
    }

    QVariantMap errors = signupFormErrors( QString::fromUtf8( rawReply->readAll() ) );
    if ( errors.isEmpty() )
    {
      errors.insert( QString(), tr( "The server did not accept the registration" ) );
    }
    emit registrationFinished( errors );
  } );
}

void QfCloudConnection::requestPasswordReset( const QString &email )
{
  ensureCsrfToken( QStringLiteral( "/accounts/password/reset/" ), [this, email]( const QString &error ) {
    if ( !error.isEmpty() )
    {
      emit passwordRequestFinished( error );
      return;
    }

    QfNetworkReply *reply = postForm( QStringLiteral( "/accounts/password/reset/" ), encodeFormBody( { { QStringLiteral( "email" ), email } } ) );

    connect( reply, &QfNetworkReply::finished, this, [this, reply]() {
      QNetworkReply *rawReply = reply->currentRawReply();

      Q_ASSERT( reply->isFinished() );
      Q_ASSERT( rawReply );

      reply->deleteLater();
      rawReply->deleteLater();

      if ( rawReply->error() != QNetworkReply::NoError )
      {
        emit passwordRequestFinished( formErrorString( rawReply ) );
        return;
      }

      const int httpCode = rawReply->attribute( QNetworkRequest::HttpStatusCodeAttribute ).toInt();
      if ( httpCode >= 300 && httpCode < 400 )
      {
        emit passwordRequestFinished();
        return;
      }

      const QVariantMap errors = signupFormErrors( QString::fromUtf8( rawReply->readAll() ) );
      emit passwordRequestFinished( errors.isEmpty() ? tr( "The server did not accept the request" ) : errors.first().toString() );
    } );
  } );
}

QByteArray QfCloudConnection::csrfToken() const
{
  const QList<QNetworkCookie> cookies = QgsNetworkAccessManager::instance()->cookieJar()->cookiesForUrl( mUrl );
  const QList<QNetworkCookie>::const_iterator match = std::find_if( cookies.begin(), cookies.end(), []( const QNetworkCookie &cookie ) { return cookie.name() == QLatin1String( "csrftoken" ); } );
  return match != cookies.end() ? match->value() : QByteArray();
}

void QfCloudConnection::login( const QString &password )
{
  if ( !mProvider.isEmpty() )
  {
    if ( mProviderConfigId.isEmpty() && !mAvailableProviders.contains( mProvider ) )
    {
      emit loginFailed( tr( "Authentication provider missing" ) );
      return;
    }
  }
  else
  {
    if ( mToken.isEmpty() && mUsername.isEmpty() )
    {
      emit loginFailed( tr( "Username missing" ) );
      return;
    }
    else if ( mToken.isEmpty() && password.isEmpty() )
    {
      emit loginFailed( tr( "Password missing" ) );
      return;
    }
  }

  setPassword( password );
  setStatus( ConnectionStatus::Connecting );

  const bool loginUsingToken = !mProvider.isEmpty() || ( !mToken.isEmpty() && ( mPassword.isEmpty() || mUsername.isEmpty() ) );

  QfNetworkReply *reply = loginUsingToken
                            ? get( QStringLiteral( "/api/v1/auth/user/" ) )
                            : post( QStringLiteral( "/api/v1/auth/token/" ), QVariantMap(
                                                                               {
                                                                                 { "username", mUsername },
                                                                                 { "password", mPassword },
                                                                               } ) );

  // Handle login redirect as an error state
  connect( reply, &QfNetworkReply::redirected, this, [this, reply]() {
    QNetworkReply *rawReply = reply->currentRawReply();
    reply->deleteLater();
    rawReply->deleteLater();

    emit loginFailed( tr( "Login error due to unexpected redirect, please retry later" ) );

    setStatus( ConnectionStatus::Disconnected );
    return;
  } );

  connect( reply, &QfNetworkReply::finished, this, [this, reply, loginUsingToken]() {
    QNetworkReply *rawReply = reply->currentRawReply();

    Q_ASSERT( reply->isFinished() );
    Q_ASSERT( rawReply );

    reply->deleteLater();
    rawReply->deleteLater();

    if ( rawReply->error() != QNetworkReply::NoError )
    {
      if ( rawReply->error() == QNetworkReply::HostNotFoundError )
      {
        emit loginFailed( tr( "Server not found, please check the server URL" ) );
      }
      else if ( rawReply->error() == QNetworkReply::TimeoutError )
      {
        emit loginFailed( tr( "Timeout error, please retry" ) );
      }
      else
      {
        const int httpCode = rawReply->attribute( QNetworkRequest::HttpStatusCodeAttribute ).toInt();
        if ( httpCode == 400 || httpCode == 401 )
        {
          if ( !loginUsingToken )
          {
            emit loginFailed( tr( "Wrong username or password" ) );
          }
          else
          {
            emit loginFailed( tr( "Session expired" ) );
          }
        }
        else
        {
          const QfCloudError error = QfCloudConnection::error( rawReply );
          emit loginFailed( error.message() );
        }

        if ( !mProvider.isEmpty() && !mProviderConfigId.isEmpty() )
        {
          QgsApplication::authManager()->removeAuthenticationConfig( mProviderConfigId );
          mProviderConfigId.clear();
          QSettings().remove( "/QFieldCloud/providerConfigId" );
          emit providerConfigurationChanged();
        }
      }

      setStatus( ConnectionStatus::Disconnected );
      return;
    }

    QJsonObject resp = QJsonDocument::fromJson( rawReply->readAll() ).object();

    if ( resp.isEmpty() )
    {
      emit loginFailed( tr( "Login temporary unavailable" ) );
      setStatus( ConnectionStatus::Disconnected );
      return;
    }

    QByteArray token = resp.value( QStringLiteral( "token" ) ).toString().toUtf8();
    if ( !token.isEmpty() )
    {
      setToken( token );
    }

    QSettings settings;
    mUsername = resp.value( QStringLiteral( "username" ) ).toString();
    settings.setValue( QStringLiteral( "/QFieldCloud/username" ), mUsername );
    emit usernameChanged();

    mAvatarUrl = resp.value( QStringLiteral( "avatar_url" ) ).toString();
    emit avatarUrlChanged();
    mUserInformation = QfCloudUserInformation( mUsername, resp.value( QStringLiteral( "email" ) ).toString(), resp.value( QStringLiteral( "first_name" ) ).toString(), resp.value( QStringLiteral( "last_name" ) ).toString(), resp.value( QStringLiteral( "full_name" ) ).toString() );
    emit userInformationChanged();

    QStringList savedUrls = settings.value( QStringLiteral( "/QFieldCloud/urls" ), QStringList() << defaultUrl() ).toStringList();
    if ( !savedUrls.contains( mUrl ) )
    {
      savedUrls << mUrl;
      settings.setValue( QStringLiteral( "/QFieldCloud/urls" ), savedUrls );
      emit urlsChanged();
    }

    saveCookies();

    setStatus( ConnectionStatus::LoggedIn );
  } );
}

void QfCloudConnection::logout()
{
  QgsNetworkAccessManager *nam = QgsNetworkAccessManager::instance();
  QNetworkRequest request( mUrl + QStringLiteral( "/api/v1/auth/logout/" ) );
  request.setHeader( QNetworkRequest::ContentTypeHeader, "application/json" );
  setAuthenticationDetails( request );

  QNetworkReply *reply = nam->post( request, QByteArray() );

  connect( reply, &QNetworkReply::finished, this, [reply]() {
    reply->deleteLater();
  } );

  setPassword( QString() );
  invalidateToken();

  mAvatarUrl.clear();
  emit avatarUrlChanged();

  if ( !mProviderConfigId.isEmpty() )
  {
    QgsApplication::authManager()->removeAuthenticationConfig( mProviderConfigId );
    mProviderConfigId.clear();
    QSettings().remove( "/QFieldCloud/providerConfigId" );
    emit providerConfigurationChanged();
  }

  const QList<QNetworkCookie> cookies = QgsNetworkAccessManager::instance()->cookieJar()->cookiesForUrl( mUrl );
  for ( const QNetworkCookie &cookie : cookies )
  {
    QgsNetworkAccessManager::instance()->cookieJar()->deleteCookie( cookie );
  }
  saveCookies();

  setStatus( ConnectionStatus::Disconnected );
}

void QfCloudConnection::getUserOrganizations( const QString &user, bool showCreationOnly )
{
  if ( mStatus != ConnectionStatus::LoggedIn )
  {
    return;
  }

  QfNetworkReply *reply = get( QStringLiteral( "/api/v1/users/%1/organizations/" ).arg( user ) );

  connect( reply, &QfNetworkReply::finished, this, [this, reply, showCreationOnly]() {
    QNetworkReply *rawReply = reply->currentRawReply();
    reply->deleteLater();

    if ( rawReply->error() != QNetworkReply::NoError )
    {
      QgsMessageLog::logMessage( QStringLiteral( "Failed to fetch user organizations: %1" ).arg( rawReply->errorString() ), QStringLiteral( "QFieldCloud" ) );
      emit userOrganizationsReceived( QStringList() );
      return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson( rawReply->readAll() );
    const QJsonArray array = doc.array();

    QStringList organizations;
    for ( const auto &value : array )
    {
      const QJsonObject organization = value.toObject();
      if ( showCreationOnly )
      {
        const QString role = organization.value( QStringLiteral( "membership_role" ) ).toString();
        if ( role != QLatin1String( "admin" ) && role != QLatin1String( "creator" ) )
        {
          continue;
        }
      }

      const QString username = organization.value( QStringLiteral( "username" ) ).toString();
      if ( !username.isEmpty() )
      {
        organizations.append( username );
      }
    }

    emit userOrganizationsReceived( organizations );
  } );
}

void QfCloudConnection::getSubscriptionInformation( const QString &user )
{
  if ( mStatus != ConnectionStatus::LoggedIn )
  {
    return;
  }

  QfNetworkReply *reply = get( QStringLiteral( "/api/v1/subscriptions/%1/current/" ).arg( user ) );

  connect( reply, &QfNetworkReply::finished, this, [this, reply]() {
    QNetworkReply *rawReply = reply->currentRawReply();
    reply->deleteLater();

    if ( rawReply->error() != QNetworkReply::NoError )
    {
      QgsMessageLog::logMessage( QStringLiteral( "Failed to fetch subscription information: %1" ).arg( rawReply->errorString() ), QStringLiteral( "QFieldCloud" ) );
      return;
    }

    const QJsonDocument doc = QJsonDocument::fromJson( rawReply->readAll() );
    const QJsonObject obj = doc.object();

    const QfCloudSubscriptionInformation subscriptionInformation( obj );
    emit subscriptionInformationReceived( subscriptionInformation );
  } );
}

QfCloudConnection::ConnectionStatus QfCloudConnection::status() const
{
  return mStatus;
}

QfCloudConnection::ConnectionState QfCloudConnection::state() const
{
  return mState;
}

QfNetworkReply *QfCloudConnection::post( const QString &endpoint, const QVariantMap &params, const QStringList &fileNames )
{
  QNetworkRequest request;
  return post( request, endpoint, params, fileNames );
}

QfNetworkReply *QfCloudConnection::post( QNetworkRequest &request, const QString &endpoint, const QVariantMap &params, const QStringList &fileNames )
{
  request.setUrl( mUrl + endpoint );

  QByteArray requestBody = QJsonDocument( QJsonObject::fromVariantMap( params ) ).toJson();
  setAuthenticationDetails( request );
  request.setAttribute( QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::RedirectPolicy::NoLessSafeRedirectPolicy );

  if ( fileNames.isEmpty() )
  {
    request.setHeader( QNetworkRequest::ContentTypeHeader, "application/json" );

    return QfNetworkManager::post( request, requestBody );
  }

  QHttpMultiPart *multiPart = new QHttpMultiPart( QHttpMultiPart::FormDataType );
  QHttpPart textPart;

  QJsonDocument doc( QJsonObject::fromVariantMap( params ) );
  textPart.setHeader( QNetworkRequest::ContentTypeHeader, QVariant( "application/json" ) );
  textPart.setHeader( QNetworkRequest::ContentDispositionHeader, QVariant( "form-data; name=\"text\"" ) );
  textPart.setBody( doc.toJson() );

  multiPart->append( textPart );

  for ( const QString &fileName : fileNames )
  {
    QHttpPart filePart;
    QFile *file = new QFile( fileName, multiPart );

    if ( !file->open( QIODevice::ReadOnly ) )
      return nullptr;

    const QString header = QStringLiteral( "form-data; name=\"file\"; filename=\"%1\"" ).arg( fileName );
    filePart.setHeader( QNetworkRequest::ContentTypeHeader, QVariant( "application/json" ) );
    filePart.setHeader( QNetworkRequest::ContentDispositionHeader, header );
    filePart.setBodyDevice( file );

    multiPart->append( filePart );
  }

  setClientHeaders( request );

  QfNetworkReply *reply = QfNetworkManager::post( request, multiPart );

  multiPart->setParent( reply );

  mPendingRequests++;
  setState( ConnectionState::Busy );
  connect( reply, &QfNetworkReply::finished, this, [this, reply]() {
    QNetworkReply *rawReply = reply->currentRawReply();
    if ( --mPendingRequests == 0 )
    {
      if ( rawReply->error() != QNetworkReply::NoError )
      {
        int httpCode = rawReply->attribute( QNetworkRequest::HttpStatusCodeAttribute ).toInt();
        if ( httpCode == 401 )
        {
          // Access token has been invalidated remotely
          invalidateToken();
          setStatus( ConnectionStatus::Disconnected );
        }
      }
      setState( ConnectionState::Idle );
    }
  } );

  return reply;
}

QfNetworkReply *QfCloudConnection::get( const QString &endpoint, const QVariantMap &params )
{
  QNetworkRequest request;

  request.setHeader( QNetworkRequest::ContentTypeHeader, "application/json" );
  request.setAttribute( QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::RedirectPolicy::NoLessSafeRedirectPolicy );
  setAuthenticationDetails( request );

  return get( request, endpoint, params );
}


QfNetworkReply *QfCloudConnection::get( QNetworkRequest &request, const QString &endpoint, const QVariantMap &params )
{
  QUrl url( endpoint );

  if ( url.isRelative() )
  {
    url.setUrl( mUrl + endpoint );
  }

  return get( request, url, params );
}

QfNetworkReply *QfCloudConnection::get( QNetworkRequest &request, const QUrl &url, const QVariantMap &params )
{
  QUrlQuery urlQuery = QUrlQuery( url.query() );

  for ( auto [key, value] : params.asKeyValueRange() )
  {
    urlQuery.addQueryItem( key, value.toString() );
  }

  QUrl requestUrl = url;
  requestUrl.setQuery( urlQuery );

  request.setUrl( requestUrl );

  setClientHeaders( request );

  QfNetworkReply *reply = QfNetworkManager::get( request );

  mPendingRequests++;
  setState( ConnectionState::Busy );
  connect( reply, &QfNetworkReply::finished, this, [this, reply]() {
    QNetworkReply *rawReply = reply->currentRawReply();
    if ( --mPendingRequests == 0 )
    {
      if ( rawReply->error() != QNetworkReply::NoError )
      {
        int httpCode = rawReply->attribute( QNetworkRequest::HttpStatusCodeAttribute ).toInt();
        if ( httpCode == 401 )
        {
          // Access token has been invalidated remotely
          invalidateToken();
          setStatus( ConnectionStatus::Disconnected );
        }
      }
      setState( ConnectionState::Idle );
    }
  } );

  // assume all redirect will never emit "redirected"
  connect( reply, &QfNetworkReply::redirected, this, [this]() {
    if ( --mPendingRequests == 0 )
    {
      setState( ConnectionState::Idle );
    }
  } );

  return reply;
}

void QfCloudConnection::setToken( const QByteArray &token )
{
  if ( mToken == token )
  {
    return;
  }

  mToken = token;

  if ( !mToken.isEmpty() )
  {
    QgsAuthMethodConfig config;
    if ( QgsApplication::authManager()->availableAuthMethodConfigs().contains( mTokenConfigId ) )
    {
      QgsApplication::authManager()->loadAuthenticationConfig( mTokenConfigId, config, true );
    }
    else
    {
      config.setName( "qfieldcloud-credentials" );
      config.setMethod( "Basic" );
    }
    config.setConfig( "qfieldcloud-token", mToken );
    QgsApplication::authManager()->storeAuthenticationConfig( config, true );
    QSettings().setValue( "/QFieldCloud/tokenConfigId", config.id() );
  }
  else
  {
    if ( !mTokenConfigId.isEmpty() )
    {
      QgsApplication::authManager()->removeAuthenticationConfig( mTokenConfigId );
      mTokenConfigId.clear();
      QSettings().remove( "/QFieldCloud/tokenConfigId" );
    }
  }

  emit tokenChanged();
}

void QfCloudConnection::invalidateToken()
{
  mQueuedProjectPushes.clear();
  if ( mToken.isNull() )
  {
    return;
  }

  mToken = QByteArray();

  if ( !mTokenConfigId.isEmpty() )
  {
    QgsApplication::authManager()->removeAuthenticationConfig( mTokenConfigId );
    mTokenConfigId.clear();
    QSettings().remove( "/QFieldCloud/tokenConfigId" );
  }

  emit tokenChanged();
}

void QfCloudConnection::setStatus( ConnectionStatus status )
{
  if ( mStatus == status )
  {
    return;
  }

  mStatus = status;
  emit statusChanged();

  // If we just logged in and we have queued pushes waiting from offline mode,
  // try to flush them now (reachabilityChanged will also handle later changes).
  if ( mStatus == ConnectionStatus::LoggedIn )
  {
    tryFlushQueuedProjectPushes();
  }
}

void QfCloudConnection::setState( ConnectionState state )
{
  if ( mState == state )
  {
    return;
  }

  mState = state;
  emit stateChanged();
}

void QfCloudConnection::setAuthenticationDetails( QNetworkRequest &request )
{
  if ( !mToken.isNull() )
  {
    request.setRawHeader( "Authorization", "Token " + mToken );
  }

  if ( !mProvider.isEmpty() )
  {
    QString providerId;
    if ( mProviderConfigId.isEmpty() && mAvailableProviders.contains( mProvider ) )
    {
      const QVariantMap providerDetails = mAvailableProviders[mProvider].details();
      providerId = providerDetails.value( "id" ).toString();

      QVariantMap configMap;
      configMap["accessMethod"] = 0;
      configMap["clientId"] = providerDetails.value( "client_id" ).toString();
      configMap["clientSecret"] = providerDetails.value( "client_secret" ).toString();
      configMap["configType"] = 1;
      configMap["description"] = QString( "Connection details for QFieldCloud using %1 provider" ).arg( mProvider );
      configMap["extraTokens"] = providerDetails.value( "extra_tokens" ).toMap();
      configMap["grantFlow"] = providerDetails.value( "grant_flow" ).toInt();
      configMap["name"] = QString( "Autogenerated by QField" );
      configMap["persistToken"] = true;
      configMap["redirectHost"] = QString( "localhost" );
      configMap["redirectPort"] = 7070;
      configMap["refreshTokenUrl"] = providerDetails.value( "refresh_token_url" ).toString();
      configMap["requestTimeout"] = 30;
      configMap["requestUrl"] = providerDetails.value( "request_url" ).toString();
      configMap["scope"] = providerDetails.value( "scope" ).toString();
      configMap["tokenUrl"] = providerDetails.value( "token_url" ).toString();
      configMap["version"] = 1;
      QJsonDocument json = QJsonDocument::fromVariant( configMap );

      QgsAuthMethodConfig config;
      config.setName( "qfieldcloud-sso" );
      config.setMethod( "OAuth2" );
      config.setConfig( "oauth2config", json.toJson() );
      config.setConfig( "qfieldcloud-sso-id", providerId );
      QgsApplication::authManager()->storeAuthenticationConfig( config, true );

      mProviderConfigId = config.id();
      QSettings().setValue( QStringLiteral( "/QFieldCloud/providerConfigId" ), mProviderConfigId );
      emit providerConfigurationChanged();
    }
    else
    {
      QgsAuthMethodConfig config;
      QgsApplication::authManager()->loadAuthenticationConfig( mProviderConfigId, config, true );
      providerId = config.config( "qfieldcloud-sso-id" );
    }

    QgsApplication::authManager()->updateNetworkRequest( request, mProviderConfigId );
    request.setRawHeader( "X-QFC-IDP-ID", providerId.toLatin1() );

    const QByteArray token = csrfToken();
    if ( !token.isEmpty() )
    {
      request.setRawHeader( "X-CSRFToken", token );
      request.setRawHeader( "Referer", mUrl.toLatin1() );
    }
  }
}

void QfCloudConnection::setClientHeaders( QNetworkRequest &request )
{
  const QByteArray acceptLanguageHeader( "Accept-Language" );
  if ( !request.hasRawHeader( acceptLanguageHeader ) )
  {
    // the standard requires locales with dash instead of underscore
    request.setRawHeader( acceptLanguageHeader, QLocale::system().name().replace( QStringLiteral( "_" ), QStringLiteral( "-" ) ).toUtf8() );
  }
}

qsizetype QfCloudConnection::uploadPendingAttachments()
{
  if ( mUploadPendingCount > 0 )
  {
    return mUploadPendingCount;
  }

  QMultiMap<QString, QString> attachments = QfCloudUtils::getPendingAttachments( mUsername );
  if ( attachments.isEmpty() )
  {
    emit pendingAttachmentsUploadFinished();
    return 0;
  }

  mUploadPendingCount = attachments.size();
  mUploadDoneCount = 0;
  mUploadFailingCount = 0;
  processPendingAttachments();
  return mUploadPendingCount;
}

void QfCloudConnection::processPendingAttachments()
{
  QMultiMap<QString, QString> attachments = QfCloudUtils::getPendingAttachments( mUsername );
  mUploadPendingCount = attachments.size();

  QMultiMap<QString, QString>::const_iterator it = attachments.constBegin();
  while ( it != attachments.constEnd() )
  {
    if ( !QFileInfo::exists( it.value() ) )
    {
      // A pending attachment has been deleted from the local device, remove
      // This can happen when for e.g. users remove a cloud project from their devices
      QfCloudUtils::removePendingAttachment( mUsername, it.key(), it.value() );
      ++it;
      continue;
    }

    QFileInfo projectInfo( QfCloudUtils::localProjectFilePath( mUsername, it.key() ) );
    QDir projectDir( projectInfo.absolutePath() );
    const QString apiPath = projectDir.relativeFilePath( it.value() );
    QfNetworkReply *attachmentCloudReply = post( QStringLiteral( "/api/v1/files/%1/%2/" ).arg( it.key(), apiPath ), QVariantMap(), QStringList( { it.value() } ) );

    const QString projectId = it.key();
    const QString fileName = it.value();
    const QString statusName = QStringLiteral( "%1:%2" ).arg( QfCloudUtils::projectSetting( projectId, QStringLiteral( "name" ), QString() ).toString(), apiPath );
    emit pendingAttachmentsUploadStatus( statusName, 0.0, mUploadPendingCount - 1 );

    connect( attachmentCloudReply, &QfNetworkReply::uploadProgress, this, [this, statusName]( qint64 bytesSent, qint64 bytesTotal ) {
      emit pendingAttachmentsUploadStatus( statusName, bytesTotal > 0 ? static_cast<double>( bytesSent ) / bytesTotal : 0, mUploadPendingCount - 1 );
    } );

    connect( attachmentCloudReply, &QfNetworkReply::finished, this, [this, attachmentCloudReply, fileName, projectId]() {
      QNetworkReply *attachmentReply = attachmentCloudReply->currentRawReply();
      attachmentCloudReply->deleteLater();

      Q_ASSERT( attachmentCloudReply->isFinished() );
      Q_ASSERT( attachmentReply );

      // If there is an error, don't panic, we continue uploading. The files may be later manually synced.
      const int httpCode = attachmentReply->attribute( QNetworkRequest::HttpStatusCodeAttribute ).toInt();
      if ( attachmentReply->error() != QNetworkReply::NoError )
      {
        const QfCloudError error = QfCloudConnection::error( attachmentReply );
        QgsMessageLog::logMessage( tr( "Failed to upload attachment stored at `%1`, reason:\n%2" )
                                     .arg( fileName, error.message() ) );

        bool retryOnFail = true;
        // 400: Attachment file name contains invalid character or content missing/empty
        // 401: Authentication token invalidated while processing pending attachments
        // 402: Project owner ran out of storage to receive attachments
        // 403: Authenticated user does not have the right to upload attachments
        // 404: Cloud project removed or access revoked, moving on
        if ( httpCode == 401 )
        {
          emit pendingAttachmentsUploadFinished();
          return;
        }
        else if ( httpCode == 400 || httpCode == 402 || httpCode == 403 || httpCode == 404 )
        {
          retryOnFail = false;
        }

        qInfo() << QStringLiteral( "Attachment upload failure - project ID: %1 / filename: %2 / http code: %3" ).arg( projectId, fileName, QString::number( httpCode ) );
        const QList<QByteArray> rawHeaderList = attachmentReply->rawHeaderList();
        for ( const QByteArray &header : rawHeaderList )
        {
          qInfo() << QStringLiteral( "Attachment upload failure - reply header: %1 => %2" ).arg( header ).arg( attachmentReply->rawHeader( header ) );
        }
        qInfo() << QStringLiteral( "Attachment upload failure - reply content: %1" ).arg( attachmentReply->readAll() );

        if ( retryOnFail )
        {
          mUploadFailingCount++;

          if ( mUploadFailingCount < 5 )
          {
            // Move failing attachment to the bottom of the queue list to avoid blocking other attachments permanently
            QfCloudUtils::removePendingAttachment( mUsername, projectId, fileName );
            QfCloudUtils::addPendingAttachments( mUsername, projectId, QStringList() << fileName );

            // Attempt to resume uploading after a brief delay
            QTimer::singleShot( std::pow( 5, mUploadFailingCount ) * 1000, this, [this] { processPendingAttachments(); } );
          }
          else
          {
            // Too many fails, bailing out
            emit pendingAttachmentsUploadFinished();
          }

          return;
        }
      }

      QfCloudAttachmentHistoryEntry historyEntry;
      historyEntry.timestamp = QDateTime::currentDateTimeUtc();
      historyEntry.httpCode = httpCode;
      historyEntry.fileName = fileName;
      QfCloudUtils::addAttachmentHistory( mUsername, projectId, historyEntry );
      QfCloudUtils::removePendingAttachment( mUsername, projectId, fileName );
      mUploadPendingCount--;
      mUploadDoneCount++;
      mUploadFailingCount = 0;

      if ( mUploadPendingCount > 0 )
      {
        // Move onto the next attachment to upload
        processPendingAttachments();
      }
      else
      {
        emit pendingAttachmentsUploadFinished();
      }
    } );

    break;
  }
  return;
}

void QfCloudConnection::restoreCookies()
{
  QSettings settings;
  settings.beginGroup( "/QFieldCloud/cookies" );
  const QStringList cookieKeys = settings.childKeys();
  for ( const QString &cookieKey : cookieKeys )
  {
    QList<QNetworkCookie> cookies = QNetworkCookie::parseCookies( settings.value( cookieKey ).toByteArray() );
    if ( !cookies.isEmpty() )
    {
      if ( QDateTime::currentSecsSinceEpoch() < cookies[0].expirationDate().toSecsSinceEpoch() )
      {
        QgsNetworkAccessManager::instance()->cookieJar()->insertCookie( cookies[0] );
      }
    }
  }
}

void QfCloudConnection::saveCookies()
{
  QSettings settings;
  settings.remove( QStringLiteral( "/QFieldCloud/cookies" ) );
  const QList<QNetworkCookie> cookies = QgsNetworkAccessManager::instance()->cookieJar()->cookiesForUrl( mUrl );
  for ( int idx = 0; idx < cookies.count(); idx++ )
  {
    if ( !cookies[idx].isSessionCookie() && QDateTime::currentSecsSinceEpoch() < cookies[idx].expirationDate().toSecsSinceEpoch() )
    {
      settings.setValue( QStringLiteral( "/QFieldCloud/cookies/%1" ).arg( idx ), cookies[idx].toRawForm() );
    }
  }
}


QfCloudError::QfCloudError( const QString &errorMessage )
  : mMessage( errorMessage )
  , mRawMessage( errorMessage )
{
}

QfCloudError::QfCloudError( QNetworkReply *reply )
{
  if ( !reply )
  {
    return;
  }

  mCategory = QObject::tr( "A network error has occurred, please try again." );
  mNetworkError = reply->error();
  mHttpCode = reply->attribute( QNetworkRequest::HttpStatusCodeAttribute ).toInt();
  mPayload = reply->readAll();

  switch ( mNetworkError )
  {
    case QNetworkReply::NoError:
      break;
    case QNetworkReply::TimeoutError:
      mMessage = QObject::tr( "The request took too long to finish, please retry" );
      mRawMessage = QStringLiteral( "[Qt/TimeoutError] %1" ).arg( mMessage );
      break;
    case QNetworkReply::OperationCanceledError:
      mMessage = QObject::tr( "The request has been aborted" );
      mRawMessage = QStringLiteral( "[Qt/OperationCanceledError] %1" ).arg( mMessage );
      break;
    default:
      if ( mPayload.isEmpty() )
      {
        mMessage = QObject::tr( "The request has failed due to network error" );
        mRawMessage = QStringLiteral( "[Qt/%1] %2" ).arg( QMetaEnum::fromType<QNetworkReply::NetworkError>().valueToKey( mNetworkError ), mMessage );
      }
      else
      {
        QJsonParseError jsonError;
        QJsonDocument json = QJsonDocument::fromJson( mPayload.toUtf8(), &jsonError );
        QJsonObject doc = json.object();

        if ( jsonError.error == QJsonParseError::NoError )
        {
          if ( doc.contains( QStringLiteral( "code" ) ) )
          {
            mCategory = QObject::tr( "A server error has occurred, please try again." );
            const QString qfcCodeString = doc.value( QStringLiteral( "code" ) ).toString().trimmed();

            mQfcCode = stringToQfcCode( qfcCodeString );
            if ( sErrors.contains( mQfcCode ) )
            {
              mMessage = sErrors.value( mQfcCode );
            }
            else
            {
              mMessage = doc.value( QStringLiteral( "message" ) ).toString();
            }
            mRawMessage = QStringLiteral( "[QF/%1] %2" ).arg( qfcCodeString, mMessage );
          }
          else
          {
            mMessage = QObject::tr( "No server details provided" );
            mRawMessage = QStringLiteral( "<no server details>" );
          }
        }
      }
      break;
  }

  mMessage = QTextDocumentFragment::fromHtml( mMessage ).toPlainText().trimmed();

  if ( mNetworkError != QNetworkReply::NoError && mHttpCode > 0 )
  {
    if ( mMessage.isEmpty() )
    {
      mMessage = mHttpCode >= 400
                   ? QObject::tr( "Server Error (%1)" ).arg( reply->url().toString() )
                   : QObject::tr( "Network Error (%1)" ).arg( reply->url().toString() );
    }

    QString httpErrorMessage = QStringLiteral( "[HTTP/%1] " ).arg( mHttpCode );
    httpErrorMessage += mHttpCode >= 400
                          ? QObject::tr( "Server Error (%1) " ).arg( reply->url().toString() )
                          : QObject::tr( "Network Error (%1) " ).arg( reply->url().toString() );
    httpErrorMessage += mPayload.left( 200 );
    httpErrorMessage = QTextDocumentFragment::fromHtml( httpErrorMessage ).toPlainText().trimmed();

    if ( mPayload.size() > 200 )
    {
      httpErrorMessage += QStringLiteral( "…" );
    }

    mRawMessage += QStringLiteral( "\n%1" ).arg( httpErrorMessage );
  }

  QgsMessageLog::logMessage( QStringLiteral( "%1\n%2" ).arg( mRawMessage, reply->errorString() ) );
}

bool QfCloudError::hasError() const
{
  return mQfcCode != ErrorCode::NoError || mNetworkError != QNetworkReply::NetworkError::NoError || !mRawMessage.isEmpty();
}

QString QfCloudError::documentationLink() const
{
  if ( mQfcCode == ErrorCode::OverQuota )
  {
    return QStringLiteral( "https://docs.qfield.org/get-started/storage-qfc/#adding-qfieldcloud-storage" );
  }

  return QString();
}

QfCloudError::ErrorCode QfCloudError::stringToQfcCode( const QString &string )
{
  if ( string.isEmpty() )
  {
    return ErrorCode::NoError;
  }

  if ( string.compare( QStringLiteral( "unknown_error" ) ) == 0 )
  {
    return ErrorCode::UnknownError;
  }
  else if ( string.compare( QStringLiteral( "status_not_ok" ) ) == 0 )
  {
    return ErrorCode::StatusNotOk;
  }
  else if ( string.compare( QStringLiteral( "empty_content" ) ) == 0 )
  {
    return ErrorCode::EmptyContent;
  }
  else if ( string.compare( QStringLiteral( "object_not_found" ) ) == 0 )
  {
    return ErrorCode::ObjectNotFound;
  }
  else if ( string.compare( QStringLiteral( "api_error" ) ) == 0 )
  {
    return ErrorCode::ApiError;
  }
  else if ( string.compare( QStringLiteral( "validation_error" ) ) == 0 )
  {
    return ErrorCode::ValidationError;
  }
  else if ( string.compare( QStringLiteral( "multiple_projects" ) ) == 0 )
  {
    return ErrorCode::MultipleProjects;
  }
  else if ( string.compare( QStringLiteral( "invalid_deltafile" ) ) == 0 )
  {
    return ErrorCode::InvalidDeltafile;
  }
  else if ( string.compare( QStringLiteral( "no_qgis_project" ) ) == 0 )
  {
    return ErrorCode::NoQgisProject;
  }
  else if ( string.compare( QStringLiteral( "invalid_job" ) ) == 0 )
  {
    return ErrorCode::InvalidJob;
  }
  else if ( string.compare( QStringLiteral( "qgis_export_error" ) ) == 0 )
  {
    return ErrorCode::QgisExportError;
  }
  else if ( string.compare( QStringLiteral( "qgis_cannot_open_project" ) ) == 0 )
  {
    return ErrorCode::QgisCannotOpenProject;
  }
  else if ( string.compare( QStringLiteral( "over_quota" ) ) == 0 )
  {
    return ErrorCode::OverQuota;
  }
  else if ( string.compare( QStringLiteral( "permission_denied_plan_insufficient" ) ) == 0 )
  {
    return ErrorCode::PermissionDeniedPlanInsufficient;
  }
  else if ( string.compare( QStringLiteral( "not_authenticated" ) ) == 0 )
  {
    return ErrorCode::NotAuthenticated;
  }
  else if ( string.compare( QStringLiteral( "authentication_failed" ) ) == 0 )
  {
    return ErrorCode::AuthenticationFailed;
  }
  else if ( string.compare( QStringLiteral( "token_authentication_failed" ) ) == 0 )
  {
    return ErrorCode::TokenAuthenticationFailed;
  }
  else if ( string.compare( QStringLiteral( "too_many_failed_login_attempts" ) ) == 0 )
  {
    return ErrorCode::TooManyFailedLoginAttempts;
  }
  else if ( string.compare( QStringLiteral( "permission_denied" ) ) == 0 )
  {
    return ErrorCode::PermissionDenied;
  }
  else if ( string.compare( QStringLiteral( "multiple_contents" ) ) == 0 )
  {
    return ErrorCode::MultipleContents;
  }
  else if ( string.compare( QStringLiteral( "restricted_project_modification" ) ) == 0 )
  {
    return ErrorCode::RestrictedProjectModification;
  }

  return ErrorCode::UnknownError;
}

QMap<QfCloudError::ErrorCode, QString> QfCloudError::sErrors = QMap<QfCloudError::ErrorCode, QString>(
  { { ErrorCode::UnknownError, QObject::tr( "Unknown QFieldCloud error" ) },
    { ErrorCode::StatusNotOk, QObject::tr( "Status not ok" ) },
    { ErrorCode::EmptyContent, QObject::tr( "Empty content" ) },
    { ErrorCode::ObjectNotFound, QObject::tr( "Object not found" ) },
    { ErrorCode::ApiError, QObject::tr( "API Error" ) },
    { ErrorCode::ValidationError, QObject::tr( "Validation error" ) },
    { ErrorCode::MultipleProjects, QObject::tr( "Multiple projects" ) },
    { ErrorCode::InvalidDeltafile, QObject::tr( "Invalid delta file" ) },
    { ErrorCode::NoQgisProject, QObject::tr( "Project does not contain a valid QGIS project file" ) },
    { ErrorCode::InvalidJob, QObject::tr( "Invalid job" ) },
    { ErrorCode::QgisExportError, QObject::tr( "QGIS is unabled to export the project" ) },
    { ErrorCode::QgisCannotOpenProject, QObject::tr( "QGIS is unable to open the project" ) },
    { ErrorCode::OverQuota, QObject::tr( "The project owner's available storage is full" ) },
    { ErrorCode::PermissionDeniedPlanInsufficient, QObject::tr( "The project owner's subscription plan is insufficient" ) },
    { ErrorCode::NotAuthenticated, QObject::tr( "Not authenticated" ) },
    { ErrorCode::AuthenticationFailed, QObject::tr( "Authentication failed" ) },
    { ErrorCode::TokenAuthenticationFailed, QObject::tr( "Token authentication failed" ) },
    { ErrorCode::TooManyFailedLoginAttempts, QObject::tr( "Too many failed login attempts" ) },
    { ErrorCode::PermissionDenied, QObject::tr( "Permission denied" ) },
    { ErrorCode::MultipleContents, QObject::tr( "Multiple contents" ) },
    { ErrorCode::RestrictedProjectModification, QObject::tr( "Restricted project modification" ) } } );
```


