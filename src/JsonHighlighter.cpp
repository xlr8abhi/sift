#include "JsonHighlighter.h"

#include "Theme.h"

namespace {
// Limit dense token highlighting per block to prevent Qt layout degradation on huge single-line JSON.
constexpr int kMaxTokenHighlightPerBlock = 3000;
}

JsonHighlighter::JsonHighlighter(QTextDocument *document)
    : QSyntaxHighlighter(document)
{
    loadColors();
}

void JsonHighlighter::loadColors()
{
    const SemanticColors c = ThemeManager::instance().colors();
    m_key = c.key;
    m_string = c.string;
    m_number = c.number;
    m_keyword = c.keyword;

    m_fmtKey = QTextCharFormat();
    m_fmtKey.setForeground(m_key);

    m_fmtString = QTextCharFormat();
    m_fmtString.setForeground(m_string);

    m_fmtNumber = QTextCharFormat();
    m_fmtNumber.setForeground(m_number);

    m_fmtKeyword = QTextCharFormat();
    m_fmtKeyword.setForeground(m_keyword);
}

void JsonHighlighter::refreshColors()
{
    loadColors();
    if (m_active)
        rehighlight();
}

void JsonHighlighter::highlightBlock(const QString &text)
{
    if (!m_active)
        return;

    const int n = text.size();
    const int effectiveN = qMin(n, kMaxTokenHighlightPerBlock);
    int i = 0;
    while (i < effectiveN) {
        const QChar ch = text.at(i);

        if (ch == '"') {
            int j = i + 1;
            while (j < n) {
                if (text.at(j) == '\\')
                    j += 2;
                else if (text.at(j) == '"')
                    break;
                else
                    ++j;
            }
            const int end = qMin(j + 1, n);
            int k = end;
            while (k < n && text.at(k).isSpace())
                ++k;
            const bool isKey = k < n && text.at(k) == ':';
            const int highlightEnd = qMin(effectiveN, end);
            setFormat(i, highlightEnd - i, isKey ? m_fmtKey : m_fmtString);
            i = end;
            continue;
        }

        if (ch.isDigit() || (ch == '-' && i + 1 < n && text.at(i + 1).isDigit())) {
            int j = i + 1;
            while (j < n && (text.at(j).isDigit() || text.at(j) == '.' || text.at(j) == 'e'
                             || text.at(j) == 'E' || text.at(j) == '+' || text.at(j) == '-'))
                ++j;
            const int highlightEnd = qMin(effectiveN, j);
            setFormat(i, highlightEnd - i, m_fmtNumber);
            i = j;
            continue;
        }

        if (ch.isLetter()) {
            int j = i + 1;
            while (j < n && text.at(j).isLetter())
                ++j;
            const QStringView word = QStringView(text).mid(i, j - i);
            if (word == u"true" || word == u"false" || word == u"null") {
                const int highlightEnd = qMin(effectiveN, j);
                setFormat(i, highlightEnd - i, m_fmtKeyword);
            }
            i = j;
            continue;
        }

        ++i;
    }
}
