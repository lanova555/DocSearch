
#pragma once

#include "DocSearchService.h"

#include <QMainWindow>

class QLineEdit;
class QPushButton;
class QListWidget;
class QTextBrowser;
class QLabel;
class QStackedWidget;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    QWidget* createSearchPage();
    QWidget* createDocumentsPage();
    QWidget* createStatisticsPage();
    QPushButton* deleteButton;

    void deleteSelectedDocument();
    void loadDocuments();
    void loadStatistics();
    void performIndexing();
    void setupInterface();
    void applyStyles();

    // Выполняет поиск по введённому запросу.
    void performSearch();

    // Показывает содержимое выбранного документа.
    void showSelectedDocument(int row);

    DocSearchService service;
    QListWidget* documentsList;
    QStackedWidget* pages;

    QLineEdit* searchInput;
    QPushButton* searchButton;

    QListWidget* resultsList;
    QTextBrowser* documentPreview;

    QLabel* statusLabel;
    QLabel* documentCountValue;
    QLabel* uniqueWordsValue;
    QLabel* postingsCountValue;

    std::vector<SearchResult> currentResults;
};
