#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QTextEdit>
#include <QAction>
#include <QMenu>
#include <QString>


class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void newFile();
    void open();
    bool save();
    bool saveAs();
    void runParser();
    void about();
    void documentWasModified();
    void openHelpPage(const QString& htmlFileName);

private:
    void createActions();
    void createMenus();
    void createToolBars();
    void createStatusBar();
    bool maybeSave();
    void loadFile(const QString &fileName);
    bool saveFile(const QString &fileName);
    void setCurrentFile(const QString &fileName);
    QString strippedName(const QString &fullFileName);
    QAction* createHelpAction(const QString& text, const QString& htmlFileName, QMenu* parentMenu);

    const QString helpDirectory = "help";

    QTextEdit *mainEditor;
    QTextEdit *errorWindow;

    QString currentFile;

    QAction *newAct;
    QAction *openAct;
    QAction *saveAct;
    QAction *saveAsAct;
    QAction *exitAct;
    QAction *cutAct;
    QAction *copyAct;
    QAction *pasteAct;
    QAction *undoAct;
    QAction *redoAct;
    QAction *deleteAct;
    QAction *selectAllAct;
    QAction *runAct;
    QAction *aboutAct;
    QAction *helpAct;

    QMenu *fileMenu;
    QMenu *editMenu;
    QMenu *textMenu;
    QMenu *runMenu;
    QMenu *helpMenu;
};

#endif // MAIN_WINDOW_H
