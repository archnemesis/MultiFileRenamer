#include "instructionstab.h"

#include <QTextBrowser>
#include <QVBoxLayout>

InstructionsTab::InstructionsTab(QWidget* parent)
    : QWidget(parent)
{
    QTextBrowser* browser = new QTextBrowser(this);
    browser->setOpenExternalLinks(true);

    browser->setHtml(R"html(
<html><body style="font-family: sans-serif;">

<h1>Multi File Renamer &mdash; Help</h1>
<p>This application has two tools for batch-renaming files: the
<b>Multi-File Renamer</b> (regex-based) and the <b>TV Show Renamer</b>
(episode-lookup based). Both work on a single chosen folder and always
show a preview before anything is renamed.</p>

<hr>

<h2>Multi-File Renamer tab</h2>
<p>Renames every file in a folder by matching a regular expression against
each file name, then building a new name from a format string.</p>

<ol>
<li><b>Folder</b> &mdash; click <i>Browse...</i> to choose the folder whose
files you want to rename. All files directly inside that folder are
loaded (subfolders are not scanned).</li>
<li><b>Regex</b> &mdash; a standard <a href="https://doc.qt.io/qt-6/qregularexpression.html">Perl-compatible
regular expression (PCRE)</a> that is matched against each file name.
Parenthesized groups <code>( ... )</code> become numbered <i>captures</i>
that you can reuse in the Format field.
<br>Example: <code>^(.*?)(\d+)(\..+)$</code> captures the text before a
number, the number itself, and the extension.</li>
<li><b>Format</b> &mdash; the template used to build each new file name.
Insert a capture with <code>{1}</code>, <code>{2}</code>, etc. (1-based,
matching the order of the parentheses in the regex). Anything else in the
format string is copied through literally.
<br>Example: with the regex above, <code>{1}_renamed_{2}{3}</code> turns
<code>episode12.mkv</code> into <code>episode_renamed_12.mkv</code>.
<br>Named groups also work: if your regex has <code>(?&lt;name&gt;...)</code>,
you can reference it as <code>{name}</code> instead of a number.</li>
</ol>

<h3>Preview table</h3>
<p>As soon as a folder, regex, and format are set, every file is
previewed in a table with these columns:</p>
<ul>
<li><b>Checkbox</b> &mdash; untick to exclude a file from the rename even
if it matched and is otherwise ready.</li>
<li><b>Original Name</b> &mdash; the current file name, with the part(s)
that matched the regex highlighted.</li>
<li><b>Matches Found</b> &mdash; one text box per numbered capture from the
first regex match. Hover over the capture label to see the original captured
text. Use the box to enter a transform and the <b>-&gt;</b> button to copy it.</li>
<li><b>New Name</b> &mdash; the resulting file name after applying the
format and any transforms.</li>
<li><b>Status</b> &mdash; explains why a file will or won't be renamed,
e.g. <code>Ready</code>, <code>No match</code>, <code>Invalid regex</code>,
<code>Unchanged</code>, <code>Duplicate target name</code>,
<code>Target already exists</code>, or <code>Skipped</code> (unchecked).</li>
</ul>

<h3>Per-capture transforms</h3>
<p>Use an optional <b>sed-style substitution</b> such as
<code>s/pattern/replacement/flags</code> to edit a captured value before
inserting it into the new name with a numbered placeholder such as
<code>{1}</code>. Named placeholders such as <code>{name}</code> use the
original captured text.</p>
<ul>
<li>Use a non-space character after the leading <code>s</code> as the
delimiter. Use the same delimiter after the pattern and the replacement.</li>
<li>The substitution pattern is a regular expression. Use
<code>\1</code>, <code>\2</code>, and so on in the replacement to refer to
groups in that pattern.</li>
<li>Add <code>i</code> after the final delimiter for case-insensitive
matching. The substitution replaces every match with or without
<code>g</code>. For example, <code>s/_/ /</code> replaces every underscore
in the capture with a space.</li>
<li>Leave the box empty to use the original captured text. An invalid
substitution clears the proposed name and shows
<code>Invalid transform for {n}</code> for the affected capture.</li>
</ul>
<p>Editing a transform updates that capture for the current row. Click
the adjacent <b>-&gt;</b> button to copy it to the same numbered capture
in every other row that has one. The preview updates as you edit or copy
transforms.</p>

<h3>Renaming</h3>
<p>Click <b>Rename Files</b> to apply the rename to every checked file
whose status is <code>Ready</code>. The folder is rescanned and the
preview refreshes afterward. Any failures are listed in a summary dialog.</p>

<hr>

<h2>TV Show Renamer tab</h2>
<p>Renames episode files to match a TV show's real episode titles, looked
up online via the <a href="https://www.tvmaze.com/api">TVmaze</a> API
(no account or API key needed).</p>

<ol>
<li><b>Folder</b> &mdash; click <i>Browse...</i> to choose the folder
containing the episode files to rename. The table lists files directly in
that folder in filename order. Each row starts on <code>(Skip this file)</code>
when you choose a folder, even if episodes are already loaded.</li>
<li><b>Search for Show...</b> &mdash; opens a dialog where you type the
show's name and press <b>Search</b> or Enter. Results include premiere
years when available. Select a show and click <b>OK</b>.</li>
<li><b>Season</b> &mdash; the app selects the first available season.
Choosing a different season clears the current episode choices while
the new list loads. Only positive-numbered seasons and episodes appear,
in the order TVmaze returns them. Episode choices show the season, number,
and title, as in <code>S02E07 - Episode Title</code>.</li>
<li><b>Format</b> &mdash; use these tokens to build each new filename.
<ul>
<li><code>{show}</code> &mdash; show name</li>
<li><code>{season}</code> &mdash; season number, e.g. <code>2</code></li>
<li><code>{season_padded}</code> &mdash; season number padded to at least
two digits, e.g. <code>02</code></li>
<li><code>{episode}</code> &mdash; episode number, e.g. <code>7</code></li>
<li><code>{episode_padded}</code> &mdash; episode number padded to at least
two digits, e.g. <code>07</code></li>
<li><code>{title}</code> &mdash; episode title</li>
<li><code>{ext}</code> &mdash; the original filename's last extension,
including the dot, or empty if the file has no extension.
For <code>recording.en.mkv</code>, this is <code>.mkv</code>.</li>
</ul>
The default format is <code>{episode_padded} {title}{ext}</code>.</li>
</ol>
<p>The search dialog or TV Show Renamer tab reports lookup failures and
empty results. A season with no usable episodes shows an episode count
of zero.</p>

<h3>Assigning episodes to files</h3>
<p>When episodes load for a newly selected show or season and the table
already contains files, the app assigns the first returned episode to the
first file, the second episode to the second file, and so on. Extra files
stay on <code>(Skip this file)</code>.</p>
<p>Use each row's dropdown to choose an episode or select
<code>(Skip this file)</code> to leave its preview blank and skip it in the
batch. The <b>New Name</b> preview updates as you change an assignment or
edit the format.</p>
<p>Click <b>Remove</b> to take a file out of the current table. The file
stays on disk, and the app reassigns episodes to the remaining rows by
position.</p>

<h3>Filename cleanup</h3>
<ul>
<li>The app trims surrounding whitespace and trailing periods. It replaces
characters with codes below 32 and <code>&lt;&gt;:"/\|?*</code> with
underscores. With the default format, episode 7 titled
<code>First: Contact?</code> becomes <code>07 First_ Contact_.mkv</code>
for a <code>.mkv</code> file.</li>
<li>Reserved device names before the first dot get a leading underscore,
regardless of case. This applies to <code>CON</code>, <code>PRN</code>,
<code>AUX</code>, <code>NUL</code>, <code>COM1</code> through
<code>COM9</code>, and <code>LPT1</code> through <code>LPT9</code>.
For example, <code>con.txt</code> becomes <code>_con.txt</code>.</li>
<li>Names longer than 255 UTF-16 code units are shortened, and any
trailing spaces or periods are removed again. A name that cleans up to
an empty string becomes <code>unnamed</code>.</li>
</ul>

<h3>Renaming</h3>
<p><b>Rename Files</b> is available when the table contains a file and
an episode list is loaded with at least one episode. The app attempts
assigned rows in table order and checks each target just before renaming.
A target occupied by the original file or by an earlier rename in the
batch is reported as <code>Target already exists</code>.</p>
<p>The app continues after individual errors. It rescans the folder,
brings back any files removed only from the table, and reassigns episodes
by position. The <b>Rename Result</b> dialog lists the number of successful
renames and any errors.</p>

</body></html>
)html");

    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->addWidget(browser);
}
