#ifndef WORKER_H
#define WORKER_H

#include <QObject>
#include <QVector>
#include <QFile>
#include <QHash>
#include <QFileInfo>

class worker : public QObject
{
    Q_OBJECT
public:
    explicit worker(QVector<QVariant>* parameters);
    ~worker();

signals:
    void finished(QString);
    void error(QString);

public slots:
    void processFolder();
private slots:
    void modify();

private:
    // collects input files name by mask
    void parseInputDirectory(QString& directoryPath);
    void checkForFileWithSameName(QString& filename, QString& dirname);
    void matchPatternsWithFilename(QString& filename);
    void parseMasks();
    void xorFile(QByteArray& inputFileBytes, QFile& outputfile, QByteArray& byteValue);
    void deleteInputFile(QFile& file);

    QHash<QString, bool> filenames; // key - name of input file, value - isModified flag
    QString outputDirectory;
    QVector<QVariant>* parameters;
    QString delimiter;
    QVector<QRegularExpression> patterns;

    bool newFilesAdded;
};

#endif // WORKER_H
