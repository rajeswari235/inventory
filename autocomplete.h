#ifndef AUTOCOMPLETE_H
#define AUTOCOMPLETE_H

#include <QStyledItemDelegate>
#include <QLineEdit>
#include <QCompleter>
#include <QStringList>

class autocomplete : public QStyledItemDelegate
{
    Q_OBJECT

public:
    explicit autocomplete(QObject *parent = nullptr);

    void setWordList(const QStringList &list);

    QWidget *createEditor(QWidget *parent,
                          const QStyleOptionViewItem &,
                          const QModelIndex &) const override;

private:
    QStringList wordList;
};
#endif
