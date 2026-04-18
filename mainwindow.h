#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QMessageBox>
#include <QDebug>
#include <QSqlQueryModel>
#include <QTableWidget>
#include <QKeyEvent>
#include <autocomplete.h>
#include <QPainter>
#include <QStandardPaths>
#include <QDir>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void avaibleItems();
    bool initializeDb();
    void highlightSearchResult();
    void on_downButton_clicked();
    void on_upButton_clicked();
    QStringList getColumnWords(QTableWidget *table, int column);


private slots:
    void loadPurchaseTable();
    void getSalesData();
    void searchInTable();
    void saveLastRow(QTableWidget *table, const QString &tableName, int row);
    void deleteRecord(QTableWidget *table, const QString &tableName);
    void clearTableHighlight(QTableWidget *table);


protected:
    void keyPressEvent(QKeyEvent *event) override;


private:
    Ui::MainWindow *ui;
    int lastAddedRow = -1;
    QSqlQueryModel *stockModel;
    QList<QPair<int,int>> searchResults; // row, column
    int currentSearchIndex = -1;

    QTableWidgetItem *lastPurchaseItem = nullptr;
    QTableWidgetItem *lastSalesItem = nullptr;
    QModelIndex highlightedIndex;
    QList<QModelIndex> allStockMatches;



};
#endif // MAINWINDOW_H
