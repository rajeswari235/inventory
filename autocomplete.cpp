#include "autocomplete.h"
#include <QLineEdit>
#include <QCompleter>

autocomplete::autocomplete(QObject *parent)
    : QStyledItemDelegate(parent)
{
}

void autocomplete::setWordList(const QStringList &list)
{
    wordList = list;
}

QWidget *autocomplete::createEditor(QWidget *parent,
                                    const QStyleOptionViewItem &,
                                    const QModelIndex &) const
{
    QLineEdit *editor = new QLineEdit(parent);

    QCompleter *completer = new QCompleter(wordList, editor);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setFilterMode(Qt::MatchStartsWith);

    editor->setCompleter(completer);

    return editor;
}
