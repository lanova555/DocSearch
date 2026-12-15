#include <QDialog>
#include "MainWindow.h"
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QListWidget>
#include <QTextBrowser>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QRegularExpression>
#include <iomanip>
#include <sstream>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent),
      pages(nullptr),
      searchInput(nullptr),
      searchButton(nullptr),
      resultsList(nullptr),
      documentsList(nullptr),
      deleteButton(nullptr),
      documentPreview(nullptr),
      statusLabel(nullptr),
      documentCountValue(nullptr),
      uniqueWordsValue(nullptr),
      postingsCountValue(nullptr) {

    setupInterface();
    applyStyles();
}

void MainWindow::setupInterface() {
    setWindowTitle("DocSearch");
    resize(1150, 750);
    setMinimumSize(900, 600);

    QWidget* central = new QWidget(this);
    setCentralWidget(central);

    QHBoxLayout* mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Боковая панель.
    QWidget* sidebar = new QWidget;
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(220);

    QVBoxLayout* sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(18, 25, 18, 20);
    sideLayout->setSpacing(12);

    QLabel* logo = new QLabel("DocSearch");
    logo->setObjectName("logo");

    QLabel* subtitle = new QLabel("Document search system");
    subtitle->setObjectName("subtitle");

    sideLayout->addWidget(logo);
    sideLayout->addWidget(subtitle);
    sideLayout->addSpacing(30);

    QPushButton* searchPageButton =
        new QPushButton("Поиск");

    QPushButton* documentsPageButton =
        new QPushButton("Документы");

    QPushButton* statisticsPageButton =
        new QPushButton("Статистика");

    for (QPushButton* button : {
        searchPageButton,
        documentsPageButton,
        statisticsPageButton
    }) {
        button->setObjectName("navigationButton");
        button->setMinimumHeight(44);
        sideLayout->addWidget(button);
    }

    sideLayout->addStretch();

    QLabel* version = new QLabel("DocSearch v1.0");
    version->setObjectName("subtitle");
    sideLayout->addWidget(version);

    // Основная рабочая область.
    QWidget* content = new QWidget;

    QVBoxLayout* contentLayout =
        new QVBoxLayout(content);

    contentLayout->setContentsMargins(30, 25, 30, 25);

    pages = new QStackedWidget;

    pages->addWidget(createSearchPage());
    pages->addWidget(createDocumentsPage());
    pages->addWidget(createStatisticsPage());

    contentLayout->addWidget(pages);

    mainLayout->addWidget(sidebar);
    mainLayout->addWidget(content);

    // Переключение страниц.
    connect(searchPageButton, &QPushButton::clicked,
            this, [this]() {
        pages->setCurrentIndex(0);
    });

    connect(documentsPageButton, &QPushButton::clicked,
        this, [this]() {
        pages->setCurrentIndex(1);
        loadDocuments();
    });

    connect(statisticsPageButton, &QPushButton::clicked,
        this, [this]() {
        pages->setCurrentIndex(2);
        loadStatistics();
    });
}

QWidget* MainWindow::createSearchPage() {
    QWidget* page = new QWidget;

    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setSpacing(18);

    QLabel* title = new QLabel("Поиск документов");
    title->setObjectName("pageTitle");

    QLabel* description = new QLabel(
        "Найдите нужную информацию среди проиндексированных документов"
    );

    description->setObjectName("subtitle");

    QHBoxLayout* searchLayout = new QHBoxLayout;

    searchInput = new QLineEdit;
    searchInput->setPlaceholderText(
        "Введите поисковый запрос..."
    );
    searchInput->setMinimumHeight(46);

    searchButton = new QPushButton("Найти");
    searchButton->setMinimumSize(110, 46);
    searchButton->setObjectName("primaryButton");

    searchLayout->addWidget(searchInput);
    searchLayout->addWidget(searchButton);

    resultsList = new QListWidget;
    resultsList->setMinimumWidth(280);

    documentPreview = new QTextBrowser;
    documentPreview->setPlaceholderText(
        "Выберите результат, чтобы посмотреть содержимое документа."
    );

    QHBoxLayout* resultsLayout = new QHBoxLayout;
    resultsLayout->setSpacing(15);

    resultsLayout->addWidget(resultsList, 1);
    resultsLayout->addWidget(documentPreview, 2);

    statusLabel = new QLabel("Готово к поиску");
    statusLabel->setObjectName("subtitle");

    layout->addWidget(title);
    layout->addWidget(description);
    layout->addLayout(searchLayout);
    layout->addLayout(resultsLayout, 1);
    layout->addWidget(statusLabel);

    // Запуск поиска по кнопке или клавише Enter.
    connect(searchButton, &QPushButton::clicked,
            this, [this]() {
        performSearch();
    });

    connect(searchInput, &QLineEdit::returnPressed,
            this, [this]() {
        performSearch();
    });

    // Открытие выбранного результата.
    connect(resultsList, &QListWidget::currentRowChanged,
            this, [this](int row) {
        showSelectedDocument(row);
    });

    return page;
}



QWidget* MainWindow::createDocumentsPage() {
    QWidget* page = new QWidget;

    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setSpacing(18);

    QLabel* title = new QLabel("Документы");
    title->setObjectName("pageTitle");

    QLabel* description = new QLabel(
        "Управление документами, сохранёнными в поисковой базе"
    );
    description->setObjectName("subtitle");

    QPushButton* indexButton =
        new QPushButton("Индексировать документы");

    indexButton->setObjectName("primaryButton");
    indexButton->setMinimumHeight(44);

    documentsList = new QListWidget;

    deleteButton = new QPushButton("Удалить выбранный документ");
    deleteButton->setMinimumHeight(42);

    layout->addWidget(title);
    layout->addWidget(description);
    layout->addWidget(indexButton);
    layout->addWidget(documentsList, 1);
    layout->addWidget(deleteButton);

    connect(indexButton, &QPushButton::clicked,
            this, [this]() {
        performIndexing();
    });

    connect(deleteButton, &QPushButton::clicked,
            this, [this]() {
        deleteSelectedDocument();
    });

    // Открытие документа двойным щелчком.
    connect(documentsList, &QListWidget::itemDoubleClicked,
            this, [this](QListWidgetItem* item) {

        int documentId = item->data(Qt::UserRole).toInt();

        try {
            std::vector<StoredDocument> documents =
                service.getAllDocuments();

            // Ищем выбранный документ по ID.
            for (const auto& document : documents) {
                if (document.id == documentId) {

                    QDialog dialog(this);
                    dialog.setWindowTitle(
                        QString::fromUtf8(document.filename.c_str())
                    );
                    dialog.resize(750, 550);

                    QVBoxLayout* dialogLayout =
                        new QVBoxLayout(&dialog);

                    QLabel* documentTitle = new QLabel(
                        QString::fromUtf8(document.filename.c_str())
                    );
                    documentTitle->setObjectName("pageTitle");

                    QTextBrowser* contentViewer =
                        new QTextBrowser(&dialog);

                    contentViewer->setPlainText(
                        QString::fromUtf8(
                            document.content.c_str()
                        )
                    );

                    dialogLayout->addWidget(documentTitle);
                    dialogLayout->addWidget(contentViewer);

                    dialog.exec();
                    return;
                }
            }

            QMessageBox::warning(
                this,
                "Документ не найден",
                "Не удалось найти выбранный документ в базе."
            );
        }
        catch (const std::exception& error) {
            QMessageBox::warning(
                this,
                "Ошибка",
                QString("Не удалось открыть документ: %1")
                    .arg(error.what())
            );
        }
    });

    return page;
}





QWidget* MainWindow::createStatisticsPage() {
    QWidget* page = new QWidget;

    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setSpacing(18);

    QLabel* title = new QLabel("Статистика");
    title->setObjectName("pageTitle");

    QLabel* description = new QLabel(
        "Информация о текущей поисковой базе"
    );
    description->setObjectName("subtitle");

    // Горизонтальное расположение карточек.
    QHBoxLayout* cardsLayout = new QHBoxLayout;
    cardsLayout->setSpacing(18);

    // Создаёт карточку с названием и значением.
    auto createCard = [](const QString& name,
                         const QString& explanation,
                         QLabel*& valueLabel) {

        QWidget* card = new QWidget;
        card->setObjectName("statisticsCard");

        QVBoxLayout* cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(20, 25, 20, 25);
        cardLayout->setSpacing(12);

        QLabel* nameLabel = new QLabel(name);
        nameLabel->setAlignment(Qt::AlignCenter);

        QLabel* value = new QLabel("—");
        value->setObjectName("statisticsValue");
        value->setAlignment(Qt::AlignCenter);

        QLabel* explanationLabel = new QLabel(explanation);
        explanationLabel->setObjectName("subtitle");
        explanationLabel->setAlignment(Qt::AlignCenter);
        explanationLabel->setWordWrap(true);

        cardLayout->addWidget(nameLabel);
        cardLayout->addWidget(value);
        cardLayout->addWidget(explanationLabel);

        valueLabel = value;

        return card;
    };

    cardsLayout->addWidget(
        createCard(
            "Документы",
            "Количество документов в базе",
            documentCountValue
        )
    );

    cardsLayout->addWidget(
        createCard(
            "Уникальные слова",
            "Размер словаря поискового индекса",
            uniqueWordsValue
        )
    );

    cardsLayout->addWidget(
        createCard(
            "Записи индекса",
            "Количество связей слов с документами",
            postingsCountValue
        )
    );

    layout->addWidget(title);
    layout->addWidget(description);
    layout->addLayout(cardsLayout);
    layout->addStretch();

    return page;
}




void MainWindow::loadStatistics() {
    try {
        DatabaseStatistics statistics = service.getStatistics();

        documentCountValue->setText(
            QString::number(statistics.documentCount)
        );

        uniqueWordsValue->setText(
            QString::number(statistics.uniqueWordCount)
        );

        postingsCountValue->setText(
            QString::number(statistics.postingCount)
        );
    }
    catch (const std::exception& error) {
        documentCountValue->setText("—");
        uniqueWordsValue->setText("—");
        postingsCountValue->setText("—");

        QMessageBox::warning(
            this,
            "Ошибка",
            QString("Не удалось загрузить статистику: %1")
                .arg(error.what())
        );
    }
}


void MainWindow::loadDocuments() {
    documentsList->clear();

    std::vector<StoredDocument> documents =
        service.getAllDocuments();

    for (const auto& document : documents) {
        QString itemText =
            QString("ID: %1 | %2")
                .arg(document.id)
                .arg(QString::fromUtf8(
                    document.filename.c_str()
                ));

        QListWidgetItem* item =
            new QListWidgetItem(itemText);

        item->setData(Qt::UserRole, document.id);

        documentsList->addItem(item);
    }
}


// Выполняет поиск через DocSearchService.
void MainWindow::performSearch() {
    QString query = searchInput->text().trimmed();

    if (query.isEmpty()) {
        QMessageBox::warning(
            this,
            "Пустой запрос",
            "Введите слово или фразу для поиска."
        );
        return;
    }

    try {
        currentResults.clear();
        resultsList->clear();
        documentPreview->clear();

        currentResults = service.search(
            query.toUtf8().toStdString()
        );

        if (currentResults.empty()) {
            statusLabel->setText(
                "По запросу ничего не найдено."
            );
            return;
        }

        for (const auto& result : currentResults) {
            std::ostringstream text;

            text << result.filename
                 << "\nРелевантность: "
                 << std::fixed
                 << std::setprecision(2)
                 << result.relevance
                 << "%";

            QListWidgetItem* item =
                new QListWidgetItem(
                    QString::fromUtf8(text.str().c_str())
                );

            resultsList->addItem(item);
        }

        statusLabel->setText(
            QString("Найдено документов: %1")
                .arg(currentResults.size())
        );

        resultsList->setCurrentRow(0);
    }
    catch (const std::exception& error) {
        QMessageBox::critical(
            this,
            "Ошибка поиска",
            QString::fromUtf8(error.what())
        );
    }
}

// Отображает содержимое выбранного документа.

void MainWindow::showSelectedDocument(int row) {
    if (row < 0 ||
        row >= static_cast<int>(currentResults.size())) {
        return;
    }

    const SearchResult& result = currentResults[row];

    QString filename = QString::fromUtf8(
        result.filename.c_str()
    );

    QString content = QString::fromUtf8(
        result.content.data(),
        static_cast<qsizetype>(result.content.size())
    );

    // Экранируем HTML, чтобы содержимое документа
    // отображалось как обычный текст.
    QString highlightedContent = content.toHtmlEscaped();

    // Подсвечиваем найденные слова.
    for (const std::string& word : result.matched_words) {
        QString searchWord = QString::fromUtf8(word.c_str());

        if (searchWord.isEmpty()) {
            continue;
        }

        QRegularExpression expression(
            QRegularExpression::escape(searchWord),
            QRegularExpression::CaseInsensitiveOption
        );

        // Идём с конца текста, чтобы позиции совпадений
        // не менялись после добавления HTML-разметки.
        QRegularExpressionMatchIterator matches =
            expression.globalMatch(highlightedContent);

        QList<QPair<int, int>> positions;

        while (matches.hasNext()) {
            QRegularExpressionMatch match = matches.next();

            positions.append({
                match.capturedStart(),
                match.capturedLength()
            });
        }

        for (auto it = positions.crbegin();
             it != positions.crend(); ++it) {

            QString matchedText =
                highlightedContent.mid(it->first, it->second);

            highlightedContent.replace(
                it->first,
                it->second,
                "<span style='background-color: #2563EB; "
                "color: white; font-weight: bold; "
                "border-radius: 3px;'>" +
                matchedText +
                "</span>"
            );
        }
    }

    // Сохраняем переносы строк исходного документа.
    highlightedContent.replace("\n", "<br>");

    QString html =
        "<html><body style='"
        "background-color: #172338;"
        "color: #E5EDF9;"
        "font-family: Segoe UI;"
        "font-size: 14px;'>"
        "<h2 style='color: #60A5FA;'>Документ: " +
        filename.toHtmlEscaped() +
        "</h2><hr style='border: 1px solid #304766;'>"
        + highlightedContent +
        "</body></html>";

    documentPreview->setHtml(html);
}



void MainWindow::performIndexing() {
    try {
        IndexingReport report = service.indexDocuments();

        QMessageBox::information(
            this,
            "Индексация завершена",
            QString("Документы успешно проиндексированы!\n\n"
                    "Количество документов: %1\n"
                    "Уникальных слов: %2")
                .arg(report.documentCount)
                .arg(report.uniqueWordCount)
        );

        // Обновляем список документов.
        loadDocuments();
    }
    catch (const std::exception& error) {
        QMessageBox::critical(
            this,
            "Ошибка индексации",
            QString::fromUtf8(error.what())
        );
    }
}


void MainWindow::deleteSelectedDocument() {
    QListWidgetItem* item = documentsList->currentItem();

    if (item == nullptr) {
        QMessageBox::warning(
            this,
            "Документ не выбран",
            "Сначала выберите документ из списка."
        );
        return;
    }

    int documentId = item->data(Qt::UserRole).toInt();

    QString filename = item->text();

    QMessageBox::StandardButton answer =
        QMessageBox::question(
            this,
            "Подтверждение удаления",
            "Вы действительно хотите удалить документ?\n\n" +
                filename,
            QMessageBox::Yes | QMessageBox::No
        );

    if (answer != QMessageBox::Yes) {
        return;
    }

    try {
        bool deleted = service.deleteDocument(documentId);

        if (deleted) {
            loadDocuments();

            QMessageBox::information(
                this,
                "Удаление",
                "Документ успешно удалён."
            );
        }
        else {
            QMessageBox::warning(
                this,
                "Ошибка",
                "Документ не найден в базе данных."
            );
        }
    }
    catch (const std::exception& error) {
        QMessageBox::critical(
            this,
            "Ошибка удаления",
            QString::fromUtf8(error.what())
        );
    }
}



// Настройки оформления.
void MainWindow::applyStyles() {
    setStyleSheet(R"(
        QMainWindow {
            background-color: #101827;
        }

        QWidget {
            color: #E5EDF9;
            font-family: "Segoe UI";
            font-size: 10pt;
        }

        QWidget#sidebar {
            background-color: #0B1424;
        }

        QLabel#logo {
            color: #FFFFFF;
            font-size: 23pt;
            font-weight: bold;
        }

        QLabel#pageTitle {
            color: #F1F5FC;
            font-size: 22pt;
            font-weight: bold;
        }

        QLabel#subtitle {
            color: #91A4C0;
            font-size: 9pt;
        }

        QPushButton {
            background-color: #1D2B42;
            color: #DCE8F8;
            border: 1px solid #2B3D59;
            border-radius: 8px;
            padding: 10px 15px;
        }

        QPushButton:hover {
            background-color: #293E5E;
            border-color: #4B8FE8;
        }

        QPushButton#navigationButton {
            text-align: left;
            padding-left: 15px;
            border: none;
            background-color: transparent;
        }

        QPushButton#navigationButton:hover {
            background-color: #1B2B43;
        }

        QPushButton#primaryButton {
            background-color: #2563EB;
            color: white;
            border: none;
            font-weight: bold;
        }

        QPushButton#primaryButton:hover {
            background-color: #3478F6;
        }

        QLineEdit {
            background-color: #1B293E;
            border: 1px solid #30435F;
            border-radius: 8px;
            padding: 10px;
            color: #FFFFFF;
        }

        QLineEdit:focus {
            border-color: #438CF0;
        }

        QListWidget, QTextBrowser {
            background-color: #172338;
            border: 1px solid #293B57;
            border-radius: 9px;
            padding: 8px;
        }

        QListWidget::item {
            padding: 12px;
            border-radius: 6px;
        }

        QListWidget::item:selected {
            background-color: #244A7C;
        }

        QLabel#statisticsValue {
            color: #60A5FA;
            font-size: 36px;
            font-weight: bold;
            padding: 8px;
        }

        QWidget#statisticsCard {
            background-color: #1D304B;
            border: 1px solid #304766;
            border-radius: 12px;
        }
    )");
}
