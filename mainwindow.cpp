#include "mainwindow.h"
#include "syntac_analizer.h"
#include "tokenizer.h"
#include <QApplication>
#include <QFileDialog>
#include <QMessageBox>
#include <QTextStream>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QUrl>
#include <QCoreApplication>
#include <QDir>
#include <QMessageBox>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QSplitter>
#include <QIcon>
#include <QFileInfo>
#include <QStyle>
#include <QString>


QString formatError(const SyntaxError& error, bool isLexical, bool createLink = false) {
    QString errorType = isLexical ? "Лексическая" : "Синтаксическая";
    QString message = QString::fromStdString(error.message).toHtmlEscaped();
    QString foundTokenStr;
    if (error.foundType != TokenType::Unknown) {
        foundTokenStr = QString(" (Обнаружен: %1")
                            .arg(QString::fromStdString(TokenTypeToString(error.foundType)));
        if (!error.foundValue.empty() ) {
            foundTokenStr += QString(" '%1'").arg(QString::fromStdString(error.foundValue).toHtmlEscaped());
        }
        foundTokenStr += ")";
    }

    QString baseErrorString = QString("%1 ошибка [%2:%3]: %4%5")
                                  .arg(errorType)
                                  .arg(error.line)
                                  .arg(error.column)
                                  .arg(message)
                                  .arg(foundTokenStr);

    if (createLink) {
        QUrl linkUrl;
        linkUrl.setScheme("error");
        linkUrl.setPath(QString("/%1/%2").arg(error.position).arg(error.length));
        return QString("<a href=\"%1\">%2</a>")
            .arg(linkUrl.toString(QUrl::FullyEncoded).toHtmlEscaped(),
                 baseErrorString);
    } else {
        return baseErrorString;
    }
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    QSplitter *splitter = new QSplitter(Qt::Vertical, this);

    mainEditor = new QTextEdit;
    mainEditor->setPlaceholderText("Введите конструкцию Scanner... тут");
    mainEditor->document()->setModified(false);


    errorWindow = new QTextEdit;
    errorWindow->setPlaceholderText("Результат парсинга будет здесь...");
    errorWindow->setReadOnly(true);


    splitter->addWidget(mainEditor);
    splitter->addWidget(errorWindow);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 1);


    setCentralWidget(splitter);

    createActions();
    createMenus();
    createToolBars();
    createStatusBar();

    setWindowTitle("Редактор с парсером Scanner");
    resize(700, 550);
}

MainWindow::~MainWindow() {}

void MainWindow::createActions()
{
    newAct = new QAction(QIcon::fromTheme("document-new", style()->standardIcon(QStyle::SP_FileIcon)),
                         tr("&Создать"), this);
    newAct->setShortcut(QKeySequence::New);
    connect(newAct, &QAction::triggered, this, &MainWindow::newFile);

    openAct = new QAction(QIcon::fromTheme("document-open", style()->standardIcon(QStyle::SP_DialogOpenButton)),
                          tr("&Открыть..."), this);
    openAct->setShortcut(QKeySequence::Open);
    connect(openAct, &QAction::triggered, this, &MainWindow::open);

    saveAct = new QAction(QIcon::fromTheme("document-save", style()->standardIcon(QStyle::SP_DialogSaveButton)),
                          tr("&Сохранить"), this);
    saveAct->setShortcut(QKeySequence::Save);
    connect(saveAct, &QAction::triggered, this, &MainWindow::save);

    saveAsAct = new QAction(QIcon::fromTheme("document-save-as", style()->standardIcon(QStyle::SP_DialogSaveButton)),
                            tr("Сохранить &как..."), this);
    saveAsAct->setShortcut(QKeySequence::SaveAs);
    connect(saveAsAct, &QAction::triggered, this, &MainWindow::saveAs);

    exitAct = new QAction(QIcon::fromTheme("application-exit", style()->standardIcon(QStyle::SP_DialogCloseButton)),
                          tr("В&ыход"), this);
    exitAct->setShortcut(QKeySequence::Quit);
    connect(exitAct, &QAction::triggered, this, &QApplication::quit);

    cutAct = new QAction(QIcon::fromTheme("edit-cut", QIcon(":/icons/cut.png")),
                         tr("Вы&резать"), this);
    cutAct->setShortcut(QKeySequence::Cut);
    connect(cutAct, &QAction::triggered, mainEditor, &QTextEdit::cut);

    copyAct = new QAction(QIcon::fromTheme("edit-copy", QIcon(":/icons/copy.png")),
                          tr("&Копировать"), this);
    copyAct->setShortcut(QKeySequence::Copy);
    connect(copyAct, &QAction::triggered, mainEditor, &QTextEdit::copy);

    pasteAct = new QAction(QIcon::fromTheme("edit-paste", QIcon(":/icons/paste.png")),
                           tr("&Вставить"), this);
    pasteAct->setShortcut(QKeySequence::Paste);
    connect(pasteAct, &QAction::triggered, mainEditor, &QTextEdit::paste);

    undoAct = new QAction(QIcon::fromTheme("edit-undo", style()->standardIcon(QStyle::SP_ArrowBack)),
                          tr("&Отменить"), this);
    undoAct->setShortcut(QKeySequence::Undo);
    connect(undoAct, &QAction::triggered, mainEditor, &QTextEdit::undo);

    redoAct = new QAction(QIcon::fromTheme("edit-redo", style()->standardIcon(QStyle::SP_ArrowForward)),
                          tr("П&овторить"), this);
    redoAct->setShortcut(QKeySequence::Redo);
    connect(redoAct, &QAction::triggered, mainEditor, &QTextEdit::redo);

    deleteAct = new QAction(QIcon::fromTheme("edit-delete", style()->standardIcon(QStyle::SP_TrashIcon)),
                            tr("&Удалить"), this);
    deleteAct->setShortcut(QKeySequence::Delete);
    connect(deleteAct, &QAction::triggered, [this]() { mainEditor->textCursor().removeSelectedText(); });

    selectAllAct = new QAction(QIcon::fromTheme("edit-select-all",
                                                style()->standardIcon(QStyle::SP_FileDialogDetailedView)),
                               tr("Выделить &все"), this);
    selectAllAct->setShortcut(QKeySequence::SelectAll);
    connect(selectAllAct, &QAction::triggered, mainEditor, &QTextEdit::selectAll);

    runAct = new QAction(QIcon::fromTheme("system-run", style()->standardIcon(QStyle::SP_MediaPlay)),
                         tr("&Пуск (Парсер)"), this);
    connect(runAct, &QAction::triggered, this, &MainWindow::runParser);
    aboutAct = new QAction(QIcon::fromTheme("help-about", style()->standardIcon(QStyle::SP_MessageBoxInformation)),
                           tr("&О программе"), this);
    connect(aboutAct, &QAction::triggered, this, &MainWindow::about);

}
void MainWindow::createMenus()
{
    fileMenu = menuBar()->addMenu(tr("&Файл"));
    fileMenu->addAction(newAct);
    fileMenu->addAction(openAct);
    fileMenu->addAction(saveAct);
    fileMenu->addAction(saveAsAct);
    fileMenu->addSeparator();
    fileMenu->addAction(exitAct);
    editMenu = menuBar()->addMenu(tr("&Правка"));
    editMenu->addAction(undoAct);
    editMenu->addAction(redoAct);
    editMenu->addSeparator();
    editMenu->addAction(cutAct);
    editMenu->addAction(copyAct);
    editMenu->addAction(pasteAct);
    editMenu->addAction(deleteAct);
    editMenu->addSeparator();
    editMenu->addAction(selectAllAct);
    textMenu = menuBar()->addMenu(tr("&Текст"));
    textMenu->addAction(createHelpAction("Постановка задачи", "task_description.html", textMenu));
    textMenu->addAction(createHelpAction("Грамматика", "grammar.html", textMenu));
    textMenu->addAction(createHelpAction("Классификация грамматики", "grammar_classification.html", textMenu));
    textMenu->addAction(createHelpAction("Метод анализа", "analysis_method.html", textMenu));
    textMenu->addAction(createHelpAction("Диагностика и нейтрализация ошибок", "error_handling.html", textMenu));
    textMenu->addAction(createHelpAction("Тестовый пример", "test_example.html", textMenu));
    textMenu->addAction(createHelpAction("Список литературы", "references.html", textMenu));
    textMenu->addAction(createHelpAction("Исходный код программы", "source_code.html", textMenu));
    runMenu = menuBar()->addMenu(tr("&Пуск"));
    runMenu->addAction(runAct);
    helpMenu = menuBar()->addMenu(tr("&Справка"));
    helpMenu->addAction(createHelpAction("Вызов справки", "help.html", helpMenu));
    helpMenu->addAction(aboutAct);
}

void MainWindow::createToolBars() {
    QToolBar *fileToolBar = addToolBar(tr("Файл"));
    fileToolBar->addAction(newAct);
    fileToolBar->addAction(openAct);
    fileToolBar->addAction(saveAct);
    QToolBar *editToolBar = addToolBar(tr("Правка"));
    editToolBar->addAction(undoAct);
    editToolBar->addAction(redoAct);
    editToolBar->addSeparator();
    editToolBar->addAction(cutAct);
    editToolBar->addAction(copyAct);
    editToolBar->addAction(pasteAct);
    QToolBar *runToolBar = addToolBar(tr("Пуск"));
    runToolBar->addAction(runAct);
}

void MainWindow::createStatusBar()
{
    statusBar()->showMessage(tr("Готово"));
}

void MainWindow::newFile()
{
    if (maybeSave()) {
        mainEditor->clear();
        setCurrentFile(QString());
    }
}

void MainWindow::open()
{
    if (maybeSave()) {
        QString fileName = QFileDialog::getOpenFileName(this, tr("Открыть файл")); // Добавили заголовок
        if (!fileName.isEmpty())
            loadFile(fileName);
    }
}

bool MainWindow::save()
{
    if (currentFile.isEmpty()) {
        return saveAs();
    } else {
        return saveFile(currentFile);
    }
}

bool MainWindow::saveAs()
{
    QString fileName = QFileDialog::getSaveFileName(this, tr("Сохранить файл как")); // Добавили заголовок
    if (fileName.isEmpty())
        return false;
    return saveFile(fileName);
}

void MainWindow::runParser()
{
    mainEditor->setExtraSelections({});

    QString inputText = mainEditor->toPlainText();
    std::string inputStdString = inputText.toStdString();

    if (inputStdString.empty()) {
        errorWindow->setHtml("<font color='orange'>Поле ввода пусто.</font>");
        return;
    }

    errorWindow->clear();

    try {
        Tokenizer tokenizer(inputStdString);
        std::vector<LexicalToken> tokens = tokenizer.Tokenize();
        const std::vector<SyntaxError>& lexicalErrors = tokenizer.GetErrors();

        SyntaxAnalyzer syntaxAnalyzer;
        syntaxAnalyzer.Parse(tokens);
        const std::vector<SyntaxError>& syntaxErrors = syntaxAnalyzer.GetErrors();
        // ---

        QStringList allFormattedErrors;

        for (const auto& err : lexicalErrors) {
            allFormattedErrors.push_back(formatError(err, true, true));
        }

        for (const auto& err : syntaxErrors) {
            allFormattedErrors.push_back(formatError(err, false, true));
        }

        if (allFormattedErrors.empty()) {
            errorWindow->setHtml("<font color='green'><b>Анализ успешно завершен.</b></font>");
        } else {
            QString errorsHtml = "<font color='red'><b>Обнаружены ошибки:</b><br>";
            errorsHtml += allFormattedErrors.join("<br>");
            errorsHtml += "</font>";
            errorWindow->setHtml(errorsHtml);
        }

    } catch (const std::exception& e) {
        QString criticalErrorHtml = "<font color='purple'><b>Критическая внутренняя ошибка C++:</b><br>";
        criticalErrorHtml += QString::fromUtf8(e.what()).toHtmlEscaped();
        criticalErrorHtml += "</font>";
        errorWindow->setHtml(criticalErrorHtml);

    } catch (...) {
        errorWindow->setHtml("<font color='purple'><b>Произошла неизвестная критическая ошибка при анализе.</b></font>");
    }
}

void MainWindow::about()
{
    QMessageBox::about(this, tr("О программе"),
                       tr("<b>Редактор с парсером Scanner</b><br>"
                          "Программа для проверки синтаксиса конструкции "
                          "инициализации Scanner в Java."
                          "Разработал: Волошин Ростислав"));
}

void MainWindow::documentWasModified()
{
    setWindowModified(mainEditor->document()->isModified());
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave()) {
        event->accept();
    } else {
        event->ignore();
    }
}

bool MainWindow::maybeSave()
{
    if (!mainEditor->document()->isModified())
        return true;
    const QMessageBox::StandardButton ret
        = QMessageBox::warning(this, tr("Редактор с парсером Scanner"),
                               tr("Документ был изменен.\n"
                                  "Сохранить изменения?"),
                               QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);
    switch (ret) {
    case QMessageBox::Save:
        return save();
    case QMessageBox::Cancel:
        return false;
    default:
        break;
    }
    return true;
}

void MainWindow::loadFile(const QString &fileName)
{
    QFile file(fileName);
    if (!file.open(QFile::ReadOnly | QFile::Text)) {
        QMessageBox::warning(this, tr("Редактор с парсером Scanner"),
                             tr("Не удалось открыть файл %1:\n%2.")
                                 .arg(QDir::toNativeSeparators(fileName), file.errorString()));
        return;
    }
    QTextStream in(&file);
    QApplication::setOverrideCursor(Qt::WaitCursor);
    mainEditor->setPlainText(in.readAll());
    QApplication::restoreOverrideCursor();
    setCurrentFile(fileName);
    statusBar()->showMessage(tr("Файл загружен"), 2000);
    errorWindow->clear();
}

bool MainWindow::saveFile(const QString &fileName)
{
    QFile file(fileName);
    if (!file.open(QFile::WriteOnly | QFile::Text)) {
        QMessageBox::warning(this, tr("Редактор с парсером Scanner"),
                             tr("Не удалось сохранить файл %1:\n%2.")
                                 .arg(QDir::toNativeSeparators(fileName), file.errorString()));
        return false;
    }
    QTextStream out(&file);
    QApplication::setOverrideCursor(Qt::WaitCursor);
    out << mainEditor->toPlainText();
    QApplication::restoreOverrideCursor();
    setCurrentFile(fileName);
    statusBar()->showMessage(tr("Файл сохранен"), 2000);
    return true;
}

void MainWindow::setCurrentFile(const QString &fileName)
{
    currentFile = fileName;
    mainEditor->document()->setModified(false);
    setWindowModified(false);
    QString shownName = currentFile;
    if (currentFile.isEmpty())
        shownName = "scanner_code.txt";
    setWindowFilePath(shownName);
}

QString MainWindow::strippedName(const QString &fullFileName)
{
    return QFileInfo(fullFileName).fileName();
}

QAction* MainWindow::createHelpAction(const QString& text, const QString& htmlFileName, QMenu* parentMenu)
{
    QAction* action = new QAction(tr(text.toUtf8()), parentMenu);

    connect(action, &QAction::triggered, this, [this, htmlFileName]() {
        openHelpPage(htmlFileName);
    });

    return action;
}

void MainWindow::openHelpPage(const QString& htmlFileName)
{
    QString appDir = QCoreApplication::applicationDirPath();

    QString filePath = QDir(appDir).filePath(helpDirectory + "/" + htmlFileName);

    if (!QFile::exists(filePath)) {
        QMessageBox::warning(this, tr("Ошибка справки"),
                             tr("Не удалось найти файл справки:\n%1").arg(filePath));
        return;
    }

    QUrl fileUrl = QUrl::fromLocalFile(filePath);
    bool success = QDesktopServices::openUrl(fileUrl);

    if (!success) {
        QMessageBox::warning(this, tr("Ошибка справки"),
                             tr("Не удалось открыть файл справки:\n%1").arg(filePath));
    }
}
