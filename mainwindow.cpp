#include "mainwindow.h"
#include "worker.h"
#include "constants.h"

#include <QMessageBox>
#include <QFileDialog>
#include <QThread>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), hexRegex("^[0-9A-Fa-f]{16}$")
{
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    maskLineEdit = new QLineEdit(this);
    isDelOrigFileCheckBox = new QCheckBox(this);
    optionsForRepeatedNameLabel = new QLabel("If file already exists:", this);
    optionsForRepeatedName = new QComboBox(this);
    isTimerCheckBox = new QCheckBox(this);
    timerPeriodLineEdit = new QLineEdit(this);
    byteValueLineEdit = new QLineEdit(this);

    chosenInputFolder = new QString;
    chosenOutputFolder = new QString;

    maskLineEdit->setPlaceholderText("Mask for input file names");
    isDelOrigFileCheckBox->setText("Delete input file");
    optionsForRepeatedName->insertItem(REWRITE_FILE, "Rewrite", QVariant("rewrite"));
    optionsForRepeatedName->insertItem(ADD_MODIFICATOR_TO_NAME, "Modificate", QVariant("modificate"));
    isTimerCheckBox->setText("Use timer");
    timerPeriodLineEdit->setDisabled(true);
    timerPeriodLineEdit->setPlaceholderText("Period of time");
    byteValueLineEdit->setPlaceholderText("Byte value for using XOR");

    chooseInputFolderButton = new QPushButton("Choose input directory", this);
    chosenInputFolderPathLabel = new QLabel("No folder selected", this);
    chooseOutputFolderButton = new QPushButton("Choose output directory", this);
    chosenOutputFolderPathLabel = new QLabel("No folder selected", this);
    submitButton = new QPushButton("Modify files", this);

    layout = new QVBoxLayout(centralWidget);

    layout->addWidget(chooseInputFolderButton);
    layout->addWidget(chosenInputFolderPathLabel);
    layout->addWidget(maskLineEdit);
    layout->addWidget(isDelOrigFileCheckBox);
    layout->addWidget(chooseOutputFolderButton);
    layout->addWidget(chosenOutputFolderPathLabel);
    layout->addWidget(optionsForRepeatedNameLabel);
    layout->addWidget(optionsForRepeatedName);
    layout->addWidget(isTimerCheckBox);
    layout->addWidget(timerPeriodLineEdit);
    layout->addWidget(byteValueLineEdit);
    layout->addWidget(submitButton);

    connect(chooseInputFolderButton, &QPushButton::clicked, this, &MainWindow::onChooseInputFolderButtonClicked);
    connect(chooseOutputFolderButton, &QPushButton::clicked, this, &MainWindow::onChooseOutputFolderButtonClicked);
    connect(submitButton, &QPushButton::clicked, this, &MainWindow::onSubmitButtonClicked);
    connect(isTimerCheckBox, &QCheckBox::toggled, timerPeriodLineEdit, &QLineEdit::setEnabled);
}

MainWindow::~MainWindow()
{
    delete chosenInputFolder;
    delete chosenOutputFolder;
}

void MainWindow::onChooseInputFolderButtonClicked()
{
    *chosenInputFolder = QFileDialog::getExistingDirectory(this, tr("Open Directory"),
                                                            "/home", // Initial directory
                                                            QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);

    if (!chosenInputFolder->isEmpty())
        chosenInputFolderPathLabel->setText(*chosenInputFolder);
    else
        chosenInputFolderPathLabel->setText("No folder selected");

    qDebug() << *chosenInputFolder;
}

void MainWindow::onChooseOutputFolderButtonClicked()
{
    *chosenOutputFolder = QFileDialog::getExistingDirectory(this, tr("Open Directory"),
                                                         "/home", // Initial directory
                                                         QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks);
    if (!chosenOutputFolder->isEmpty())
        chosenOutputFolderPathLabel->setText(*chosenOutputFolder);
    else
        chosenOutputFolderPathLabel->setText("No folder selected");

    qDebug() << *chosenOutputFolder;
}

void MainWindow::onSubmitButtonClicked()
{
    bool allFieldsCorrect = true;
    if (*chosenInputFolder == "")
    {
        displayMessage("Choose input folder");
        allFieldsCorrect = false;
    }
    if (*chosenOutputFolder == "")
    {
        displayMessage("Choose output folder");
        allFieldsCorrect = false;
    }
    if (isTimerCheckBox->isChecked() && timerPeriodLineEdit->text() == "")
    {
        displayMessage("Enter timer interval");
        allFieldsCorrect = false;
    }
    QRegularExpressionMatch match = hexRegex.match(byteValueLineEdit->text());
    if (byteValueLineEdit->text() == "")
    {
        displayMessage("Enter byte value");
        allFieldsCorrect = false;
    }
    else if (!match.hasMatch())
    {
        displayError("Invalid byte value");
        allFieldsCorrect = false;
    }
    if (!allFieldsCorrect)
    {
        return;
    }

    delegateToWorker();
    clearFields();
}

void MainWindow::displayError(const QString& message)
{
    QMessageBox::information(this, tr("BinaryModifier"),
                             tr("Error: %1").arg(message));
}

void MainWindow::displayMessage(const QString& message)
{
    QMessageBox::information(this, tr("BinaryModifier"),
                             tr("%1").arg(message));;
}

void MainWindow::delegateToWorker()
{
    QVector<QVariant>* parameters = new QVector<QVariant>; // it will be deleted in worker

    parameters->resize((int)parametersEnum::totalParameters);
    parameters->data()[(int)parametersEnum::inputFolder] = QVariant(*chosenInputFolder);
    parameters->data()[(int)parametersEnum::mask] = QVariant(maskLineEdit->text());
    parameters->data()[(int)parametersEnum::isDelete] = QVariant(isDelOrigFileCheckBox->isChecked());
    parameters->data()[(int)parametersEnum::outputFolder] = QVariant(*chosenOutputFolder);
    parameters->data()[(int)parametersEnum::optionsForRepeatableNames] = QVariant(optionsForRepeatedName->currentIndex());
    parameters->data()[(int)parametersEnum::isTimer] = QVariant(isTimerCheckBox->isChecked());
    parameters->data()[(int)parametersEnum::timerPeriod] = QVariant(timerPeriodLineEdit->text());
    parameters->data()[(int)parametersEnum::byteValue] = QVariant(byteValueLineEdit->text());

    QThread* thread = new QThread(this);
    worker* groupWorker = new worker(parameters);
    groupWorker->moveToThread(thread);
    connect(groupWorker, SIGNAL(error(QString)), this, SLOT(displayError(QString)));
    connect(thread, SIGNAL(started()), groupWorker, SLOT(processFolder()));
    connect(groupWorker, SIGNAL(finished(QString)), thread, SLOT(quit()));
    connect(groupWorker, &worker::finished, this, &MainWindow::displayMessage);
    connect(groupWorker, SIGNAL(finished(QString)), groupWorker, SLOT(deleteLater()));
    connect(thread, SIGNAL(finished()), thread, SLOT(deleteLater()));
    thread->start();
}

void MainWindow::clearFields()
{
    *chosenInputFolder = "";
    chosenInputFolderPathLabel->setText("No folder selected");
    *chosenOutputFolder = "";
    chosenOutputFolderPathLabel->setText("No folder selected");

    maskLineEdit->setText("");
}
