#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QVector>
#include <QComboBox>
#include <QLabel>

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onChooseInputFolderButtonClicked();
    void onChooseOutputFolderButtonClicked();
    void onSubmitButtonClicked();
    void displayError(const QString& message);
    void displayMessage(const QString& message);

private:
    void delegateToWorker();
    void clearFields();

    QLineEdit* inputFolderLineEdit;
    QLineEdit* maskLineEdit;
    QCheckBox* isDelOrigFileCheckBox;
    QLineEdit* saveFolderLineEdit;
    QLabel* optionsForRepeatedNameLabel;
    QComboBox* optionsForRepeatedName;
    QCheckBox* isTimerCheckBox;
    QLineEdit* timerPeriodLineEdit;
    QLineEdit* byteValueLineEdit;

    QPushButton* chooseInputFolderButton;
    QPushButton* chooseOutputFolderButton;

    QPushButton* submitButton;
    QVBoxLayout* layout;

    QString* chosenInputFolder;
    QLabel* chosenInputFolderPathLabel;
    QString* chosenOutputFolder;
    QLabel* chosenOutputFolderPathLabel;

    QRegularExpression hexRegex;
};
#endif // MAINWINDOW_H
