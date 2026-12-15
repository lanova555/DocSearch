#ifndef CONSOLE_UI_H
#define CONSOLE_UI_H

class ConsoleUI {
public:
    void run();

private:
    void showMenu();

    void indexDocuments();
    void searchDocuments();

    void showAllDocuments();
    void deleteDocument();
    void showStatistics();
};

#endif