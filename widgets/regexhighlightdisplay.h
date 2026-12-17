#ifndef REGEXHIGHLIGHTDISPLAY_H
#define REGEXHIGHLIGHTDISPLAY_H

#include <QRegularExpression>
#include <QTextBrowser>

class RegexHighlightDisplay : public QTextBrowser
{
public:
    explicit RegexHighlightDisplay(QWidget* parent = nullptr);

    void setTextAndRegex(const QString& text, const QRegularExpression& regex);
};

#endif // REGEXHIGHLIGHTDISPLAY_H

