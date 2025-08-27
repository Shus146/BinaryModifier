#include "worker.h"
#include "constants.h"

#include <QTextStream>
#include <QLineEdit>
#include <QComboBox>
#include <QDir>
#include <QTimer>

worker::worker(QVector<QVariant>* parameters)
    : parameters(parameters), delimiter(", "), newFilesAdded(false)
{}

worker::~worker()
{
    parameters->clear();
    delete parameters;
}

void worker::processFolder()
{
    parseMasks();
    bool useTimer = parameters->data()[(int)parametersEnum::isTimer].toBool();
    if (useTimer)
    {
        int interval = parameters->data()[(int)parametersEnum::timerPeriod].toInt() * 1000;
        QTimer* timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, QOverload<>::of(&worker::modify));
        timer->start(interval);
    }
    else
    {
        modify();
        emit finished(tr("Folder %1 processed.").arg(parameters->data()[(int)parametersEnum::inputFolder].toString()));
    }
}

void worker::modify()
{
    QString inputFolderPath = parameters->data()[(int)parametersEnum::inputFolder].toString();
    parseInputDirectory(inputFolderPath);

    if (!newFilesAdded)
    {
        emit finished(tr("All suitable files in folder %1 checked and processed. Worker stopped work because new files weren't added during timeout.").arg(parameters->data()[(int)parametersEnum::inputFolder].toString()));
        return;
    }

    QByteArray byteValue = QByteArray::fromHex(parameters->data()[(int)parametersEnum::byteValue].toString().toUtf8());
    QString outputFolder = parameters->data()[(int)parametersEnum::outputFolder].toString();
    QString inputFolder = parameters->data()[(int)parametersEnum::inputFolder].toString();

    QList<QString> modifiedFiles;
    QList<QString> deletedFiles;

    for (auto filename = filenames.begin(), end = filenames.end(); filename != end; filename++)
    {
        // check if we already modified this file
        if (!filename.value())
        {
            QFile inputFile(inputFolder + "/" + filename.key());
            if (!inputFile.open(QIODevice::ReadOnly))
            {
                emit error(inputFile.errorString());
                return;
            }

            QByteArray bytes = inputFile.readAll();
            qDebug() << bytes;

            QString outputFilename = filename.key();
            checkForFileWithSameName(outputFilename, outputFolder);

            bool isDeleteInputFile = parameters->data()[(int)parametersEnum::isDelete].toBool();
            if (isDeleteInputFile)
            {
                deleteInputFile(inputFile);
                deletedFiles.push_back(filename.key());
            }

            QFile outputFile(outputFolder + "/" + outputFilename);
            if (!outputFile.open(QIODevice::WriteOnly))
            {
                emit error(outputFile.errorString());
                return;
            }

            xorFile(bytes, outputFile, byteValue);
            filename.value() = true;
            if (parameters->data()[(int)parametersEnum::optionsForRepeatableNames].toInt() == ADD_MODIFICATOR_TO_NAME)
                modifiedFiles.push_back(outputFilename);

            outputFile.close();
        }
    }

    for (auto modifedFilename = modifiedFiles.begin(), end = modifiedFiles.end(); modifedFilename != end; modifedFilename++)
    {
        if (!filenames.contains(*modifedFilename))
            filenames.insert(*modifedFilename, true); // insert modified files name in order to not modify them in next time
    }

    // remove all deleted file names
    for (auto deletedFilename = deletedFiles.begin(), end = deletedFiles.end(); deletedFilename != end; deletedFilename++)
    {
        filenames.remove(*deletedFilename);
    }

    newFilesAdded = false;
}

void worker::parseInputDirectory(QString& directoryPath)
{
    QDir directory(directoryPath);

    QList<QFileInfo> entries = directory.entryInfoList(QDir::Files | QDir::NoDotAndDotDot, QDir::Name);

    for (auto entry = entries.begin(), end = entries.end(); entry != end; entry++)
    {
        if (entry->isFile())
        {
            QString filename = entry->fileName();
            matchPatternsWithFilename(filename);
        }
    }
}

void worker::matchPatternsWithFilename(QString& filename)
{
    for (auto pattern = patterns.begin(), end = patterns.end(); pattern != end; pattern++)
    {
        QRegularExpressionMatch match = pattern->match(filename);
        if (!filenames.contains(filename) && match.hasMatch())
        {
            qDebug() << "Filename:" << filename;
            filenames.insert(filename, false);
            newFilesAdded = true;
        }
    }
}

void worker::checkForFileWithSameName(QString& filename, QString& dirname)
{
    QDir dir(dirname);
    int currentOptionForDuplicateFilename = parameters->data()[(int)parametersEnum::optionsForRepeatableNames].toInt();
    unsigned counter = 1;
    if (dir.exists(filename))
    {
        switch (currentOptionForDuplicateFilename)
        {
        case REWRITE_FILE:
            // nothing to do here
            // input file will be rewritten automatically
            break;
        case ADD_MODIFICATOR_TO_NAME:
            while (dir.exists(QString("%1-" + filename).arg(counter)))
                counter++;
            filename = QString("%1-" + filename).arg(counter);
            break;
        }
    }
}

void worker::parseMasks()
{
    QStringList masks = parameters->data()[(int)parametersEnum::mask].toString().split(delimiter);

    for (auto mask = masks.begin(), end = masks.end(); mask != end; mask++)
    {
        // format pattern
        if (mask->startsWith("."))
            patterns.push_back(QRegularExpression(".+\\" + *mask + "$"));
        // file name with format pattern
        else if (mask->contains("."))
            patterns.push_back(QRegularExpression(*mask + "$"));
        // any file pattern
        else if (*mask == "")
            patterns.push_back(QRegularExpression(".*"));
        // file name pattern
        else
            patterns.push_back(QRegularExpression("/*" + *mask + "/*"));
    }
}

void worker::xorFile(QByteArray& inputFileBytes, QFile& outputFile, QByteArray& byteValue)
{
    for (int i = 0; i < inputFileBytes.size(); i++)
    {
        inputFileBytes[i] = inputFileBytes[i] ^ byteValue[i % byteValue.size()];
    }
    if (outputFile.write(inputFileBytes.constData(), inputFileBytes.size()) == -1)
        emit error(QString("Error occured while writing %1 file.").arg(outputFile.fileName()));
}

void worker::deleteInputFile(QFile& file)
{
    file.remove();
}
