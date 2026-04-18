#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    initializeDb();

    qDebug() << "Contains inventory_connection:"
             << QSqlDatabase::contains("inventory_connection");

    qDebug() << "Default connection exists:"
             << QSqlDatabase::contains(); // empty name

    QSqlDatabase db = QSqlDatabase::database("inventory_connection");
    qDebug() << "DB open:" << db.isOpen();
    QMenu *menu = new QMenu(this);
    QAction *Home = new QAction("Home",this);
    QAction *Purchase = new QAction("Purchase", this);
    QAction *Sales = new QAction("Sales",this);

    menu->addAction(Home);
    menu->addAction(Purchase);
    menu->addAction(Sales);


    ui->pushButton->setText("☰");  // hamburger icon

    QPixmap icon(":/new/prefix1/logoIcon.ico");
    setWindowIcon(QIcon(icon));


    avaibleItems();


    connect(ui->pushButton, &QPushButton::clicked, this, [=]() {
        menu->exec(ui->pushButton->mapToGlobal(QPoint(0, ui->pushButton->height())));
    });
    connect(Purchase, &QAction::triggered,this,&MainWindow::loadPurchaseTable);

    connect(Sales,&QAction::triggered,this,&MainWindow::getSalesData);

    connect(Home, &QAction::triggered,this,&MainWindow::avaibleItems);

    connect(ui->pushButton_addPurchase, &QPushButton::clicked, this, [=]() {
        int row = ui->purchaseTable->rowCount();
        ui->purchaseTable->insertRow(row);

        for(int col = 0; col < 4; col++)
        {
            ui->purchaseTable->setItem(row, col, new QTableWidgetItem(""));
        }

        lastAddedRow = row;

    });

    connect(ui->pushButton_addSale, &QPushButton::clicked, this,[=](){
        int row = ui->salesTable->rowCount();
        ui->salesTable->insertRow(row);

        for(int col = 0; col < 4; col++)
        {
            ui->salesTable->setItem(row, col, new QTableWidgetItem(""));
        }

        lastAddedRow = row;
    });

    connect(ui->pushButton_savePurchase,&QPushButton::clicked,this,[=](){
        saveLastRow(ui->purchaseTable, "purchase", lastAddedRow);
        lastAddedRow = -1;

    });
    connect(ui->pushButton_saveSale,&QPushButton::clicked,this,[=](){
        saveLastRow(ui->salesTable, "sale", lastAddedRow);
        lastAddedRow = -1;
    });

    connect(ui->searchEdit, &QLineEdit::returnPressed,this, &MainWindow::searchInTable);

    connect(ui->pushButton_deleteRow,&QPushButton::clicked,this,[=](){
        deleteRecord(ui->purchaseTable, "purchase");
    });

    connect(ui->pushButton_deleteSale,&QPushButton::clicked,this,[=](){
        deleteRecord(ui->salesTable, "sale");
    });

    auto purchaseDelegate0 = new autocomplete(this);
    auto purchaseDelegate1 = new autocomplete(this);

    ui->purchaseTable->setItemDelegateForColumn(1, purchaseDelegate0);
    ui->purchaseTable->setItemDelegateForColumn(2, purchaseDelegate1);


    auto salesDelegate0 = new autocomplete(this);
    auto salesDelegate1 = new autocomplete(this);

    ui->salesTable->setItemDelegateForColumn(1, salesDelegate0);
    ui->salesTable->setItemDelegateForColumn(2, salesDelegate1);

    connect(ui->purchaseTable, &QTableWidget::cellClicked,
    this, [=](int row, int col)
    {
        if (col == 1)
            purchaseDelegate0->setWordList(getColumnWords(ui->purchaseTable, 1));

        if (col == 2)
            purchaseDelegate1->setWordList(getColumnWords(ui->purchaseTable, 2));
            qDebug()<<"clicked"<<col;
    });

    connect(ui->salesTable, &QTableWidget::cellClicked,
    this, [=](int row, int col)
    {
        if (col == 1)
            salesDelegate0->setWordList(getColumnWords(ui->salesTable, 1));

        if (col == 2)
            salesDelegate1->setWordList(getColumnWords(ui->salesTable, 2));
    });

}

MainWindow::~MainWindow()
{

    delete ui;
}
void MainWindow::avaibleItems()
{
    ui->stackedWidget->setCurrentIndex(0);

    //Table setup
    ui->stockTableWidget->setColumnCount(2);
    ui->stockTableWidget->setHorizontalHeaderLabels({"Product","Quantity"});

    ui->stockTableWidget->horizontalHeader()
        ->setSectionResizeMode(QHeaderView::Stretch);

    QFont font = ui->stockTableWidget->horizontalHeader()->font();
    font.setBold(true);
    ui->stockTableWidget->horizontalHeader()->setFont(font);

    ui->stockTableWidget->setRowCount(0);

    // DB connection
    QSqlDatabase db = QSqlDatabase::database("inventory_connection");

    if(!db.isOpen())
    {
        qDebug() << "DB not open in availableItems";
        return;
    }

    QSqlQuery query(db);

    // recreate view (to get latest data)
    query.exec("DROP VIEW IF EXISTS stock");

//    if(!query.exec(
//        "CREATE VIEW stock AS "
//        "SELECT product, SUM(p_qty) - SUM(s_qty) AS Quantity "
//        "FROM ( "
//            "SELECT LOWER(product) AS product, quantity AS p_qty, 0 AS s_qty FROM purchase "
//            "UNION ALL "
//            "SELECT LOWER(product), 0, quantity FROM sale "
//        ") "
//        "GROUP BY product"))
    if(!query.exec(
        "CREATE VIEW stock AS "
        "SELECT product, SUM(p_qty) - SUM(s_qty) AS Quantity "
        "FROM ( "
            "SELECT LOWER(product) AS product, quantity AS p_qty, 0 AS s_qty FROM purchase "
            "UNION ALL "
            "SELECT LOWER(product), 0, quantity FROM sale "
        ") "
        "GROUP BY product "
        "HAVING Quantity > 0"
    ))
    {
        qDebug() << "View Error:" << query.lastError();
        return;
    }

    // Fetch from view
    if(!query.exec("SELECT product, Quantity FROM stock"))
    {
        qDebug() << "Stock Query Error:" << query.lastError();
        return;
    }

    int row = 0;

    while(query.next())
    {
        ui->stockTableWidget->insertRow(row);

        ui->stockTableWidget->setItem(row, 0,
            new QTableWidgetItem(query.value(0).toString()));

        ui->stockTableWidget->setItem(row, 1,
            new QTableWidgetItem(query.value(1).toString()));

        row++;
    }

    qDebug() << "Stock rows loaded:" << row;
}
void MainWindow::loadPurchaseTable()
{
    ui->stackedWidget->setCurrentIndex(1);
    ui->purchaseTable->setColumnCount(4);
    ui->purchaseTable->setHorizontalHeaderLabels({"ID","Vendor","Product","Quantity"});

    ui->purchaseTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    QFont font = ui->purchaseTable->horizontalHeader()->font();
    font.setBold(true);
    ui->purchaseTable->horizontalHeader()->setFont(font);

    ui->purchaseTable->setRowCount(0);

    QSqlDatabase db = QSqlDatabase::database("inventory_connection");

       if(!db.isOpen())
       {
           qDebug() << "DB not open in loadPurchaseTable";
           return;
       }

       QSqlQuery query(db);
       query.exec("SELECT id, vendor, product, quantity FROM purchase");

    int row = 0;

    while(query.next())
    {
        ui->purchaseTable->insertRow(row);

        ui->purchaseTable->setItem(row, 0, new QTableWidgetItem(query.value(0).toString())); // ID
        ui->purchaseTable->setItem(row, 1, new QTableWidgetItem(query.value(1).toString()));
        ui->purchaseTable->setItem(row, 2, new QTableWidgetItem(query.value(2).toString()));
        ui->purchaseTable->setItem(row, 3, new QTableWidgetItem(query.value(3).toString()));

        row++;
    }

    //Hide ID column
    ui->purchaseTable->setColumnHidden(0, true);
}
void MainWindow::getSalesData()
{
    ui->stackedWidget->setCurrentIndex(2);
    ui->salesTable->setColumnCount(4);
    ui->salesTable->setHorizontalHeaderLabels({"ID","Company","Product","Quantity"});

    ui->salesTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    QFont font = ui->salesTable->horizontalHeader()->font();
    font.setBold(true);
    ui->salesTable->horizontalHeader()->setFont(font);

    ui->salesTable->setRowCount(0);

    QSqlDatabase db = QSqlDatabase::database("inventory_connection");

       if(!db.isOpen())
       {
           qDebug() << "DB not open in loadPurchaseTable";
           return;
       }

    QSqlQuery query(db);

    query.exec("SELECT id, customer, product, quantity FROM sale");

    int row = 0;

    while(query.next())
    {
        ui->salesTable->insertRow(row);

        ui->salesTable->setItem(row, 0, new QTableWidgetItem(query.value(0).toString())); // ID
        ui->salesTable->setItem(row, 1, new QTableWidgetItem(query.value(1).toString()));
        ui->salesTable->setItem(row, 2, new QTableWidgetItem(query.value(2).toString()));
        ui->salesTable->setItem(row, 3, new QTableWidgetItem(query.value(3).toString()));

        row++;
    }

    //Hide ID column
    ui->salesTable->setColumnHidden(0, true);
}

void MainWindow::searchInTable()
{
    QString text = ui->searchEdit->text();


    if(text.isEmpty())
        return;

    searchResults.clear();
    currentSearchIndex = -1;

    int index = ui->stackedWidget->currentIndex();

    // PURCHASE TABLE
    if(index == 1)
    {
        clearTableHighlight(ui->purchaseTable);

        for(int row = 0; row < ui->purchaseTable->rowCount(); row++)
        {
            for(int col = 0; col < ui->purchaseTable->columnCount(); col++)
            {
                auto item = ui->purchaseTable->item(row, col);

                if(item && item->text().contains(text, Qt::CaseInsensitive))
                {
                    searchResults.append({row, col});
                }
            }
        }
    }

    //SALES TABLE
    else if(index == 2)
    {
        clearTableHighlight(ui->salesTable);

        for(int row = 0; row < ui->salesTable->rowCount(); row++)
        {
            for(int col = 0; col < ui->salesTable->columnCount(); col++)
            {
                auto item = ui->salesTable->item(row, col);

                if(item && item->text().contains(text, Qt::CaseInsensitive))
                {
                    searchResults.append({row, col});
                }
            }
        }
    }

    // STOCK TABLE (QTableView)
    else if(index == 0)
    {
        clearTableHighlight(ui->stockTableWidget);
        for(int row = 0; row < ui->stockTableWidget->rowCount(); row++)
        {
            for(int col = 0; col < ui->stockTableWidget->columnCount(); col++)
            {
                auto item = ui->stockTableWidget->item(row, col);

                if(item && item->text().contains(text, Qt::CaseInsensitive))
                {
                    searchResults.append({row, col});
                }
            }
        }
    }

    if(searchResults.isEmpty())
    {
        QMessageBox::information(this, "Search", "Item not found");
        return;
    }

    // Go to first result
    currentSearchIndex = 0;
    highlightSearchResult();
}
void MainWindow::highlightSearchResult()
{
    if(currentSearchIndex < 0 || currentSearchIndex >= searchResults.size())
        return;

    int index = ui->stackedWidget->currentIndex();
    QPair<int,int> pair = searchResults[currentSearchIndex];

    int row = pair.first;
    int col = pair.second;

    QColor highlightColor(255, 255, 150); // soft yellow

    if(index == 1) // Purchase Table
    {
        // clear previous
        for (auto &p : searchResults)
        {
            auto oldItem = ui->purchaseTable->item(p.first, p.second);
            if (oldItem)
                oldItem->setBackground(Qt::white);
        }

        auto item = ui->purchaseTable->item(row, col);

        if(item)
        {
            item->setBackground(highlightColor);   // highlight FIRST

            ui->purchaseTable->scrollToItem(item);

            // optional: remove default selection color effect
            ui->purchaseTable->setCurrentItem(item, QItemSelectionModel::NoUpdate);
        }
    }
    else if(index == 2) // Sales Table
    {
        for (auto &p : searchResults)
        {
            auto oldItem = ui->salesTable->item(p.first, p.second);
            if (oldItem)
                oldItem->setBackground(Qt::white);
        }

        auto item = ui->salesTable->item(row, col);

        if(item)
        {
            item->setBackground(highlightColor);

            ui->salesTable->scrollToItem(item);

            ui->salesTable->setCurrentItem(item, QItemSelectionModel::NoUpdate);
        }
    }
    else if(index == 0) // Stock Table
    {
        for (auto &p : searchResults)
        {
            auto oldItem = ui->stockTableWidget->item(p.first, p.second);
            if (oldItem)
                oldItem->setBackground(Qt::white);
        }

        auto item = ui->stockTableWidget->item(row, col);

        if(item)
        {
            item->setBackground(highlightColor);

            ui->stockTableWidget->scrollToItem(item);

            ui->stockTableWidget->setCurrentItem(item, QItemSelectionModel::NoUpdate);
        }
    }
}
void MainWindow::on_downButton_clicked()
{
    if(searchResults.isEmpty())
    {
        qDebug() << "No search results";
        return;
    }

    currentSearchIndex++;

    if(currentSearchIndex >= searchResults.size())
        currentSearchIndex = 0;

    highlightSearchResult();

    qDebug() << "Current index:" << currentSearchIndex;
}
void MainWindow::on_upButton_clicked()
{
    if(searchResults.isEmpty())
        return;

    currentSearchIndex--;

    if(currentSearchIndex < 0)
        currentSearchIndex = searchResults.size() - 1;

    highlightSearchResult();
}


void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if(event->key() == Qt::Key_Down)
    {
        on_downButton_clicked();  // your existing function
    }
    else if(event->key() == Qt::Key_Up)
    {
        on_upButton_clicked();
    }

    // Call base class (important)
    QMainWindow::keyPressEvent(event);
}
bool MainWindow::initializeDb()
{
    QString dbName = "inventory_connection";
   // QString dbFilePath = "stock.db";

    QSqlDatabase db;

    if (!QSqlDatabase::contains(dbName)) {
        db = QSqlDatabase::addDatabase("QSQLITE", dbName);
    } else {
        db = QSqlDatabase::database(dbName);
    }

    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(dir); // ensure folder exists

        QString dbFilePath = dir + "/stock.db";
        db.setDatabaseName(dbFilePath);

        qDebug() << "DB Path:" << dbFilePath;


    if (!db.open()) {
        QMessageBox::critical(this, "Database Error",
            "Failed to open database:\n" + db.lastError().text());
        return false;
    }

    QSqlQuery query(db);

    // Purchase table
    query.exec("CREATE TABLE IF NOT EXISTS purchase ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT,"
               "vendor TEXT,"
               "product TEXT,"
               "quantity INTEGER)");

    // Sale table
    query.exec("CREATE TABLE IF NOT EXISTS sale ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT,"
               "customer TEXT,"
               "product TEXT,"
               "quantity INTEGER)");

    // Stock view
    query.exec("DROP VIEW IF EXISTS stock");

    query.exec(
        "CREATE VIEW stock AS "
        "SELECT product, SUM(p_qty) - SUM(s_qty) AS Quantity "
        "FROM ( "
            "SELECT LOWER(product) AS product, quantity AS p_qty, 0 AS s_qty FROM purchase "
            "UNION ALL "
            "SELECT LOWER(product), 0, quantity FROM sale "
        ") "
        "GROUP BY product"
    );

    QSqlQuery q(db);
    q.exec("SELECT * FROM stock");



    return true;
}
void MainWindow::saveLastRow(QTableWidget *table, const QString &tableName, int row)
{
    QSqlDatabase db = QSqlDatabase::database("inventory_connection");

    if(row < 0)
    {
        row = table->rowCount() - 1; // last row
    }

    if(row < 0 || !db.isOpen())
    {
       qDebug()<<"it is executing";
        return;
}

    QSqlQuery query(db);

    auto col0 = table->item(row, 1); // vendor/customer
    auto col1 = table->item(row, 2); // product
    auto col2 = table->item(row, 3); // quantity

    if(col0 && col1 && col2 &&
       !col0->text().isEmpty() &&
       !col1->text().isEmpty() &&
       !col2->text().isEmpty())
    {
        QString product = col1->text().toLower(); // normalize

        // VALIDATION for SALE
        if(tableName == "sale")
        {
            QSqlQuery checkQuery(db);

            checkQuery.prepare(
                "SELECT Quantity FROM stock WHERE LOWER(product) = ?"
            );

            checkQuery.addBindValue(product);

            if(!checkQuery.exec())
            {
                qDebug() << "Stock Check Error:" << checkQuery.lastError();
                return;
            }

            if(!checkQuery.next())
            {
                // product not found in stock
                QMessageBox::warning(this, "Invalid Sale",
                    "Product not available in stock!");

                return;
            }

            int availableQty = checkQuery.value(0).toInt();
            int enteredQty = col2->text().toInt();
            if(availableQty <= 0)
            {
                // no stock left
                QMessageBox::warning(this, "Out of Stock",
                    "No quantity available for this product!");

                return;
            }
            if(enteredQty > availableQty)
            {
                QMessageBox::warning(this, "Invalid Quantity",
                    "Entered quantity exceeds available stock!");
                return;
            }
        }

        // Insert
        QString queryStr;

        if(tableName == "purchase")
            queryStr = "INSERT INTO purchase (vendor, product, quantity) VALUES (?, ?, ?)";
        else
            queryStr = "INSERT INTO sale (customer, product, quantity) VALUES (?, ?, ?)";

        query.prepare(queryStr);
        query.addBindValue(col0->text());
        query.addBindValue(product);
        query.addBindValue(col2->text());

        if(!query.exec())
        {
            qDebug() << "Insert Error:" << query.lastError();
            return;
        }

        qDebug() << "Row inserted successfully";

        if(tableName == "purchase")
            loadPurchaseTable();
        else
            getSalesData();
    }
    else
    {
        qDebug() << "Empty fields, not inserting";
    }
}

void MainWindow::deleteRecord(QTableWidget *table, const QString &tableName)
{
    QSqlDatabase db = QSqlDatabase::database("inventory_connection");

    if(!db.isOpen())
    {
        qDebug() << "DB not open in delete";
        return;
    }

    int row = table->currentRow();

    if(row < 0)
        return;

    auto item = table->item(row, 0);

    //If no ID → just remove from UI
    if(!item || item->text().isEmpty())
    {
        table->removeRow(row);
        return;
    }

    int id = item->text().toInt();

    QSqlQuery query(db);

    QString queryStr;


    if(tableName == "purchase")
        queryStr = "DELETE FROM purchase WHERE id=?";
    else
        queryStr = "DELETE FROM sale WHERE id=?";

    query.prepare(queryStr);
    query.addBindValue(id);

    if(!query.exec())
    {
        qDebug() << "Delete Error:" << query.lastError();
        return;
    }

    table->removeRow(row);

    // Refresh
    if(tableName == "purchase")
        loadPurchaseTable();
    if(tableName == "sale")
        getSalesData();


    qDebug() << "Deleted ID:" << id;
}
QStringList MainWindow::getColumnWords(QTableWidget *table, int column)
{
    QSet<QString> set;

    for (int i = 0; i < table->rowCount(); i++)
    {
        auto item = table->item(i, column);
        if (item && !item->text().isEmpty())
            set.insert(item->text());
    }

    return set.values();
}
void MainWindow::clearTableHighlight(QTableWidget *table)
{
    for(int r = 0; r < table->rowCount(); r++)
    {
        for(int c = 0; c < table->columnCount(); c++)
        {
            auto item = table->item(r, c);
            if(item)
                item->setBackground(Qt::white);
        }
    }
}
