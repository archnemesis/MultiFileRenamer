# TV show file renaming

## Purpose

The TV Show Renamer tab uses TVmaze episode metadata to preview and apply episode filenames for files in a selected folder.

## Requirements

### Requirement: Find a show and load season episodes

The TV Show Renamer SHALL search TVmaze by a nonblank show name, let the user select a result, and retrieve the selected show's seasons and episodes. It SHALL offer positive-numbered seasons in the returned order, select the first available season by default, and offer positive-numbered episodes from the active season in the order returned by TVmaze.

#### Scenario: Search for and select a show

- **WHEN** the user enters a show name and presses Search or Enter
- **THEN** the search dialog lists matching show names with their premiere years when available
- **WHEN** the user confirms one of the results
- **THEN** the tab loads the show's seasons and then loads the episodes for the first available season

#### Scenario: Change seasons

- **WHEN** the user selects a different season
- **THEN** the tab clears the previous episode choices while loading and then offers the selected season's episodes as `S02E07 - Episode Title` entries using their season, number, and title

#### Scenario: A lookup cannot supply results

- **WHEN** TVmaze returns no usable search results or seasons
- **THEN** the search dialog or tab reports the empty result

#### Scenario: A lookup fails

- **WHEN** a search, season, or episode request fails
- **THEN** the search dialog or tab reports the failure for that operation

#### Scenario: The selected season has no usable episodes

- **WHEN** an episode lookup succeeds with no positive-numbered episodes for the selected season
- **THEN** the tab shows an episode count of zero and disables `Rename Files`

### Requirement: Assign episodes to files and preview names

The TV Show Renamer SHALL list the selected folder's direct files in filename order. Each row SHALL offer an episode dropdown and a Remove action. The preview SHALL update when the user changes a row's assignment or the format, and the preview for `(Skip this file)` SHALL be blank.

#### Scenario: Select a folder and assign an episode manually

- **WHEN** the user chooses a folder
- **THEN** its files initially show `(Skip this file)`, including when an episode list is already available
- **WHEN** the user chooses an episode for a file and edits the format
- **THEN** the row displays the filename computed from the selected episode and current format

#### Scenario: A new episode list fills rows by position

- **GIVEN** the tab already lists files from the selected folder
- **WHEN** episodes for a newly selected show or season load
- **THEN** the tab assigns the first returned episode to the first file, the second to the second file, and continues by position
- **AND** files beyond the episode list stay on `(Skip this file)`

#### Scenario: Remove a row from the batch

- **WHEN** the user clicks Remove on a row
- **THEN** the file is excluded from the current table without being deleted from disk
- **AND** the remaining rows are rebuilt and matched to the available episode list by position

### Requirement: Format TV filenames

The TV Show Renamer SHALL use `{episode_padded} {title}{ext}` as its default format. It SHALL substitute `{show}`, `{season}`, `{season_padded}`, `{episode}`, `{episode_padded}`, `{title}`, and `{ext}`. Padded numbers have at least two digits. `{ext}` is the original filename's final suffix including its dot, or empty when the file has no suffix. Other template text passes through to filename cleanup.

#### Scenario: Use the default format with a file extension

- **GIVEN** the original filename is `recording.en.mkv` and the selected episode is number 7 with the title `First: Contact?`
- **WHEN** the default format is previewed
- **THEN** the proposed filename is `07 First_ Contact_.mkv`

### Requirement: Sanitize TV filenames

The tab SHALL trim the formatted text, replace characters with codes below 32 and the characters `<>:"/\|?*` with underscores, trim again, and remove trailing spaces and periods. It SHALL prefix an underscore for reserved device names in the part before the first dot, ignoring case. It SHALL truncate to 255 UTF-16 code units and strip trailing spaces and periods again after truncation. An empty result SHALL become `unnamed`.

#### Scenario: Clean a reserved device name

- **WHEN** the trimmed name before the first dot is `CON`, `PRN`, `AUX`, `NUL`, `COM1` through `COM9`, or `LPT1` through `LPT9` in any letter case
- **THEN** the preview prefixes the filename with `_`, including when it contains an extension
- **AND** a formatted name of ` con.txt ` becomes `_con.txt`

#### Scenario: Clean an empty name

- **WHEN** the format produces only spaces and periods
- **THEN** the proposed filename is `unnamed`

#### Scenario: Limit a long name

- **WHEN** a cleaned filename exceeds 255 UTF-16 code units
- **THEN** the preview uses the first 255 code units and strips any resulting trailing spaces or periods

### Requirement: Apply episode renames and report the outcome

The TV Show Renamer SHALL enable `Rename Files` when at least one file and at least one episode are loaded. On click, it SHALL attempt assigned rows in table order within the selected folder, checking for an existing target at the time of each attempt. It SHALL report existing targets and filesystem rename failures, continue through the batch, rescan the folder, and show the success count and individual errors. The rescan SHALL rebuild episode assignments by position.

#### Scenario: Skip unassigned files and handle a competing target

- **GIVEN** one file is set to `(Skip this file)` and two assigned files propose the same initially available name
- **WHEN** the user clicks `Rename Files` and the first attempt for that name succeeds
- **THEN** the unassigned file is skipped and the second attempt for that name is rejected as `Target already exists`
- **AND** the result counts the success and reports the occupied target

#### Scenario: A row already has its proposed filename

- **GIVEN** an assigned row's proposed filename equals its original filename
- **WHEN** the user clicks `Rename Files`
- **THEN** the row is reported as `Target already exists` and processing continues

#### Scenario: Rebuild the table after a batch

- **WHEN** a rename batch finishes
- **THEN** the tab reloads the folder, including any files previously removed only from the table
- **AND** it assigns episodes to the freshly ordered rows by position
