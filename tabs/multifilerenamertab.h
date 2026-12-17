#ifndef MULTIFILERENAMERTAB_H
#define MULTIFILERENAMERTAB_H

#include <QVector>
#include <QWidget>

#include <QStringList>

class QLineEdit;
class QPushButton;
class QRegularExpressionMatch;
class QTableWidget;
class QLabel;

class MultiFileRenamerTab : public QWidget
{
    Q_OBJECT

public:
    explicit MultiFileRenamerTab(QWidget* parent = nullptr);

private slots:
    void chooseFolder();
    void refreshPreview();
    void applyRenames();

private:
    struct FilePreview {
        QString originalName;
        QString originalPath;
        bool hasMatch;
        int matchCount;
        QStringList captures;
        QStringList captureTransforms;
        QString newName;
        QString status;
        bool canRename;
        bool selected = true;
    };

    QString formatFromMatch(const QRegularExpressionMatch& match, const QString& format, const QStringList& transformedCaptures) const;
    QString applySedTransform(const QString& input, const QString& expression, bool* ok) const;
    void loadSettings();
    void saveSettings() const;
    void loadFilesFromFolder(const QString& folderPath);
    void populateTable();

    QLineEdit* folderEdit;
    QLineEdit* regexEdit;
    QLineEdit* formatEdit;
    QPushButton* browseButton;
    QPushButton* renameButton;
    QTableWidget* previewTable;
    QLabel* statusLabel;

    QString currentFolder;
    QStringList fileNames;
    QVector<FilePreview> previews;
    int pendingFocusRow = -1;
    int pendingFocusCapture = -1;
    int pendingFocusCursor = -1;
};

#endif // MULTIFILERENAMERTAB_H


