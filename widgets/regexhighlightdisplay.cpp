#include "regexhighlightdisplay.h"

#include <algorithm>
#include <QColor>
#include <QFontDatabase>
#include <QList>
#include <QSizePolicy>

namespace {
struct HighlightStyle {
    QColor background;
    QColor border;
    QColor text;
};

HighlightStyle styleForIndex(int index, bool isDarkMode)
{
    if (isDarkMode) {
        static const QList<QColor> darkPalette = {
            QColor("#5B3232"),
            QColor("#2F4A66"),
            QColor("#36563A"),
            QColor("#66552D"),
            QColor("#4A3A63"),
            QColor("#2F5A58")
        };

        const QColor bg = darkPalette[index % darkPalette.size()];
        return {bg, bg.lighter(140), QColor("#F2F2F2")};
    }

    static const QList<QColor> lightPalette = {
        QColor("#FFE7E7"),
        QColor("#E7F3FF"),
        QColor("#E9FBE7"),
        QColor("#FFF4D6"),
        QColor("#EFE7FF"),
        QColor("#E7FBF8")
    };

    const QColor bg = lightPalette[index % lightPalette.size()];
    return {bg, bg.darker(120), QColor("#1F1F1F")};
}
}

RegexHighlightDisplay::RegexHighlightDisplay(QWidget* parent)
    : QTextBrowser(parent)
{
    setReadOnly(true);
    setFrameStyle(QFrame::NoFrame);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setTextInteractionFlags(Qt::NoTextInteraction);
    setLineWrapMode(QTextEdit::NoWrap);
    document()->setDocumentMargin(1.0);

    QFont monospace = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    setFont(monospace);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(fontMetrics().height() + 6);
}

void RegexHighlightDisplay::setTextAndRegex(const QString& text, const QRegularExpression& regex)
{
    if (!regex.isValid() || regex.pattern().isEmpty()) {
        setPlainText(text);
        return;
    }

    struct Span {
        int start;
        int end;
        QColor color;
    };

    QVector<Span> spans;
    int colorIndex = 0;
    const bool isDarkMode = palette().color(QPalette::Window).lightness() <
                            palette().color(QPalette::WindowText).lightness();

    QRegularExpressionMatchIterator matches = regex.globalMatch(text);
    while (matches.hasNext()) {
        const QRegularExpressionMatch match = matches.next();
        if (!match.hasMatch()) {
            continue;
        }

        for (int i = 1; i <= match.lastCapturedIndex(); ++i) {
            const int start = match.capturedStart(i);
            const int end = match.capturedEnd(i);
            if (start < 0 || end <= start) {
                continue;
            }

            spans.append({start, end, styleForIndex(colorIndex++, isDarkMode).background});
        }
    }

    if (spans.isEmpty()) {
        setPlainText(text);
        return;
    }

    std::sort(spans.begin(), spans.end(), [](const Span& lhs, const Span& rhs) {
        if (lhs.start == rhs.start) {
            return lhs.end < rhs.end;
        }
        return lhs.start < rhs.start;
    });

    QString html;
    int cursor = 0;

    for (const Span& span : spans) {
        const int start = span.start;
        const int end = span.end;
        if (start < cursor || end < start) {
            continue;
        }

        html += text.mid(cursor, start - cursor).toHtmlEscaped();

        const QColor border = isDarkMode ? span.color.lighter(120) : span.color.darker(120);
        const QColor textColor = isDarkMode ? QColor("#F2F2F2") : QColor("#1F1F1F");
        const QString matchText = text.mid(start, end - start).toHtmlEscaped();
        html += QString("<span style=\"background:%1;border:1px solid %2;color:%3;border-radius:2px;\">%4</span>")
                    .arg(span.color.name(), border.name(), textColor.name(), matchText);

        cursor = end;
    }

    html += text.mid(cursor).toHtmlEscaped();
    setHtml(html);
}


