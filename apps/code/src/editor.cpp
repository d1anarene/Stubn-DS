#include "editor.hpp"

namespace scode {

namespace {

bool isContinuation(char ch) {
    return (static_cast<unsigned char>(ch) & 0xC0) == 0x80;
}

std::string_view firstWord(std::string_view line) {
    std::size_t i = 0;
    while (i < line.size() && line[i] == ' ') ++i;
    std::size_t j = i;
    while (j < line.size() && line[j] >= 'a' && line[j] <= 'z') ++j;
    return line.substr(i, j - i);
}

}  // namespace

std::size_t charCount(std::string_view s) {
    std::size_t n = 0;
    for (char ch : s) {
        if (!isContinuation(ch)) ++n;
    }
    return n;
}

std::size_t byteOffset(std::string_view s, int column) {
    std::size_t i = 0;
    for (int c = 0; c < column && i < s.size(); ++c) {
        ++i;
        while (i < s.size() && isContinuation(s[i])) ++i;
    }
    return i;
}

void TextBuffer::setText(std::string_view text) {
    lines_.clear();
    std::size_t start = 0;
    while (lines_.size() < kMaxLines) {
        const std::size_t end = text.find('\n', start);
        std::string line(text.substr(start, end == std::string_view::npos ? end : end - start));
        if (!line.empty() && line.back() == '\r') line.pop_back();
        // Keep the editor's line limit even for files written elsewhere.
        line.resize(byteOffset(line, static_cast<int>(kMaxColumns)));
        lines_.push_back(std::move(line));
        if (end == std::string_view::npos) break;
        start = end + 1;
    }
    if (lines_.empty()) lines_.emplace_back();
    row_ = 0;
    col_ = 0;
    wantColumn_ = 0;
}

std::string TextBuffer::text() const {
    std::string out;
    for (std::size_t i = 0; i < lines_.size(); ++i) {
        if (i > 0) out += '\n';
        out += lines_[i];
    }
    return out;
}

int TextBuffer::column() const {
    return static_cast<int>(
        charCount(std::string_view(lines_[static_cast<std::size_t>(row_)]).substr(0, col_)));
}

bool TextBuffer::insert(std::string_view s) {
    std::string& line = lines_[static_cast<std::size_t>(row_)];
    if (charCount(line) + charCount(s) > kMaxColumns) return false;
    line.insert(col_, s);
    col_ += s.size();
    wantColumn_ = column();
    return true;
}

bool TextBuffer::newline() {
    if (lines_.size() >= kMaxLines) return false;
    std::string& line = lines_[static_cast<std::size_t>(row_)];
    std::size_t indent = 0;
    while (indent < line.size() && line[indent] == ' ') ++indent;
    const std::string_view word = firstWord(std::string_view(line).substr(0, col_));
    if (word == "if" || word == "else" || word == "while" || word == "for") indent += 2;
    if (indent > kMaxColumns / 2) indent = kMaxColumns / 2;
    std::string rest = std::string(indent, ' ') + line.substr(col_);
    if (charCount(rest) > kMaxColumns) rest.resize(byteOffset(rest, static_cast<int>(kMaxColumns)));
    line.resize(col_);
    lines_.insert(lines_.begin() + row_ + 1, std::move(rest));
    ++row_;
    col_ = indent;
    wantColumn_ = static_cast<int>(indent);
    return true;
}

void TextBuffer::backspace() {
    std::string& line = lines_[static_cast<std::size_t>(row_)];
    if (col_ > 0) {
        std::size_t start = col_ - 1;
        while (start > 0 && isContinuation(line[start])) --start;
        line.erase(start, col_ - start);
        col_ = start;
    } else if (row_ > 0) {
        std::string& prev = lines_[static_cast<std::size_t>(row_ - 1)];
        if (charCount(prev) + charCount(line) > kMaxColumns) return;
        const std::size_t join = prev.size();
        prev += line;
        lines_.erase(lines_.begin() + row_);
        --row_;
        col_ = join;
    }
    wantColumn_ = column();
}

void TextBuffer::left() {
    const std::string& line = lines_[static_cast<std::size_t>(row_)];
    if (col_ > 0) {
        --col_;
        while (col_ > 0 && isContinuation(line[col_])) --col_;
    } else if (row_ > 0) {
        --row_;
        col_ = lines_[static_cast<std::size_t>(row_)].size();
    }
    wantColumn_ = column();
}

void TextBuffer::right() {
    const std::string& line = lines_[static_cast<std::size_t>(row_)];
    if (col_ < line.size()) {
        ++col_;
        while (col_ < line.size() && isContinuation(line[col_])) ++col_;
    } else if (static_cast<std::size_t>(row_) + 1 < lines_.size()) {
        ++row_;
        col_ = 0;
    }
    wantColumn_ = column();
}

void TextBuffer::up() {
    if (row_ == 0) return;
    --row_;
    col_ = byteOffset(lines_[static_cast<std::size_t>(row_)], wantColumn_);
}

void TextBuffer::down() {
    if (static_cast<std::size_t>(row_) + 1 >= lines_.size()) return;
    ++row_;
    col_ = byteOffset(lines_[static_cast<std::size_t>(row_)], wantColumn_);
}

void TextBuffer::home() {
    col_ = 0;
    wantColumn_ = 0;
}

void TextBuffer::end() {
    col_ = lines_[static_cast<std::size_t>(row_)].size();
    wantColumn_ = column();
}

void TextBuffer::moveTo(int row, int column) {
    const int last = static_cast<int>(lines_.size()) - 1;
    row_ = row < 0 ? 0 : (row > last ? last : row);
    col_ = byteOffset(lines_[static_cast<std::size_t>(row_)], column < 0 ? 0 : column);
    wantColumn_ = this->column();
}

}  // namespace scode
