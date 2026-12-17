#include "multifilerenamertab.h"
#include "../widgets/regexhighlightdisplay.h"

#include <QCheckBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFontDatabase>
#include <QFormLayout>
#include <QHash>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QSignalBlocker>
#include <QSet>
#include <QTableWidget>
#include <QTimer>
#include <QVBoxLayout>

MultiFileRenamerTab::MultiFileRenamerTab(QWidget* parent)
    : QWidget(parent),
      folderEdit(new QLineEdit(this)),
      regexEdit(new QLineEdit(this)),
      formatEdit(new QLineEdit(this)),
      browseButton(new QPushButton("Browse...", this)),
      renameButton(new QPushButton("Rename Files", this)),
      previewTable(new QTableWidget(this)),
      statusLabel(new QLabel(this))
{
    QFont monospace = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    monospace.setPointSize(monospace.pointSize() + 1);
    folderEdit->setFont(monospace);
    regexEdit->setFont(monospace);
    formatEdit->setFont(monospace);

    folderEdit->setReadOnly(true);

    regexEdit->setPlaceholderText("Example: ^(.*?)(\\d+)(\\..+)$");
    formatEdit->setPlaceholderText("Example: {1}_renamed_{2}{3}");

    loadSettings();

    previewTable->setColumnCount(5);
    previewTable->setHorizontalHeaderLabels({"", "Original Name", "Matches Found", "New Name", "Status"});
    previewTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
    previewTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    previewTable->horizontalHeader()->setStretchLastSection(true);
    previewTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    previewTable->setSelectionMode(QAbstractItemView::NoSelection);
    previewTable->setTabKeyNavigation(false);
    previewTable->setWordWrap(false);
    previewTable->setFocusPolicy(Qt::NoFocus);
    previewTable->viewport()->setFocusPolicy(Qt::NoFocus);

    renameButton->setEnabled(false);

    QHBoxLayout* folderLayout = new QHBoxLayout();
    folderLayout->addWidget(new QLabel("Folder", this));
    folderLayout->addWidget(folderEdit);
    folderLayout->addWidget(browseButton);

    QHBoxLayout* regexLayout = new QHBoxLayout();
    regexLayout->addWidget(new QLabel("Regex", this));
    regexLayout->addWidget(regexEdit);

    QHBoxLayout* formatLayout = new QHBoxLayout();
    formatLayout->addWidget(new QLabel("Format", this));
    formatLayout->addWidget(formatEdit);

    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->addLayout(folderLayout);
    rootLayout->addLayout(regexLayout);
    rootLayout->addLayout(formatLayout);
    rootLayout->addWidget(previewTable);
    rootLayout->addWidget(statusLabel);
    rootLayout->addWidget(renameButton);

    connect(browseButton, &QPushButton::clicked, this, &MultiFileRenamerTab::chooseFolder);
    connect(regexEdit, &QLineEdit::textChanged, this, [this](const QString&) {
        saveSettings();
        refreshPreview();
    });
    connect(formatEdit, &QLineEdit::textChanged, this, [this](const QString&) {
        saveSettings();
        refreshPreview();
    });
    connect(renameButton, &QPushButton::clicked, this, &MultiFileRenamerTab::applyRenames);

    statusLabel->setText("Select a folder to begin.");
}

void MultiFileRenamerTab::chooseFolder()
{
    const QString folder = QFileDialog::getExistingDirectory(this, "Choose Folder", currentFolder);
    if (folder.isEmpty()) {
        return;
    }

    currentFolder = folder;
    folderEdit->setText(folder);
    loadFilesFromFolder(folder);
    refreshPreview();
}

void MultiFileRenamerTab::refreshPreview()
{
    QHash<QString, QStringList> previousTransforms;
    for (const FilePreview& previous : previews) {
        previousTransforms.insert(previous.originalName, previous.captureTransforms);
    }

    previews.clear();

    if (currentFolder.isEmpty()) {
        previewTable->setRowCount(0);
        statusLabel->setText("Select a folder to begin.");
        renameButton->setEnabled(false);
        return;
    }

    const QString pattern = regexEdit->text();
    QRegularExpression regex(pattern);
    bool regexInvalid = !pattern.isEmpty() && !regex.isValid();

    const QString format = formatEdit->text();
    QSet<QString> proposedNames;
    bool anyRenamable = false;

    for (const QString& fileName : fileNames) {
        FilePreview preview;
        preview.originalName = fileName;
        preview.originalPath = QDir(currentFolder).filePath(fileName);
        preview.hasMatch = false;
        preview.matchCount = 0;
        preview.canRename = false;

        if (regexInvalid) {
            preview.newName = "";
            preview.status = QString("Invalid regex: %1").arg(regex.errorString());
            previews.append(preview);
            continue;
        }

        if (pattern.isEmpty()) {
            preview.newName = "";
            preview.status = "Enter a regex.";
            previews.append(preview);
            continue;
        }

        QRegularExpressionMatchIterator it = regex.globalMatch(fileName);
        QRegularExpressionMatch firstMatch;
        int matchCount = 0;
        while (it.hasNext()) {
            QRegularExpressionMatch m = it.next();
            if (!firstMatch.hasMatch()) {
                firstMatch = m;
            }
            ++matchCount;
        }

        if (!firstMatch.hasMatch()) {
            preview.newName = "";
            preview.status = "No match";
            previews.append(preview);
            continue;
        }

        preview.hasMatch = true;
        preview.matchCount = matchCount;
        for (int i = 1; i <= firstMatch.lastCapturedIndex(); ++i) {
            preview.captures.append(firstMatch.captured(i));
        }

        preview.captureTransforms = previousTransforms.value(fileName);
        while (preview.captureTransforms.size() < preview.captures.size()) {
            preview.captureTransforms.append(QString());
        }
        if (preview.captureTransforms.size() > preview.captures.size()) {
            preview.captureTransforms.resize(preview.captures.size());
        }

        QStringList transformedCaptures;
        transformedCaptures.reserve(preview.captures.size());
        bool transformError = false;
        for (int i = 0; i < preview.captures.size(); ++i) {
            bool ok = true;
            const QString transformed = applySedTransform(preview.captures[i], preview.captureTransforms[i], &ok);
            if (!ok) {
                preview.status = QString("Invalid transform for {%1}").arg(i + 1);
                transformError = true;
                break;
            }
            transformedCaptures.append(transformed);
        }

        if (transformError) {
            preview.newName = "";
            previews.append(preview);
            continue;
        }

        preview.newName = formatFromMatch(firstMatch, format, transformedCaptures);

        if (preview.newName.isEmpty()) {
            preview.status = "New name is empty";
            previews.append(preview);
            continue;
        }

        if (preview.newName == preview.originalName) {
            preview.status = "Unchanged";
            previews.append(preview);
            continue;
        }

        if (preview.newName.contains('/') || preview.newName.contains('\\')) {
            preview.status = "Invalid file name";
            previews.append(preview);
            continue;
        }

        if (proposedNames.contains(preview.newName)) {
            preview.status = "Duplicate target name";
            previews.append(preview);
            continue;
        }

        const QString targetPath = QDir(currentFolder).filePath(preview.newName);
        if (QFile::exists(targetPath)) {
            preview.status = "Target already exists";
            previews.append(preview);
            continue;
        }

        proposedNames.insert(preview.newName);
        preview.status = "Ready";
        preview.canRename = true;
        anyRenamable = true;
        previews.append(preview);
    }

    populateTable();
    renameButton->setEnabled(anyRenamable);

    int readyCount = 0;
    for (const FilePreview& preview : previews) {
        if (preview.canRename) {
            ++readyCount;
        }
    }

    QString statusText = QString("%1 files loaded, %2 ready to rename.").arg(previews.size()).arg(readyCount);
    if (regexInvalid) {
        statusText = QString("Invalid regex: %1").arg(regex.errorString());
    }
    statusLabel->setText(statusText);
}

void MultiFileRenamerTab::applyRenames()
{
    int successCount = 0;
    QStringList errors;

    for (const FilePreview& preview : previews) {
        if (!preview.canRename || !preview.selected) {
            continue;
        }

        const QString newPath = QDir(currentFolder).filePath(preview.newName);
        if (QFile::rename(preview.originalPath, newPath)) {
            ++successCount;
        } else {
            errors.append(QString("Failed to rename %1 -> %2").arg(preview.originalName, preview.newName));
        }
    }

    loadFilesFromFolder(currentFolder);
    refreshPreview();

    QString message = QString("Renamed %1 file(s).").arg(successCount);
    if (!errors.isEmpty()) {
        message += "\n\n" + errors.join("\n");
    }
    QMessageBox::information(this, "Rename Result", message);
}

QString MultiFileRenamerTab::formatFromMatch(const QRegularExpressionMatch& match, const QString& format, const QStringList& transformedCaptures) const
{
    QString result = format;
    static const QRegularExpression placeholder(R"(\{([A-Za-z_][A-Za-z0-9_]*|\d+)\})");

    int offset = 0;
    QRegularExpressionMatch m;
    while ((m = placeholder.match(result, offset)).hasMatch()) {
        const QString token = m.captured(1);
        QString replacement;
        bool ok = false;
        const int index = token.toInt(&ok);
        if (ok) {
            if (index > 0 && index <= transformedCaptures.size()) {
                replacement = transformedCaptures[index - 1];
            } else {
                replacement = match.captured(index);
            }
        } else {
            replacement = match.captured(token);
        }

        result.replace(m.capturedStart(0), m.capturedLength(0), replacement);
        offset = m.capturedStart(0) + replacement.length();
    }

    return result.trimmed();
}

QString MultiFileRenamerTab::applySedTransform(const QString& input, const QString& expression, bool* ok) const
{
    if (ok != nullptr) {
        *ok = true;
    }

    const QString trimmed = expression.trimmed();
    if (trimmed.isEmpty()) {
        return input;
    }

    if (trimmed.size() < 4 || trimmed[0] != 's') {
        if (ok != nullptr) {
            *ok = false;
        }
        return input;
    }

    const QChar delimiter = trimmed[1];
    if (delimiter.isSpace()) {
        if (ok != nullptr) {
            *ok = false;
        }
        return input;
    }

    auto readPart = [&](int* position, QString* part) -> bool {
        part->clear();
        while (*position < trimmed.size()) {
            const QChar c = trimmed[*position];
            if (c == '\\' && (*position + 1) < trimmed.size()) {
                part->append(trimmed.mid(*position, 2));
                *position += 2;
                continue;
            }
            if (c == delimiter) {
                ++(*position);
                return true;
            }
            part->append(c);
            ++(*position);
        }
        return false;
    };

    int pos = 2;
    QString pattern;
    QString replacement;
    if (!readPart(&pos, &pattern) || !readPart(&pos, &replacement)) {
        if (ok != nullptr) {
            *ok = false;
        }
        return input;
    }

    const QString flags = trimmed.mid(pos);
    QRegularExpression::PatternOptions options = QRegularExpression::NoPatternOption;
    if (flags.contains('i')) {
        options |= QRegularExpression::CaseInsensitiveOption;
    }

    QRegularExpression rx(pattern, options);
    if (!rx.isValid()) {
        if (ok != nullptr) {
            *ok = false;
        }
        return input;
    }

    if (flags.contains('g')) {
        QString out = input;
        out.replace(rx, replacement);
        return out;
    }

    const QRegularExpressionMatch first = rx.match(input);
    if (!first.hasMatch()) {
        return input;
    }

    QString out = input;
    out.replace(rx, replacement);
    return out;
}

void MultiFileRenamerTab::loadFilesFromFolder(const QString& folderPath)
{
    QDir dir(folderPath);
    fileNames = dir.entryList(QDir::Files | QDir::NoDotAndDotDot, QDir::Name);
}

void MultiFileRenamerTab::loadSettings()
{
    QSettings settings("MultiFileRenamer", "MultiFileRenamer");
    settings.beginGroup("MultiFileRenamerTab");
    regexEdit->setText(settings.value("regexPattern").toString());
    formatEdit->setText(settings.value("formatPattern").toString());
    settings.endGroup();
}

void MultiFileRenamerTab::saveSettings() const
{
    QSettings settings("MultiFileRenamer", "MultiFileRenamer");
    settings.beginGroup("MultiFileRenamerTab");
    settings.setValue("regexPattern", regexEdit->text());
    settings.setValue("formatPattern", formatEdit->text());
    settings.endGroup();
}

void MultiFileRenamerTab::populateTable()
{
    previewTable->setRowCount(previews.size());
    const QRegularExpression regex(regexEdit->text());
    QList<QLineEdit*> transformEdits;

    for (int row = 0; row < previews.size(); ++row) {
        FilePreview& preview = previews[row];

        // Add checkbox in column 0
        QWidget* checkboxWidget = new QWidget(previewTable);
        QHBoxLayout* checkboxLayout = new QHBoxLayout(checkboxWidget);
        checkboxLayout->setContentsMargins(0, 0, 0, 0);
        QCheckBox* checkbox = new QCheckBox(checkboxWidget);
        checkbox->setChecked(preview.selected);
        checkboxLayout->addWidget(checkbox, 0, Qt::AlignCenter);
        previewTable->setCellWidget(row, 0, checkboxWidget);

        connect(checkbox, &QCheckBox::toggled, this, [this, row](bool checked) {
            if (row >= 0 && row < previews.size()) {
                previews[row].selected = checked;
                if (previews[row].canRename) {
                    QTableWidgetItem* statusItem = previewTable->item(row, 4);
                    if (statusItem != nullptr) {
                        statusItem->setText(checked ? "Ready" : "Skipped");
                    }
                }
            }
        });

        RegexHighlightDisplay* originalDisplay = new RegexHighlightDisplay(previewTable);
        originalDisplay->setTextAndRegex(preview.originalName, regex);
        QTableWidgetItem* newNameItem = new QTableWidgetItem(preview.newName);
        QTableWidgetItem* statusItem = new QTableWidgetItem(preview.status);
        previewTable->setCellWidget(row, 1, originalDisplay);
        previewTable->setItem(row, 3, newNameItem);
        previewTable->setItem(row, 4, statusItem);

        if (preview.hasMatch && !preview.captures.isEmpty()) {
            QWidget* matchWidget = new QWidget(previewTable);
            QFormLayout* form = new QFormLayout(matchWidget);
            form->setContentsMargins(4, 2, 4, 2);
            form->setSpacing(2);

            for (int i = 0; i < preview.captures.size(); ++i) {
                QLabel* label = new QLabel(QString("{%1}").arg(i + 1), matchWidget);
                label->setToolTip(preview.captures[i]);

                QLineEdit* edit = new QLineEdit(matchWidget);
                edit->setText(preview.captureTransforms.value(i));
                edit->setPlaceholderText("s/old/new/g");
                transformEdits.append(edit);

                QPushButton* copyToAllButton = new QPushButton("->", matchWidget);
                copyToAllButton->setToolTip("Copy this transform to the same capture in all other rows");
                copyToAllButton->setFixedWidth(26);

                QWidget* transformRowWidget = new QWidget(matchWidget);
                QHBoxLayout* transformRowLayout = new QHBoxLayout(transformRowWidget);
                transformRowLayout->setContentsMargins(0, 0, 0, 0);
                transformRowLayout->setSpacing(4);
                transformRowLayout->addWidget(edit);
                transformRowLayout->addWidget(copyToAllButton);

                connect(edit, &QLineEdit::textChanged, this, [this, row, i, edit](const QString& text) {
                    if (row < 0 || row >= previews.size()) {
                        return;
                    }

                    if (i < 0 || i >= previews[row].captureTransforms.size()) {
                        return;
                    }

                    previews[row].captureTransforms[i] = text;

                    pendingFocusRow = row;
                    pendingFocusCapture = i;
                    pendingFocusCursor = edit->cursorPosition();

                    refreshPreview();
                });

                connect(copyToAllButton, &QPushButton::clicked, this, [this, row, i, edit]() {
                    if (row < 0 || row >= previews.size()) {
                        return;
                    }

                    if (i < 0 || i >= previews[row].captureTransforms.size()) {
                        return;
                    }

                    const QString value = edit->text();
                    for (int other = 0; other < previews.size(); ++other) {
                        if (other == row) {
                            continue;
                        }
                        if (i < previews[other].captureTransforms.size()) {
                            previews[other].captureTransforms[i] = value;
                        }
                    }

                    pendingFocusRow = row;
                    pendingFocusCapture = i;
                    pendingFocusCursor = edit->cursorPosition();
                    refreshPreview();
                });

                form->addRow(label, transformRowWidget);
            }

            previewTable->takeItem(row, 2);
            previewTable->setCellWidget(row, 2, matchWidget);
        } else {
            previewTable->setCellWidget(row, 2, nullptr);
            previewTable->setItem(row, 2, new QTableWidgetItem(preview.hasMatch ? "No capture groups" : "No matches"));
        }

    }

    for (int i = 0; i + 1 < transformEdits.size(); ++i) {
        QWidget::setTabOrder(transformEdits[i], transformEdits[i + 1]);
    }

    previewTable->resizeRowsToContents();

    if (pendingFocusRow >= 0 && pendingFocusCapture >= 0) {
        QTimer::singleShot(0, this, [this]() {
            if (pendingFocusRow < 0 || pendingFocusRow >= previewTable->rowCount()) {
                pendingFocusRow = -1;
                pendingFocusCapture = -1;
                pendingFocusCursor = -1;
                return;
            }

            QWidget* matchWidget = previewTable->cellWidget(pendingFocusRow, 2);
            if (matchWidget == nullptr) {
                pendingFocusRow = -1;
                pendingFocusCapture = -1;
                pendingFocusCursor = -1;
                return;
            }

            const QList<QLineEdit*> edits = matchWidget->findChildren<QLineEdit*>();
            if (pendingFocusCapture < 0 || pendingFocusCapture >= edits.size()) {
                pendingFocusRow = -1;
                pendingFocusCapture = -1;
                pendingFocusCursor = -1;
                return;
            }

            QLineEdit* edit = edits[pendingFocusCapture];
            const int cursorPos = qBound(0, pendingFocusCursor, edit->text().size());
            edit->setFocus();
            edit->setCursorPosition(cursorPos);

            pendingFocusRow = -1;
            pendingFocusCapture = -1;
            pendingFocusCursor = -1;
        });
    }
}
