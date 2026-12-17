#ifndef TVSHOWRENAMERTAB_H
#define TVSHOWRENAMERTAB_H

#include <QVector>
#include <QWidget>

class QLabel;
class QLineEdit;
class QComboBox;
class QNetworkAccessManager;
class QNetworkReply;
class QPushButton;
class QTableWidget;

struct TvEpisode {
    int season = 0;
    int number = 0;
    QString name;

    QString displayText() const;
};

class TvShowRenamerTab : public QWidget
{
    Q_OBJECT

public:
    explicit TvShowRenamerTab(QWidget* parent = nullptr);

private slots:
    void chooseFolder();
    void openSearchDialog();
    void onSeasonSelectionChanged(int index);
    void applyRenames();

private:
    void loadFilesFromFolder(const QString& folderPath);
    void loadSeasonsForSelectedShow();
    void loadEpisodesForSelectedSeason();
    void abortPendingRequest();
    void populateTable();
    void updateRowPreview(int row);
    void removeFileAtRow(int row);
    QString sanitizeFileName(const QString& fileName) const;
    QString formatNewName(const TvEpisode& episode, const QString& originalFileName) const;

    QLineEdit* folderEdit;
    QPushButton* browseButton;
    QPushButton* searchButton;
    QLabel* showInfoLabel;
    QLabel* seasonLabel;
    QComboBox* seasonCombo;
    QLineEdit* formatEdit;
    QTableWidget* fileTable;
    QPushButton* renameButton;

    QNetworkAccessManager* network;
    QNetworkReply* pendingReply = nullptr;

    QString currentFolder;
    QStringList fileNames;
    int currentShowId = -1;
    QString currentShowName;
    int currentSeason = -1;
    QVector<int> availableSeasons;
    QVector<TvEpisode> currentEpisodes;
    QVector<int> episodeSelectionIndices;
};

#endif // TVSHOWRENAMERTAB_H
