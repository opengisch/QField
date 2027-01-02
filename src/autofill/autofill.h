/***************************************************************************
    autofill.h
    ---------------------
    A no-op QtQuickAutofill module for builds without password autofill.
 ***************************************************************************/

#ifndef QFIELD_AUTOFILL_H
#define QFIELD_AUTOFILL_H

#include <QObject>
#include <QtQml/qqmlregistration.h>

class AutofillAttached;

class Autofill : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE( "Autofill is an attached property" )
    QML_ATTACHED( AutofillAttached )

  public:
    enum Role
    {
      None,
      Username,
      Password
    };
    Q_ENUM( Role )

    static AutofillAttached *qmlAttachedProperties( QObject *object );
};

class AutofillAttached : public QObject
{
    Q_OBJECT
    Q_PROPERTY( Autofill::Role role MEMBER mRole NOTIFY roleChanged )

  public:
    explicit AutofillAttached( QObject *parent )
      : QObject( parent )
    {}

  signals:
    void roleChanged();

  private:
    Autofill::Role mRole = Autofill::None;
};

inline AutofillAttached *Autofill::qmlAttachedProperties( QObject *object )
{
  return new AutofillAttached( object );
}

class AutofillService : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY( bool available READ available CONSTANT )

  public:
    bool available() const { return false; }
    Q_INVOKABLE void commit() {}
    Q_INVOKABLE void cancel() {}
};

#endif // QFIELD_AUTOFILL_H
