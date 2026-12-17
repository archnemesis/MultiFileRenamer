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
<li><b>Matches Found</b> &mdash; one text box per capture group, pre-filled
with the exact text that group matched in this file. Each box also has an
optional <i>transform</i> (see below) and a <b>-&gt;</b> button.</li>
<li><b>New Name</b> &mdash; the resulting file name after applying the
format and any transforms.</li>
<li><b>Status</b> &mdash; explains why a file will or won't be renamed,
e.g. <code>Ready</code>, <code>No match</code>, <code>Invalid regex</code>,
<code>Unchanged</code>, <code>Duplicate target name</code>,
<code>Target already exists</code>, or <code>Skipped</code> (unchecked).</li>
</ul>

<h3>Per-capture transforms</h3>
<p>Each capture's text box accepts an optional
<b>sed-style substitution</b>: <code>s/pattern/replacement/flags</code>.
This lets you tweak just that one captured piece before it's inserted into
the new name, without changing the main regex.</p>
<ul>
<li><code>pattern</code> and <code>replacement</code> are separated by a
delimiter character (normally <code>/</code>, but any non-space character
right after the leading <code>s</code> can be used).</li>
<li><code>pattern</code> is itself a regular expression; the
<code>replacement</code> can reference its own captures with
<code>\1</code>, <code>\2</code>, etc.</li>
<li><b>Flags</b> (after the final delimiter): <code>i</code> = case
insensitive match, <code>g</code> = replace every occurrence instead of
just the first.</li>
<li>Example: typing <code>s/_/ /g</code> in a capture's box replaces every
underscore in that capture with a space before it's used in the new name.</li>
<li>Leave the box empty to use the capture unchanged.</li>
</ul>
<p>Editing the transform on the <b>first row</b> automatically copies that
same transform to the matching capture on every other row, so you can set
it once for the whole batch. Use the <b>-&gt;</b> button next to any single
row's box to copy just that row's transform to all the others (useful when
you've tweaked one row and want to broadcast the change instead of
starting from row 1).</p>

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
containing the episode files to rename.</li>
<li><b>Search for Show...</b> &mdash; opens a dialog where you type the
show's name and press Search (or Enter). Results come from TVmaze; pick
the correct show from the list and click OK.</li>
<li><b>Season</b> &mdash; once a show is selected, its available seasons
are loaded into this dropdown. Choosing a season loads that season's
episode list from TVmaze.</li>
<li><b>Format</b> &mdash; the template used to build each new file name.
Available tokens:
<ul>
<li><code>{show}</code> &mdash; show name</li>
<li><code>{season}</code> &mdash; season number, e.g. <code>2</code></li>
<li><code>{season_padded}</code> &mdash; zero-padded season, e.g. <code>02</code></li>
<li><code>{episode}</code> &mdash; episode number, e.g. <code>7</code></li>
<li><code>{episode_padded}</code> &mdash; zero-padded episode, e.g. <code>07</code></li>
<li><code>{title}</code> &mdash; episode title</li>
<li><code>{ext}</code> &mdash; original file extension, including the dot
(e.g. <code>.mkv</code>)</li>
</ul>
The default format is <code>{episode_padded} {title}{ext}</code>, which
produces names like <code>07 The One With The Reunion.mkv</code>.</li>
</ol>

<h3>Assigning episodes to files</h3>
<p>Every file in the folder gets its own row with an episode dropdown.
Pick the matching episode for each file (or leave it set to
<code>(Skip this file)</code> to exclude it). The <b>New Name</b> column
updates live as you assign episodes or edit the format string, so you can
check the result before renaming. File names are automatically cleaned of
characters that aren't valid on the filesystem (such as <code>: * ? " &lt; &gt; |</code>).</p>

<h3>Renaming</h3>
<p>Click <b>Rename Files</b> to rename every row that has an episode
assigned. Rows still set to <code>(Skip this file)</code> are left alone.
If a computed name is empty or a file with that name already exists, that
row is reported as an error instead of being renamed, and the rest still
proceed. The folder is rescanned afterward and a summary dialog reports
how many files were renamed.</p>

</body></html>
)html");

    QVBoxLayout* rootLayout = new QVBoxLayout(this);
    rootLayout->addWidget(browser);
}
