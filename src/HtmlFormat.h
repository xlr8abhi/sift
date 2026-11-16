#pragma once

#include <QString>

// Re-indents HTML/XML markup so tags and embedded scripts/styles are split onto separate lines.
// Prevents Qt layout engine degradation on minified single-line documents.
QString prettyHtml(const QString &html);
