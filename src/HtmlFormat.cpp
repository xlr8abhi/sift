#include "HtmlFormat.h"

#include <QChar>
#include <QSet>
#include <QStringView>
#include <algorithm>

QString prettyHtml(const QString &html)
{
    static const QSet<QString> voidTags = {
        "area", "base", "br", "col", "embed", "hr", "img", "input",
        "link", "meta", "param", "source", "track", "wbr", "!doctype"
    };

    static const QSet<QString> blockTags = {
        "html", "head", "body", "div", "section", "article", "main",
        "header", "footer", "nav", "aside", "p", "h1", "h2", "h3",
        "h4", "h5", "h6", "ul", "ol", "li", "table", "thead", "tbody",
        "tr", "th", "td", "form", "fieldset", "script", "style", "blockquote"
    };

    QString out;
    out.reserve(html.size() + html.size() / 4);

    int depth = 0;
    const int n = html.size();
    int i = 0;

    auto indent = [&] {
        out += '\n';
        out += QString(depth * 2, ' ');
    };

    while (i < n) {
        if (html.at(i) == '<') {
            if (i + 3 < n && html.mid(i, 4) == "<!--") {
                int end = html.indexOf("-->", i + 4);
                if (end < 0) end = n - 3;
                indent();
                out += html.mid(i, end + 3 - i);
                i = end + 3;
                continue;
            }

            int tagEnd = html.indexOf('>', i);
            if (tagEnd < 0) tagEnd = n - 1;

            const QString tagContent = html.mid(i, tagEnd + 1 - i);
            const bool isClosing = (i + 1 < n && html.at(i + 1) == '/');

            int nameStart = i + (isClosing ? 2 : 1);
            int nameEnd = nameStart;
            while (nameEnd <= tagEnd && (html.at(nameEnd).isLetterOrNumber() || html.at(nameEnd) == '-' || html.at(nameEnd) == ':'))
                ++nameEnd;
            const QString tagName = html.mid(nameStart, nameEnd - nameStart).toLower();

            const bool isBlock = blockTags.contains(tagName);
            const bool isVoid = voidTags.contains(tagName) || tagContent.endsWith("/>");

            if (isClosing) {
                if (isBlock) {
                    depth = std::max(0, depth - 1);
                    indent();
                }
                out += tagContent;
            } else if (isVoid) {
                if (isBlock || tagName == "meta" || tagName == "link")
                    indent();
                out += tagContent;
            } else {
                if (isBlock)
                    indent();
                out += tagContent;
                if (isBlock)
                    ++depth;
            }

            i = tagEnd + 1;

            if (!isClosing && (tagName == "script" || tagName == "style")) {
                const QString closingTag = tagName == "script" ? "</script" : "</style";
                int scriptEnd = html.indexOf(closingTag, i, Qt::CaseInsensitive);
                if (scriptEnd < 0) scriptEnd = n;

                indent();
                bool inStr = false;
                QChar quoteChar;
                for (int s = i; s < scriptEnd; ++s) {
                    const QChar c = html.at(s);
                    if (inStr) {
                        out += c;
                        if (c == '\\' && s + 1 < scriptEnd) {
                            out += html.at(++s);
                        } else if (c == quoteChar) {
                            inStr = false;
                        }
                    } else {
                        if (c == '"' || c == '\'' || c == '`') {
                            inStr = true;
                            quoteChar = c;
                            out += c;
                        } else if (c == ';' || c == '{' || c == '}') {
                            out += c;
                            if (s + 1 < scriptEnd && !html.at(s + 1).isSpace()) {
                                indent();
                            }
                        } else {
                            out += c;
                        }
                    }
                }
                i = scriptEnd;
            }
        } else {
            int nextTag = html.indexOf('<', i);
            if (nextTag < 0) nextTag = n;
            QString text = html.mid(i, nextTag - i).trimmed();
            if (!text.isEmpty()) {
                out += ' ';
                out += text;
            }
            i = nextTag;
        }
    }

    return out;
}
