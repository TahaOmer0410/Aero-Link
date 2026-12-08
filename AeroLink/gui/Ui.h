#ifndef UI_H
#define UI_H

// raylib can only draw shapes and text, so we wrote our own buttons,
// text boxes, tables and scrolling text here.
// Everything is redrawn every frame ("immediate mode"): a button is just a
// function that draws itself and returns true if it was clicked.

#include <string>
#include "raylib.h"

// Colours used across the whole window.
namespace theme {
const Color BACKGROUND = {243, 245, 249, 255};
const Color PANEL      = {255, 255, 255, 255};
const Color BORDER     = {208, 214, 223, 255};
const Color TEXT       = {28, 33, 43, 255};
const Color MUTED      = {112, 120, 133, 255};
const Color ACCENT     = {37, 99, 235, 255};
const Color ACCENT_SOFT = {219, 231, 254, 255};
const Color HEADER_BAR = {22, 38, 72, 255};
const Color ROW_ALT    = {247, 249, 252, 255};
const Color SUCCESS    = {30, 140, 60, 255};
const Color WARNING    = {200, 130, 0, 255};
const Color DANGER     = {190, 40, 40, 255};
const Color INFO       = {31, 111, 178, 255};
}

// What the user has typed into a text box. cursor is the position of the blinking line.
struct TextBuffer {
    std::string text;
    int cursor;
    int maxLength;

    TextBuffer() : cursor(0), maxLength(64) {}
    void set(const std::string& value) {
        text = value;
        cursor = (int)text.size();
    }
    void clear() { set(""); }
};

// Text for a table. Every row has room for 10 columns.
// Grows by doubling, the same way Graph grows its vertex array.
class TableData {
public:
    TableData();
    ~TableData();

    void setRowCount(int rows);
    int getRowCount() const { return rowCount; }
    void set(int row, int column, const std::string& text, Color color = theme::TEXT);
    const std::string& get(int row, int column) const;
    Color getColor(int row, int column) const;
    void setRowHeader(int row, bool isHeader);
    bool isRowHeader(int row) const;

    // After a refresh the rows are rebuilt, so we find the selected row again by its ID.
    void selectById(const std::string& id);
    std::string selectedId() const;

    int columns;
    const char* headers[10];
    float widths[10];   // share of the table width, e.g. 0.25 = a quarter
    int selected;
    float scroll;

private:
    std::string* cells;
    Color* colors;
    bool* headerRows;
    int rowCount;
    int capacity;
};

// Lines of text for a scrolling box (activity log, booking details, benchmark).
class LineBuffer {
public:
    LineBuffer(int maxLines = 2000);
    ~LineBuffer();

    void add(const std::string& line, Color color = theme::TEXT);
    void setText(const std::string& text, Color color = theme::TEXT);
    void clear();
    int getCount() const { return count; }
    const std::string& getLine(int index) const { return lines[index]; }
    Color getColor(int index) const { return colors[index]; }

    float scroll;
    bool autoScroll;     // used by the log: jump to new lines unless the user scrolled up
    bool followBottom;

private:
    std::string* lines;
    Color* colors;
    int count;
    int maxLines;
};

class Ui {
public:
    Font font;
    Font bold;
    Font mono;
    float fontSize;
    float monoSize;

    // While a Yes/No dialog is open, inputLayer is 1 and only the dialog's buttons work.
    int layer;
    int inputLayer;

    // Where the autocomplete list was drawn last frame, so clicks on it
    // don't also hit the button underneath.
    Rectangle blockRect;
    bool hasBlockRect;
    bool drawingOverlay;

    TextBuffer* focus;

    Ui();
    void load();
    void unload();

    void beginFrame();
    void endFrame();

    bool hover(Rectangle area) const;
    bool pressed(Rectangle area) const;
    bool canType() const { return layer == inputLayer; }

    void text(const std::string& value, float x, float y, Color color = theme::TEXT);
    void boldText(const std::string& value, float x, float y, Color color = theme::TEXT);
    void textIn(Font& f, float size, const std::string& value, float x, float y, Color color);
    float measure(const std::string& value) const;
    std::string fit(const Font& f, float size, const std::string& value, float maxWidth) const;

    void panel(Rectangle area, const std::string& title);
    bool button(Rectangle area, const std::string& label, bool enabled = true, bool primary = false);
    bool tab(Rectangle area, const std::string& label, bool active);

    // Returns true if the text changed. submitted becomes true when Enter is pressed.
    bool textField(Rectangle area, TextBuffer& buffer, const std::string& placeholder,
                   bool* submitted = nullptr);
    bool isFocused(const TextBuffer& buffer) const { return focus == &buffer; }

    // Returns true if the user clicked a different row.
    bool table(Rectangle area, TableData& data);

    void textView(Rectangle area, LineBuffer& lines, bool monospace, const std::string& placeholder);

private:
    Vector2 mouse;
    Vector2 pressPosition;
    bool clearFocusAtEnd;
    int wantedCursor;
    int currentCursor;
    float* draggingScroll;

    void scrollbar(Rectangle area, float contentHeight, float& scroll);
};

#endif
