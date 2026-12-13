#ifndef STYLEDLINEEDITWITHCALENDAR_H
#define STYLEDLINEEDITWITHCALENDAR_H

#include <QLineEdit>
#include <QFrame>
#include <QDate>
#include "styledlineedit.h"
class QCalendarWidget;

class CalendarPopup : public QFrame
{
    Q_OBJECT

public:
    explicit CalendarPopup(QWidget * parent = nullptr);
    void setDate(QDate date);
    QDate getDate() const;

public slots:
    void focusDate();

signals:
    void dateSelected(const QDate &date);

protected:
    void showEvent(QShowEvent * event) override;

private:
    QCalendarWidget * _calendar;
};

class StyledLineEditWithCalendar : public StyledLineEdit
{
    Q_OBJECT

public:
    explicit StyledLineEditWithCalendar(QWidget *parent = nullptr);
    QString getInitialText() { return _initialText; }

public slots:
    void setInitialText(const QString &text);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void onDateSelected(const QDate &date);
    void onFocusChanged(QWidget * old, QWidget * now);

private:
    void closePopup();

    CalendarPopup * _popup;
    QString _initialText;
    QDate _currentDate;
};

#endif // STYLEDLINEEDITWITHCALENDAR_H
