#include "tvshowrenamertab.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QUrl>
#include <QUrlQuery>
#include <QVBoxLayout>

QString TvEpisode::displayText() const
{
    return QString("S%1E%2 - %3")
        .arg(season, 2, 10, QChar('0'))
        .arg(number, 2, 10, QChar('0'))
        .arg(name);
}

namespace {

// No Q_OBJECT — all connections use lambdas with a QDialog context
class TvShowSearchDialog final : public QDialog
{
public:
    explicit TvShowSearchDialog(QWidget* parent = nullptr);

    int showId() const { return m_selectedShowId; }
    QString showName() const { return m_selectedShowName; }

private:
    struct ShowResult {
        int id = -1;
        QString name;
        QString premiered;
    };

    void abortCurrentReply();
    void setStatus(const QString& text);
    void startSearch(const QString& query);

    QNetworkAccessManager* m_network;
    QNetworkReply* m_currentReply = nullptr;

    QLineEdit* m_searchEdit;
    QPushButton* m_searchButton;
    QListWidget* m_resultsList;
    QLabel* m_statusLabel;
    QDialogButtonBox* m_buttonBox;

    QVector<ShowResult> m_showResults;
    int m_selectedShowId = -1;
    QString m_selectedShowName;
};

TvShowSearchDialog::TvShowSearchDialog(QWidget* parent)
    : QDialog(parent)
    , m_network(new QNetworkAccessManager(this))
{
    setWindowTitle("Search TV Show");
    setMinimumSize(520, 440);

    m_searchEdit = new QLineEdit(this);
    m_searchEdit->setPlaceholderText("Enter show name...");
    m_searchButton = new QPushButton("Search", this);
    m_resultsList = new QListWidget(this);
    m_statusLabel = new QLabel(this);
    m_buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    m_buttonBox->button(QDialogButtonBox::Ok)->setEnabled(false);

    QHBoxLayout* searchLayout = new QHBoxLayout();
    searchLayout->addWidget(m_searchEdit);
    searchLayout->addWidget(m_searchButton);

    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(searchLayout);
    mainLayout->addWidget(m_resultsList);
    mainLayout->addWidget(m_statusLabel);
    mainLayout->addWidget(m_buttonBox);

    connect(m_searchEdit, &QLineEdit::returnPressed, this, [this]() {
        startSearch(m_searchEdit->text().trimmed());
    });
    connect(m_searchButton, &QPushButton::clicked, this, [this]() {
        startSearch(m_searchEdit->text().trimmed());
    });
    connect(m_resultsList, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0 || row >= m_showResults.size()) {
            return;
        }
        m_selectedShowId = m_showResults[row].id;
        m_selectedShowName = m_showResults[row].name;
        m_buttonBox->button(QDialogButtonBox::Ok)->setEnabled(true);
        setStatus(QString("Selected: %1").arg(m_selectedShowName));
    });
    connect(m_buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void TvShowSearchDialog::abortCurrentReply()
{
    if (m_currentReply) {
        QNetworkReply* reply = m_currentReply;
        m_currentReply = nullptr;
        reply->abort();
        // The connected lambda will call reply->deleteLater()
    }
}

void TvShowSearchDialog::setStatus(const QString& text)
{
    m_statusLabel->setText(text);
}

void TvShowSearchDialog::startSearch(const QString& query)
{
    if (query.isEmpty()) {
        return;
    }

    abortCurrentReply();
    m_resultsList->clear();
    m_showResults.clear();
    m_buttonBox->button(QDialogButtonBox::Ok)->setEnabled(false);
    m_selectedShowId = -1;
    m_selectedShowName.clear();
    m_searchButton->setEnabled(false);
    setStatus("Searching...");

    QUrl url("https://api.tvmaze.com/search/shows");
    QUrlQuery urlQuery;
    urlQuery.addQueryItem("q", query);
    url.setQuery(urlQuery);

    QNetworkReply* reply = m_network->get(QNetworkRequest(url));
    m_currentReply = reply;

    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        m_searchButton->setEnabled(true);

        if (reply != m_currentReply) {
            return; // superseded by a newer request
        }
        m_currentReply = nullptr;

        if (reply->error() != QNetworkReply::NoError) {
            if (reply->error() != QNetworkReply::OperationCanceledError) {
                setStatus(QString("Search failed: %1").arg(reply->errorString()));
            }
            return;
        }

        const QJsonArray results = QJsonDocument::fromJson(reply->readAll()).array();
        m_showResults.clear();

        for (const QJsonValue& val : results) {
            const QJsonObject show = val.toObject().value("show").toObject();
            const int id = show.value("id").toInt(-1);
            const QString name = show.value("name").toString();
            if (id < 0 || name.isEmpty()) {
                continue;
            }
            m_showResults.append({id, name, show.value("premiered").toString()});
        }

        if (m_showResults.isEmpty()) {
            setStatus("No results found.");
            return;
        }

        for (const ShowResult& r : m_showResults) {
            const QString label = r.premiered.isEmpty()
                ? r.name
                : QString("%1 (%2)").arg(r.name, r.premiered.left(4));
            m_resultsList->addItem(label);
        }

        setStatus(QString("%1 result(s) found. Select a show.").arg(m_showResults.size()));
    });
}


} // namespace

// ──────────────────────────────────────────────
//  TvShowRenamerTab
// ──────────────────────────────────────────────

TvShowRenamerTab::TvShowRenamerTab(QWidget* parent)
    : QWidget(parent)
    , folderEdit(new QLineEdit(this))
    , browseButton(new QPushButton("Browse...", this))
    , searchButton(new QPushButton("Search for Show...", this))
    , showInfoLabel(new QLabel("No show selected.", this))
    , seasonLabel(new QLabel("Season:", this))
    , seasonCombo(new QComboBox(this))
    , formatEdit(new QLineEdit(this))
    , fileTable(new QTableWidget(this))
    , renameButton(new QPushButton("Rename Files", this))
    , network(new QNetworkAccessManager(this))
{
    folderEdit->setReadOnly(true);
    folderEdit->setPlaceholderText("No folder selected");

    formatEdit->setText("{episode_padded} {title}{ext}");
    const QString tokenHelp =
        "Available tokens:\n"
        "  {show}           – show name\n"
        "  {season}         – season number (e.g. 2)\n"
        "  {season_padded}  – zero-padded season (e.g. 02)\n"
        "  {episode}        – episode number (e.g. 7)\n"
        "  {episode_padded} – zero-padded episode (e.g. 07)\n"
        "  {title}          – episode title\n"
        "  {ext}            – file extension including dot (e.g. .mkv)";
    formatEdit->setToolTip(tokenHelp);

    fileTable->setColumnCount(4);
    fileTable->setHorizontalHeaderLabels({"File Name", "Episode", "New Name", ""});
    fileTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    fileTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    fileTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    fileTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::ResizeToContents);
    fileTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    fileTable->setSelectionMode(QAbstractItemView::NoSelection);
    fileTable->setFocusPolicy(Qt::NoFocus);
    fileTable->viewport()->setFocusPolicy(Qt::NoFocus);
    fileTable->setWordWrap(false);

    renameButton->setEnabled(false);
    seasonLabel->setVisible(false);
    seasonCombo->setVisible(false);
    seasonCombo->setEnabled(false);

    QHBoxLayout* folderLayout = new QHBoxLayout();
    folderLayout->addWidget(new QLabel("Folder:", this));
    folderLayout->addWidget(folderEdit);
    folderLayout->addWidget(browseButton);

    QHBoxLayout* seasonLayout = new QHBoxLayout();
    seasonLayout->addWidget(seasonLabel);
    seasonLayout->addWidget(seasonCombo);
    seasonLayout->addStretch();

    QHBoxLayout* showLayout = new QHBoxLayout();
    showLayout->addWidget(showInfoLabel, 1);
    showLayout->addWidget(searchButton);

    QHBoxLayout* formatLayout = new QHBoxLayout();
    formatLayout->addWidget(new QLabel("Format:", this));
    formatLayout->addWidget(formatEdit);

    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->addLayout(folderLayout);
    rootLayout->addLayout(seasonLayout);
    rootLayout->addLayout(showLayout);
    rootLayout->addLayout(formatLayout);
    rootLayout->addWidget(fileTable);
    rootLayout->addWidget(renameButton);

    connect(browseButton, &QPushButton::clicked, this, &TvShowRenamerTab::chooseFolder);
    connect(searchButton, &QPushButton::clicked, this, &TvShowRenamerTab::openSearchDialog);
    connect(seasonCombo, &QComboBox::currentIndexChanged, this, &TvShowRenamerTab::onSeasonSelectionChanged);
    connect(renameButton, &QPushButton::clicked, this, &TvShowRenamerTab::applyRenames);
    connect(formatEdit, &QLineEdit::textChanged, this, [this](const QString&) {
        for (int row = 0; row < fileTable->rowCount(); ++row) {
            updateRowPreview(row);
        }
    });
}

void TvShowRenamerTab::chooseFolder()
{
    const QString folder = QFileDialog::getExistingDirectory(this, "Choose Folder", currentFolder);
    if (folder.isEmpty()) {
        return;
    }

    currentFolder = folder;
    folderEdit->setText(folder);
    loadFilesFromFolder(folder);
    // New folders start with all rows explicitly skipped until the user picks episodes.
    episodeSelectionIndices.fill(-1, fileNames.size());
    populateTable();
}

void TvShowRenamerTab::openSearchDialog()
{
    TvShowSearchDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }

    currentShowId = dialog.showId();
    currentShowName = dialog.showName();
    currentSeason = -1;
    currentEpisodes.clear();
    availableSeasons.clear();
    {
        QSignalBlocker blocker(seasonCombo);
        seasonCombo->clear();
    }
    seasonLabel->setVisible(true);
    seasonCombo->setVisible(true);
    seasonCombo->setEnabled(false);
    seasonCombo->addItem("Loading seasons...");

    episodeSelectionIndices.fill(0, fileNames.size());
    populateTable();

    showInfoLabel->setText(QString("%1 selected. Loading seasons...").arg(currentShowName));
    loadSeasonsForSelectedShow();
}

void TvShowRenamerTab::onSeasonSelectionChanged(int index)
{
    if (index < 0 || index >= availableSeasons.size()) {
        return;
    }

    const int selectedSeason = availableSeasons[index];
    if (selectedSeason == currentSeason && !currentEpisodes.isEmpty()) {
        return;
    }

    currentSeason = selectedSeason;
    episodeSelectionIndices.fill(0, fileNames.size());
    loadEpisodesForSelectedSeason();
}

void TvShowRenamerTab::abortPendingRequest()
{
    if (pendingReply != nullptr) {
        QNetworkReply* reply = pendingReply;
        pendingReply = nullptr;
        reply->abort();
    }
}

void TvShowRenamerTab::loadSeasonsForSelectedShow()
{
    if (currentShowId < 0) {
        return;
    }

    abortPendingRequest();

    QNetworkReply* reply = network->get(
        QNetworkRequest(QUrl(QString("https://api.tvmaze.com/shows/%1/seasons").arg(currentShowId))));
    pendingReply = reply;
    const int requestedShowId = currentShowId;

    connect(reply, &QNetworkReply::finished, this, [this, reply, requestedShowId]() {
        reply->deleteLater();

        if (reply != pendingReply) {
            return;
        }
        pendingReply = nullptr;

        if (reply->error() != QNetworkReply::NoError) {
            if (reply->error() != QNetworkReply::OperationCanceledError) {
                showInfoLabel->setText(QString("Failed to load seasons: %1").arg(reply->errorString()));
            }
            seasonCombo->setEnabled(false);
            return;
        }

        if (requestedShowId != currentShowId) {
            return;
        }

        const QJsonArray seasons = QJsonDocument::fromJson(reply->readAll()).array();
        availableSeasons.clear();
        {
            QSignalBlocker blocker(seasonCombo);
            seasonCombo->clear();
            for (const QJsonValue& val : seasons) {
                const int seasonNumber = val.toObject().value("number").toInt(-1);
                if (seasonNumber <= 0) {
                    continue;
                }
                availableSeasons.append(seasonNumber);
                seasonCombo->addItem(QString("Season %1").arg(seasonNumber));
            }
        }

        if (availableSeasons.isEmpty()) {
            showInfoLabel->setText(QString("%1 \u2014 no seasons found.").arg(currentShowName));
            seasonCombo->setEnabled(false);
            return;
        }

        seasonCombo->setEnabled(true);
        seasonCombo->setCurrentIndex(0);
        onSeasonSelectionChanged(0);
    });
}

void TvShowRenamerTab::loadEpisodesForSelectedSeason()
{
    if (currentShowId < 0 || currentSeason <= 0) {
        return;
    }

    abortPendingRequest();
    currentEpisodes.clear();
    populateTable();
    showInfoLabel->setText(QString("%1 \u2014 loading episodes for season %2...").arg(currentShowName).arg(currentSeason));

    QNetworkReply* reply = network->get(
        QNetworkRequest(QUrl(QString("https://api.tvmaze.com/shows/%1/episodes").arg(currentShowId))));
    pendingReply = reply;
    const int requestedShowId = currentShowId;
    const int requestedSeason = currentSeason;

    connect(reply, &QNetworkReply::finished, this, [this, reply, requestedShowId, requestedSeason]() {
        reply->deleteLater();

        if (reply != pendingReply) {
            return;
        }
        pendingReply = nullptr;

        if (reply->error() != QNetworkReply::NoError) {
            if (reply->error() != QNetworkReply::OperationCanceledError) {
                showInfoLabel->setText(QString("Failed to load episodes: %1").arg(reply->errorString()));
            }
            return;
        }

        if (requestedShowId != currentShowId || requestedSeason != currentSeason) {
            return;
        }

        const QJsonArray allEpisodes = QJsonDocument::fromJson(reply->readAll()).array();
        currentEpisodes.clear();
        for (const QJsonValue& val : allEpisodes) {
            const QJsonObject ep = val.toObject();
            if (ep.value("season").toInt(-1) != currentSeason) {
                continue;
            }
            const int number = ep.value("number").toInt(-1);
            if (number <= 0) {
                continue;
            }
            currentEpisodes.append({currentSeason, number, ep.value("name").toString()});
        }

        showInfoLabel->setText(QString("%1 \u2014 Season %2 (%3 episode(s))")
            .arg(currentShowName)
            .arg(currentSeason)
            .arg(currentEpisodes.size()));
        populateTable();
    });
}

void TvShowRenamerTab::applyRenames()
{
    int successCount = 0;
    QStringList errors;

    for (int row = 0; row < fileTable->rowCount(); ++row) {
        QComboBox* combo = qobject_cast<QComboBox*>(fileTable->cellWidget(row, 1));
        if (combo == nullptr || combo->currentIndex() <= 0) {
            continue; // index 0 = "(Skip this file)"
        }

        const int episodeIndex = combo->currentIndex() - 1;
        if (episodeIndex < 0 || episodeIndex >= currentEpisodes.size()) {
            continue;
        }

        const QTableWidgetItem* fileItem = fileTable->item(row, 0);
        if (!fileItem) {
            continue;
        }

        const QString originalName = fileItem->text();
        const TvEpisode& episode = currentEpisodes[episodeIndex];
        const QString newName = formatNewName(episode, originalName);

        if (newName.isEmpty()) {
            errors.append(QString("Format produced an empty name for: %1").arg(originalName));
            continue;
        }

        const QString originalPath = QDir(currentFolder).filePath(originalName);
        const QString newPath = QDir(currentFolder).filePath(newName);

        if (QFile::exists(newPath)) {
            errors.append(QString("Target already exists: %1").arg(newName));
            continue;
        }

        if (QFile::rename(originalPath, newPath)) {
            ++successCount;
        } else {
            errors.append(QString("Failed to rename: %1 \u2192 %2").arg(originalName, newName));
        }
    }

    loadFilesFromFolder(currentFolder);
    episodeSelectionIndices.fill(0, fileNames.size());
    populateTable();

    QString message = QString("Renamed %1 file(s).").arg(successCount);
    if (!errors.isEmpty()) {
        message += "\n\n" + errors.join("\n");
    }
    QMessageBox::information(this, "Rename Result", message);
}

QString TvShowRenamerTab::formatNewName(const TvEpisode& episode, const QString& originalFileName) const
{
    const QString suffix = QFileInfo(originalFileName).suffix();
    const QString ext = suffix.isEmpty() ? QString() : QStringLiteral(".") + suffix;

    QString result = formatEdit->text();
    result.replace("{show}",           currentShowName);
    result.replace("{season}",         QString::number(episode.season));
    result.replace("{season_padded}",  QString("%1").arg(episode.season, 2, 10, QChar('0')));
    result.replace("{episode}",        QString::number(episode.number));
    result.replace("{episode_padded}", QString("%1").arg(episode.number, 2, 10, QChar('0')));
    result.replace("{title}",          episode.name);
    result.replace("{ext}",            ext);

    return sanitizeFileName(result.trimmed());
}

QString TvShowRenamerTab::sanitizeFileName(const QString& fileName) const
{
    QString out = fileName;
    static const QString invalidChars = QStringLiteral("<>:\"/\\|?*");

    for (int i = 0; i < out.size(); ++i) {
        const QChar c = out[i];
        if (c.unicode() < 32 || invalidChars.contains(c)) {
            out[i] = QChar('_');
        }
    }

    out = out.trimmed();
    while (!out.isEmpty() && (out.endsWith(' ') || out.endsWith('.'))) {
        out.chop(1);
    }

    if (out.isEmpty() || out == "." || out == "..") {
        return QStringLiteral("unnamed");
    }

    const int dotIndex = out.indexOf('.');
    const QString baseName = (dotIndex >= 0) ? out.left(dotIndex) : out;
    static const QStringList reservedNames = {
        QStringLiteral("CON"), QStringLiteral("PRN"), QStringLiteral("AUX"), QStringLiteral("NUL"),
        QStringLiteral("COM1"), QStringLiteral("COM2"), QStringLiteral("COM3"), QStringLiteral("COM4"),
        QStringLiteral("COM5"), QStringLiteral("COM6"), QStringLiteral("COM7"), QStringLiteral("COM8"),
        QStringLiteral("COM9"), QStringLiteral("LPT1"), QStringLiteral("LPT2"), QStringLiteral("LPT3"),
        QStringLiteral("LPT4"), QStringLiteral("LPT5"), QStringLiteral("LPT6"), QStringLiteral("LPT7"),
        QStringLiteral("LPT8"), QStringLiteral("LPT9")
    };

    if (reservedNames.contains(baseName.toUpper())) {
        out.prepend('_');
    }

    if (out.size() > 255) {
        out = out.left(255);
        while (!out.isEmpty() && (out.endsWith(' ') || out.endsWith('.'))) {
            out.chop(1);
        }
    }

    return out.isEmpty() ? QStringLiteral("unnamed") : out;
}

void TvShowRenamerTab::loadFilesFromFolder(const QString& folderPath)
{
    QDir dir(folderPath);
    fileNames = dir.entryList(QDir::Files | QDir::NoDotAndDotDot, QDir::Name);
}

void TvShowRenamerTab::updateRowPreview(int row)
{
    if (row < 0 || row >= fileTable->rowCount()) {
        return;
    }

    QComboBox* combo = qobject_cast<QComboBox*>(fileTable->cellWidget(row, 1));
    QTableWidgetItem* previewItem = fileTable->item(row, 2);
    const QTableWidgetItem* fileItem = fileTable->item(row, 0);

    if (!combo || !previewItem || !fileItem) {
        return;
    }

    const int episodeIndex = combo->currentIndex() - 1;
    if (episodeIndex < 0 || episodeIndex >= currentEpisodes.size()) {
        previewItem->setText(QString());
        return;
    }

    previewItem->setText(formatNewName(currentEpisodes[episodeIndex], fileItem->text()));
}

void TvShowRenamerTab::removeFileAtRow(int row)
{
    if (row < 0 || row >= fileNames.size()) {
        return;
    }

    fileNames.removeAt(row);

    // Rebuild selections so row 0->episode 1, row 1->episode 2, etc.
    episodeSelectionIndices.fill(0, fileNames.size());

    populateTable();
}

void TvShowRenamerTab::populateTable()
{
    if (episodeSelectionIndices.size() != fileNames.size()) {
        episodeSelectionIndices.fill(0, fileNames.size());
    }

    fileTable->setRowCount(fileNames.size());

    for (int row = 0; row < fileNames.size(); ++row) {
        fileTable->setItem(row, 0, new QTableWidgetItem(fileNames[row]));

        QComboBox* combo = new QComboBox(fileTable);
        combo->addItem("(Skip this file)");
        for (const TvEpisode& ep : currentEpisodes) {
            combo->addItem(ep.displayText());
        }

        if (episodeSelectionIndices[row] > 0 && episodeSelectionIndices[row] < combo->count()) {
            combo->setCurrentIndex(episodeSelectionIndices[row]);
        } else if (episodeSelectionIndices[row] < 0) {
            combo->setCurrentIndex(0);
        } else if (!currentEpisodes.isEmpty() && row < currentEpisodes.size() && episodeSelectionIndices[row] == 0) {
            combo->setCurrentIndex(row + 1); // default auto-match only for untouched rows
            episodeSelectionIndices[row] = row + 1;
        }

        fileTable->setCellWidget(row, 1, combo);

        fileTable->setItem(row, 2, new QTableWidgetItem());
        updateRowPreview(row);

        QPushButton* removeButton = new QPushButton("Remove", fileTable);
        fileTable->setCellWidget(row, 3, removeButton);

        connect(combo, &QComboBox::currentIndexChanged, this, [this, row](int index) {
            if (row >= 0 && row < episodeSelectionIndices.size()) {
                episodeSelectionIndices[row] = index;
            }
            updateRowPreview(row);
        });

        connect(removeButton, &QPushButton::clicked, this, [this, row]() {
            removeFileAtRow(row);
        });
    }

    fileTable->resizeRowsToContents();
    renameButton->setEnabled(!fileNames.isEmpty() && !currentEpisodes.isEmpty());
}
