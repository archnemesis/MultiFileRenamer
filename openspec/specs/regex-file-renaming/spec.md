# Regex file renaming

## Purpose

The Multi-File Renamer tab previews and applies batch renames in a selected folder using a filename regular expression, a format template, and optional capture transforms.

## Requirements

### Requirement: Choose the source folder and enter rename rules

The Multi-File Renamer SHALL load files directly inside the chosen folder in filename order and rebuild the preview when the folder, regex, format, or a capture transform changes. It SHALL save and restore the regex and format between sessions.

#### Scenario: Browse to a folder

- **WHEN** the user selects a folder with files and subfolders
- **THEN** the preview contains one row per file loaded from that folder in filename order
- **AND** subfolders and their contents are excluded

#### Scenario: Reopen the app

- **GIVEN** the user entered a regex and a format in an earlier session
- **WHEN** the tab opens in a new session
- **THEN** it restores those two inputs and prompts the user to select a folder before previewing files

### Requirement: Match original filenames and format target names

The Multi-File Renamer SHALL match the regex against each complete filename, including its extension. It SHALL build the target from the first match by expanding token-shaped placeholders in the format and trimming the result. It SHALL show the original filename, capture controls when available, proposed filename, and status before any rename is applied.

#### Scenario: Format numbered and named captures

- **GIVEN** the filename is `episode12.mkv` and the regex is `^(?<prefix>.*?)(\d+)(\..+)$`
- **WHEN** the format is `{prefix}_renamed_{2}{3}`
- **THEN** the proposed filename is `episode_renamed_12.mkv`

#### Scenario: Use the whole match and expand an unknown placeholder

- **GIVEN** the filename is `episode12.mkv` and the regex is `\d+`
- **WHEN** the format is ` {0}{missing}.mkv `
- **THEN** the proposed filename is `12.mkv`, using the whole first match, an empty value for the unknown capture, and no surrounding whitespace

#### Scenario: Preview multiple matches in one filename

- **GIVEN** the filename is `part12-part34.mkv`, the regex is `(\d+)`, and the format is `{1}.mkv`
- **WHEN** the preview is rebuilt
- **THEN** the original filename displays highlights for `12` and `34`
- **AND** the capture editor for `{1}` shows the first match's captured text in its tooltip
- **AND** the proposed filename is `12.mkv`

#### Scenario: The regex cannot propose a name

- **WHEN** the regex is empty, invalid, or fails to match a filename
- **THEN** the corresponding row has a blank proposed filename and shows `Enter a regex.`, `Invalid regex` with the error detail, or `No match`, respectively

### Requirement: Transform individual captures

The Multi-File Renamer SHALL accept an optional `s/pattern/replacement/flags` substitution per numbered capture and file, with any non-space delimiter. Replacement backreferences such as `\1` refer to groups in the substitution pattern. The `i` flag makes the substitution case-insensitive. A substitution replaces all matches with or without `g`. An empty transform uses the captured text as-is.

#### Scenario: Use a transformed numbered capture and its raw named value

- **GIVEN** the regex `(?<label>[^.]+)` captures `a_a_A` from `a_a_A.txt` and the format is `{1}-{label}.txt`
- **WHEN** the user enters `s/a/b/i` for capture `{1}`
- **THEN** the preview shows `b_b_b-a_a_A.txt`

#### Scenario: Edit a transform in one file

- **WHEN** the user edits a transform on a row
- **THEN** the edit affects that row's capture

#### Scenario: Copy a transform to other files

- **WHEN** the user clicks the `->` button beside a transform
- **THEN** the transform is copied to the same capture position in each other row that has it, and the preview is rebuilt

#### Scenario: Enter an invalid transform

- **WHEN** an edited transform has invalid substitution syntax or an invalid regex
- **THEN** the row shows `Invalid transform for {n}` for the first invalid numbered capture and has a blank proposed filename

### Requirement: Check proposed targets and select files to rename

The Multi-File Renamer SHALL make a row eligible only when its proposed name is nonempty, differs from the original name, contains neither `/` nor `\`, has yet to be accepted for an earlier row, and does not already exist in the selected folder. The preview SHALL indicate the first applicable status in that order. Rows SHALL start checked on each preview rebuild. The `Rename Files` button SHALL be enabled whenever the preview contains an eligible row.

#### Scenario: Reject a proposed name

- **WHEN** a proposed name is empty, equals the original name, or contains a path separator
- **THEN** the row shows `New name is empty`, `Unchanged`, or `Invalid file name`, respectively, and is excluded from the rename

#### Scenario: Two rows propose the same available name

- **WHEN** two rows propose the same available filename
- **THEN** the first eligible row shows `Ready` and the later row shows `Duplicate target name`
- **AND** unchecking the first row changes its status to `Skipped` and leaves the later duplicate ineligible

#### Scenario: A proposed name is already present on disk

- **WHEN** a row proposes a different name that already exists in the selected folder
- **THEN** the row shows `Target already exists`, even if another row would rename the file occupying that name

### Requirement: Apply checked and eligible renames

The Multi-File Renamer SHALL attempt each checked, eligible rename in preview order within the selected folder. It SHALL continue after individual filesystem failures, rescan the folder, rebuild the preview, and show a result with the number of successful renames and details of individual failures.

#### Scenario: Apply a batch with a skipped row and a failure

- **GIVEN** the preview contains checked eligible rows and an unchecked row
- **WHEN** the user clicks `Rename Files` and a filesystem rename fails
- **THEN** the app attempts the other checked eligible rows and skips the unchecked row
- **AND** the refreshed preview reflects the folder contents after the attempts
- **AND** the result lists the number of successful renames and the original and target names for each failed attempt
