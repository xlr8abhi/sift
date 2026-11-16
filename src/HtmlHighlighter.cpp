#include "HtmlHighlighter.h"

#include "Theme.h"

#include <QGuiApplication>
#include <QPalette>
#include <QSet>
#include <QStringView>
#include <QTextCharFormat>

namespace {

enum State { Text = 0, Comment = 1, InTag = 2, RawScript = 3, InDouble = 4, InSingle = 5, RawStyle = 6 };
enum Kind { Other = 0, Script = 1, Style = 2 };

// Max characters highlighted with dense tokenization per line/block.
// Beyond this, unreadable minified blobs (e.g. hydration bundles, huge geoJSON strings)
// are left unhighlighted so Qt QTextLayout doesn't choke on tens of thousands of format ranges.
constexpr int kMaxTokenHighlightPerBlock = 3000;

bool isNameChar(QChar c)
{
    return c.isLetterOrNumber() || c == '-' || c == ':' || c == '_' || c == '.';
}

}

HtmlHighlighter::HtmlHighlighter(QTextDocument *document)
    : QSyntaxHighlighter(document)
{
    loadColors();
}

const QTextCharFormat &HtmlHighlighter::fmt(const QColor &color)
{
    auto it = m_formats.find(color.rgba());
    if (it == m_formats.end()) {
        QTextCharFormat format;
        format.setForeground(color);
        it = m_formats.insert(color.rgba(), format);
    }
    return it.value();
}

void HtmlHighlighter::loadColors()
{
    m_formats.clear();
    const SemanticColors c = ThemeManager::instance().colors();

    auto makeFmt = [](const QColor &col, bool italic = false) {
        QTextCharFormat format;
        format.setForeground(col);
        if (italic)
            format.setFontItalic(true);
        return format;
    };

    m_tag = c.keyword;
    m_fmtTag = makeFmt(c.keyword);

    m_attr = c.key;
    m_fmtAttr = makeFmt(c.key);

    m_value = c.string;
    m_fmtValue = makeFmt(c.string);

    m_doctype = c.orange;
    m_fmtDoctype = makeFmt(c.orange);

    m_entity = c.number;
    m_fmtEntity = makeFmt(c.number);

    m_accent = c.accent;
    m_fmtAccent = makeFmt(c.accent);

    m_purple = c.purple;
    m_fmtPurple = makeFmt(c.purple);

    m_dim = QGuiApplication::palette().color(QPalette::PlaceholderText);
    m_fmtDim = makeFmt(m_dim);
    m_fmtComment = makeFmt(m_dim, true);
}

void HtmlHighlighter::refreshColors()
{
    loadColors();
    rehighlight();
}

void HtmlHighlighter::entities(const QString &text, int from, int to)
{
    int i = text.indexOf('&', from);
    while (i >= 0 && i < to) {
        int j = i + 1;
        while (j < to && (text.at(j).isLetterOrNumber() || text.at(j) == '#'))
            ++j;
        if (j < to && text.at(j) == ';' && j > i + 1)
            setFormat(i, j - i + 1, m_fmtEntity);
        i = text.indexOf('&', i + 1);
    }
}

void HtmlHighlighter::highlightJs(const QString &t, int from, int to, int &sub)
{
    const int effectiveTo = qMin(to, from + kMaxTokenHighlightPerBlock);

    static const QSet<QStringView> keywords = {
        u"var", u"let", u"const", u"function", u"return", u"if", u"else", u"for", u"while", u"do",
        u"switch", u"case", u"break", u"continue", u"new", u"delete", u"typeof", u"instanceof", u"in", u"of",
        u"void", u"throw", u"try", u"catch", u"finally", u"class", u"extends", u"super", u"import", u"export",
        u"default", u"from", u"as", u"async", u"await", u"yield", u"static", u"get", u"set", u"with", u"debugger"
    };
    static const QSet<QStringView> literals = {
        u"true", u"false", u"null", u"undefined", u"this", u"NaN", u"Infinity"
    };
    static const QSet<QStringView> beforeRegex = {
        u"return", u"typeof", u"case", u"in", u"of", u"delete", u"void", u"throw", u"instanceof", u"new", u"else", u"do"
    };
    static constexpr QLatin1StringView regexPreceders(";,(=:[!&|?{}+-*%<>~^");

    auto paint = [this](int start, int end, const QTextCharFormat &f) {
        setFormat(start, end - start, f);
    };

    auto closes = [&](int at, QChar quote, int limit) {
        int j = at;
        while (j < limit) {
            if (t.at(j) == '\\') {
                j += 2;
                continue;
            }
            if (t.at(j) == quote)
                return j + 1;
            ++j;
        }
        return limit;
    };

    int i = from;
    QChar prev = ';'; // last significant character, decides between a regex and a division
    while (i < effectiveTo) {
        if (sub == 1) {
            const int end = t.indexOf("*/", i);
            if (end < 0 || end + 2 > to) {
                setFormat(i, effectiveTo - i, m_fmtComment);
                return;
            }
            const int highlightEnd = qMin(effectiveTo, end + 2);
            setFormat(i, highlightEnd - i, m_fmtComment);
            i = end + 2;
            sub = 0;
            continue;
        }
        if (sub == 2) {
            const int end = closes(i, '`', to);
            const int highlightEnd = qMin(effectiveTo, end);
            paint(i, highlightEnd, m_fmtValue);
            if (end <= to && end > i && t.at(end - 1) == '`' && !(end - 2 >= i && t.at(end - 2) == '\\')) {
                sub = 0;
                prev = '0';
            }
            i = end;
            continue;
        }

        const QChar c = t.at(i);
        const QChar next = i + 1 < effectiveTo ? t.at(i + 1) : QChar();
        if (c.isSpace()) {
            ++i;
        } else if (c == '/' && next == '/') {
            setFormat(i, effectiveTo - i, m_fmtComment);
            return;
        } else if (c == '/' && next == '*') {
            sub = 1;
            const int end = t.indexOf("*/", i + 2);
            if (end < 0 || end + 2 > to) {
                setFormat(i, effectiveTo - i, m_fmtComment);
                return;
            }
            const int highlightEnd = qMin(effectiveTo, end + 2);
            setFormat(i, highlightEnd - i, m_fmtComment);
            i = end + 2;
            sub = 0;
        } else if (c == '"' || c == '\'') {
            const int end = closes(i + 1, c, to);
            const int highlightEnd = qMin(effectiveTo, end);
            paint(i, highlightEnd, m_fmtValue);
            i = end;
            prev = '0';
        } else if (c == '`') {
            paint(i, i + 1, m_fmtValue);
            ++i;
            sub = 2;
        } else if (c.isDigit() || (c == '.' && next.isDigit())) {
            int j = i + 1;
            while (j < effectiveTo && (t.at(j).isLetterOrNumber() || t.at(j) == '.' || t.at(j) == '_'))
                ++j;
            paint(i, j, m_fmtEntity);
            i = j;
            prev = '0';
        } else if (c.isLetter() || c == '_' || c == '$') {
            int j = i + 1;
            while (j < effectiveTo && (t.at(j).isLetterOrNumber() || t.at(j) == '_' || t.at(j) == '$'))
                ++j;
            const QStringView word = QStringView(t).mid(i, j - i);
            int k = j;
            while (k < effectiveTo && t.at(k) == ' ')
                ++k;
            if (keywords.contains(word))
                paint(i, j, m_fmtTag);
            else if (literals.contains(word))
                paint(i, j, m_fmtDoctype);
            else if (k < effectiveTo && t.at(k) == '(')
                paint(i, j, m_fmtAccent);
            prev = beforeRegex.contains(word) ? ';' : 'a';
            i = j;
        } else if (c == '/' && regexPreceders.contains(prev)) {
            // regex literal: up to the closing slash that is not escaped or inside [...]
            int j = i + 1;
            bool inClass = false;
            bool found = false;
            while (j < effectiveTo) {
                const QChar d = t.at(j);
                if (d == '\\') {
                    j += 2;
                    continue;
                }
                if (d == '[')
                    inClass = true;
                else if (d == ']')
                    inClass = false;
                else if (d == '/' && !inClass) {
                    found = true;
                    break;
                }
                ++j;
            }
            if (found) {
                ++j;
                while (j < effectiveTo && t.at(j).isLetter())
                    ++j;
                paint(i, j, m_fmtPurple);
                i = j;
                prev = '0';
            } else {
                ++i;
                prev = '/';
            }
        } else {
            prev = (c == ')' || c == ']') ? '0' : c;
            ++i;
        }
    }
}

void HtmlHighlighter::highlightCss(const QString &t, int from, int to, int &sub)
{
    const int effectiveTo = qMin(to, from + kMaxTokenHighlightPerBlock);

    bool comment = sub & 1;
    int depth = sub >> 1;

    // colours the value part of a declaration
    auto value = [&](int start, int end) {
        int i = start;
        while (i < end) {
            const QChar c = t.at(i);
            if (c == '"' || c == '\'') {
                int j = t.indexOf(c, i + 1);
                j = (j < 0 || j >= end) ? end : j + 1;
                setFormat(i, j - i, m_fmtValue);
                i = j;
            } else if (c == '#' || c.isDigit() || ((c == '.' || c == '-') && i + 1 < end && t.at(i + 1).isDigit())) {
                int j = i + 1;
                while (j < end && (t.at(j).isLetterOrNumber() || t.at(j) == '.' || t.at(j) == '%'))
                    ++j;
                setFormat(i, j - i, m_fmtEntity);
                i = j;
            } else if (c == '!') {
                int j = i + 1;
                while (j < end && t.at(j).isLetter())
                    ++j;
                setFormat(i, j - i, m_fmtDoctype);
                i = j;
            } else if (c.isLetter() || c == '-') {
                int j = i + 1;
                while (j < end && (t.at(j).isLetterOrNumber() || t.at(j) == '-'))
                    ++j;
                setFormat(i, j - i, j < end && t.at(j) == '(' ? m_fmtAccent : m_fmtValue);
                i = j;
            } else {
                ++i;
            }
        }
    };

    int i = from;
    while (i < effectiveTo) {
        if (comment) {
            const int end = t.indexOf("*/", i);
            if (end < 0 || end + 2 > to) {
                setFormat(i, effectiveTo - i, m_fmtComment);
                return;
            }
            const int highlightEnd = qMin(effectiveTo, end + 2);
            setFormat(i, highlightEnd - i, m_fmtComment);
            i = end + 2;
            comment = false;
            continue;
        }

        const QChar c = t.at(i);
        if (c.isSpace()) {
            ++i;
        } else if (c == '/' && i + 1 < effectiveTo && t.at(i + 1) == '*') {
            comment = true;
            i += 2;
        } else if (c == '{' || c == '}' || c == ';') {
            setFormat(i, 1, m_fmtDim);
            if (c == '{')
                depth = qMin(depth + 1, 60);
            else if (c == '}')
                depth = qMax(0, depth - 1);
            ++i;
        } else {
            // one segment: up to { } ; or a comment, skipping quoted text
            int j = i;
            while (j < effectiveTo) {
                const QChar d = t.at(j);
                if (d == '"' || d == '\'') {
                    const int q = t.indexOf(d, j + 1);
                    j = (q < 0 || q >= effectiveTo) ? effectiveTo : q + 1;
                    continue;
                }
                if (d == '{' || d == '}' || d == ';' || (d == '/' && j + 1 < effectiveTo && t.at(j + 1) == '*'))
                    break;
                ++j;
            }
            const QChar term = j < effectiveTo ? t.at(j) : QChar();
            const QString segment = t.mid(i, j - i);
            if (c == '@') {
                int k = i + 1;
                while (k < j && (t.at(k).isLetterOrNumber() || t.at(k) == '-'))
                    ++k;
                setFormat(i, k - i, m_fmtTag);
                value(k, j);
            } else if (term == '{' || (term.isNull() && (depth == 0 || !segment.contains(':')))) {
                setFormat(i, j - i, m_fmtAccent);
            } else {
                const int colon = segment.indexOf(':');
                if (colon < 0) {
                    setFormat(i, j - i, m_fmtAttr);
                } else {
                    setFormat(i, colon, m_fmtAttr);
                    setFormat(i + colon, 1, m_fmtDim);
                    value(i + colon + 1, j);
                }
            }
            i = j;
        }
    }
    sub = (depth << 1) | (comment ? 1 : 0);
}

void HtmlHighlighter::highlightBlock(const QString &text)
{
    const int previous = qMax(0, previousBlockState());
    int state = previous % 10;
    int kind = (previous / 10) % 10;
    int sub = previous / 100;
    const int n = text.size();
    int i = 0;

    // Per-line highlight clamp for massive minified markup lines
    const int effectiveN = qMin(n, kMaxTokenHighlightPerBlock);

    while (i < n) {
        if (state == Comment) {
            const int end = text.indexOf("-->", i);
            if (end < 0) {
                const int highlightEnd = qMin(effectiveN, n);
                if (i < highlightEnd)
                    setFormat(i, highlightEnd - i, m_fmtComment);
                i = n;
            } else {
                const int highlightEnd = qMin(effectiveN, end + 3);
                if (i < highlightEnd)
                    setFormat(i, highlightEnd - i, m_fmtComment);
                i = end + 3;
                state = Text;
            }
        } else if (state == RawScript || state == RawStyle) {
            const QString closing = state == RawScript ? "</script" : "</style";
            const int end = text.indexOf(closing, i, Qt::CaseInsensitive);
            const int stop = end < 0 ? n : end;
            if (state == RawScript)
                highlightJs(text, i, stop, sub);
            else
                highlightCss(text, i, stop, sub);
            if (end < 0) {
                i = n;
            } else {
                i = end;
                state = Text;
                sub = 0;
            }
        } else if (state == InDouble || state == InSingle) {
            const QChar quote = state == InDouble ? '"' : '\'';
            const int end = text.indexOf(quote, i);
            if (end < 0) {
                const int highlightEnd = qMin(effectiveN, n);
                if (i < highlightEnd)
                    setFormat(i, highlightEnd - i, m_fmtValue);
                i = n;
            } else {
                const int highlightEnd = qMin(effectiveN, end + 1);
                if (i < highlightEnd)
                    setFormat(i, highlightEnd - i, m_fmtValue);
                i = end + 1;
                state = InTag;
            }
        } else if (state == InTag) {
            const QChar ch = text.at(i);
            if (ch.isSpace()) {
                ++i;
            } else if (ch == '>') {
                if (i < effectiveN)
                    setFormat(i, 1, m_fmtDim);
                ++i;
                state = kind == Script ? RawScript : kind == Style ? RawStyle : Text;
                kind = Other;
                sub = 0;
            } else if (ch == '/' && i + 1 < n && text.at(i + 1) == '>') {
                if (i < effectiveN)
                    setFormat(i, 2, m_fmtDim);
                i += 2;
                state = Text;
                kind = Other;
            } else if (ch == '"' || ch == '\'') {
                state = ch == '"' ? InDouble : InSingle;
                if (i < effectiveN)
                    setFormat(i, 1, m_fmtValue);
                ++i;
            } else if (ch == '=') {
                if (i < effectiveN)
                    setFormat(i, 1, m_fmtDim);
                ++i;
                while (i < n && text.at(i).isSpace())
                    ++i;
                if (i < n && text.at(i) != '"' && text.at(i) != '\'' && text.at(i) != '>') {
                    int j = i;
                    while (j < n && !text.at(j).isSpace() && text.at(j) != '>')
                        ++j;
                    if (i < effectiveN) {
                        const int highlightEnd = qMin(effectiveN, j);
                        setFormat(i, highlightEnd - i, m_fmtValue);
                    }
                    i = j;
                }
            } else {
                int j = i;
                while (j < n && !text.at(j).isSpace() && text.at(j) != '=' && text.at(j) != '>' && text.at(j) != '"'
                       && text.at(j) != '\'' && !(text.at(j) == '/' && j + 1 < n && text.at(j + 1) == '>'))
                    ++j;
                if (j == i)
                    ++j;
                if (i < effectiveN) {
                    const int highlightEnd = qMin(effectiveN, j);
                    setFormat(i, highlightEnd - i, m_fmtAttr);
                }
                i = j;
            }
        } else { // Text
            const int lt = text.indexOf('<', i);
            if (lt < 0) {
                if (i < effectiveN)
                    entities(text, i, effectiveN);
                i = n;
                continue;
            }
            if (i < effectiveN)
                entities(text, i, qMin(effectiveN, lt));
            i = lt;

            if (text.mid(i, 4) == "<!--") {
                const int end = text.indexOf("-->", i + 4);
                if (end < 0) {
                    const int highlightEnd = qMin(effectiveN, n);
                    if (i < highlightEnd)
                        setFormat(i, highlightEnd - i, m_fmtComment);
                    i = n;
                    state = Comment;
                } else {
                    const int highlightEnd = qMin(effectiveN, end + 3);
                    if (i < highlightEnd)
                        setFormat(i, highlightEnd - i, m_fmtComment);
                    i = end + 3;
                }
            } else if (i + 1 < n && (text.at(i + 1) == '!' || text.at(i + 1) == '?')) {
                const int end = text.indexOf('>', i);
                const int stop = end < 0 ? n : end + 1;
                if (i < effectiveN) {
                    const int highlightEnd = qMin(effectiveN, stop);
                    setFormat(i, highlightEnd - i, m_fmtDoctype);
                }
                i = stop;
            } else if (i + 1 < n && (text.at(i + 1).isLetter() || text.at(i + 1) == '/')) {
                const bool closing = text.at(i + 1) == '/';
                const int nameStart = i + (closing ? 2 : 1);
                int j = nameStart;
                while (j < n && isNameChar(text.at(j)))
                    ++j;
                if (i < effectiveN) {
                    const int highlightTagEnd = qMin(effectiveN, nameStart);
                    setFormat(i, highlightTagEnd - i, m_fmtDim);
                    if (nameStart < effectiveN) {
                        const int highlightNameEnd = qMin(effectiveN, j);
                        setFormat(nameStart, highlightNameEnd - nameStart, m_fmtTag);
                    }
                }
                const QString name = text.mid(nameStart, j - nameStart).toLower();
                kind = closing ? Other : name == "script" ? Script : name == "style" ? Style : Other;
                state = InTag;
                i = j;
            } else {
                ++i; // a lone "<"
            }
        }
    }

    int carried = state;
    if (state == InTag || state == InDouble || state == InSingle)
        carried += kind * 10;
    else if (state == RawScript || state == RawStyle)
        carried += sub * 100;
    setCurrentBlockState(carried);
}
