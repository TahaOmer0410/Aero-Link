#include "Ui.h"

#include <cmath>

using namespace std;

static const float ROUNDNESS = 0.18f;
static const int SEGMENTS = 6;
static const float ROW_HEIGHT = 28;
static const float HEADER_HEIGHT = 30;

// Only plain keyboard characters; our fonts are loaded with ASCII only.
static bool isPrintable(int c) {
    return c >= 32 && c < 127;
}

TableData::TableData()
    : columns(0), selected(-1), scroll(0), cells(nullptr), colors(nullptr),
      headerRows(nullptr), rowCount(0), capacity(0) {
    for (int i = 0; i < 10; i++) {
        headers[i] = "";
        widths[i] = 0;
    }
}

TableData::~TableData() {
    delete[] cells;
    delete[] colors;
    delete[] headerRows;
}

void TableData::setRowCount(int rows) {
    if (rows > capacity) {
        int newCapacity = capacity == 0 ? 32 : capacity;
        while (newCapacity < rows) {
            newCapacity *= 2;
        }
        string* newCells = new string[newCapacity * 10];
        Color* newColors = new Color[newCapacity * 10];
        bool* newHeaders = new bool[newCapacity];
        for (int i = 0; i < rowCount * 10; i++) {
            newCells[i] = cells[i];
            newColors[i] = colors[i];
        }
        for (int i = 0; i < rowCount; i++) {
            newHeaders[i] = headerRows[i];
        }
        delete[] cells;
        delete[] colors;
        delete[] headerRows;
        cells = newCells;
        colors = newColors;
        headerRows = newHeaders;
        capacity = newCapacity;
    }
    for (int row = rowCount; row < rows; row++) {
        headerRows[row] = false;
        for (int column = 0; column < 10; column++) {
            cells[row * 10 + column] = "";
            colors[row * 10 + column] = theme::TEXT;
        }
    }
    rowCount = rows;
    if (selected >= rowCount) {
        selected = -1;
    }
}

void TableData::set(int row, int column, const string& text, Color color) {
    cells[row * 10 + column] = text;
    colors[row * 10 + column] = color;
}

const string& TableData::get(int row, int column) const {
    return cells[row * 10 + column];
}

Color TableData::getColor(int row, int column) const {
    return colors[row * 10 + column];
}

void TableData::setRowHeader(int row, bool isHeader) {
    headerRows[row] = isHeader;
}

bool TableData::isRowHeader(int row) const {
    return headerRows[row];
}

void TableData::selectById(const string& id) {
    selected = -1;
    if (id.empty()) {
        return;
    }
    for (int row = 0; row < rowCount; row++) {
        if (get(row, 0) == id) {
            selected = row;
            return;
        }
    }
}

string TableData::selectedId() const {
    if (selected < 0 || selected >= rowCount) {
        return "";
    }
    return get(selected, 0);
}

LineBuffer::LineBuffer(int maximum)
    : scroll(0), autoScroll(false), followBottom(true), count(0), maxLines(maximum) {
    lines = new string[maxLines];
    colors = new Color[maxLines];
}

LineBuffer::~LineBuffer() {
    delete[] lines;
    delete[] colors;
}

void LineBuffer::add(const string& line, Color color) {
    if (count == maxLines) {
        // Full: throw away the oldest quarter instead of shifting on every new line.
        int drop = maxLines / 4;
        for (int i = drop; i < count; i++) {
            lines[i - drop] = lines[i];
            colors[i - drop] = colors[i];
        }
        count -= drop;
    }
    lines[count] = line;
    colors[count] = color;
    count++;
}

void LineBuffer::setText(const string& text, Color color) {
    clear();
    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find('\n', start);
        if (end == string::npos) {
            if (start < text.size()) {
                add(text.substr(start), color);
            }
            break;
        }
        add(text.substr(start, end - start), color);
        start = end + 1;
    }
}

void LineBuffer::clear() {
    count = 0;
    scroll = 0;
    followBottom = true;
}

Ui::Ui()
    : fontSize(18), monoSize(16), layer(0), inputLayer(0), hasBlockRect(false),
      drawingOverlay(false), focus(nullptr), clearFocusAtEnd(false),
      wantedCursor(MOUSE_CURSOR_DEFAULT), currentCursor(MOUSE_CURSOR_DEFAULT),
      draggingScroll(nullptr) {
    blockRect = Rectangle{0, 0, 0, 0};
    mouse = Vector2{0, 0};
    pressPosition = Vector2{-1, -1};
}

// Tries each font file in order and falls back to raylib's built-in font.
static Font loadFirstFont(const char* const* paths, int count, int size) {
    for (int i = 0; i < count; i++) {
        if (FileExists(paths[i])) {
            Font f = LoadFontEx(paths[i], size, nullptr, 0);
            if (f.texture.id != 0) {
                SetTextureFilter(f.texture, TEXTURE_FILTER_BILINEAR);
                return f;
            }
        }
    }
    return GetFontDefault();
}

void Ui::load() {
    const char* regular[] = {"C:/Windows/Fonts/segoeui.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
                             "/System/Library/Fonts/Supplemental/Arial.ttf"};
    const char* boldFonts[] = {"C:/Windows/Fonts/segoeuib.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
                               "/System/Library/Fonts/Supplemental/Arial Bold.ttf"};
    const char* monoFonts[] = {"C:/Windows/Fonts/consola.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
                               "/System/Library/Fonts/Menlo.ttc"};
    font = loadFirstFont(regular, 3, (int)fontSize);
    bold = loadFirstFont(boldFonts, 3, (int)fontSize);
    mono = loadFirstFont(monoFonts, 3, (int)monoSize);
}

void Ui::unload() {
    Font defaultFont = GetFontDefault();
    if (font.texture.id != defaultFont.texture.id) UnloadFont(font);
    if (bold.texture.id != defaultFont.texture.id) UnloadFont(bold);
    if (mono.texture.id != defaultFont.texture.id) UnloadFont(mono);
}

void Ui::beginFrame() {
    mouse = GetMousePosition();
    layer = 0;
    drawingOverlay = false;
    wantedCursor = MOUSE_CURSOR_DEFAULT;
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        pressPosition = mouse;
        clearFocusAtEnd = true;
    } else {
        clearFocusAtEnd = false;
    }
    if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        draggingScroll = nullptr;
    }
}

void Ui::endFrame() {
    if (clearFocusAtEnd) {
        focus = nullptr;
    }
    if (wantedCursor != currentCursor) {
        SetMouseCursor(wantedCursor);
        currentCursor = wantedCursor;
    }
}

// True if the mouse is over area and nothing (dialog or dropdown) is in front of it.
bool Ui::hover(Rectangle area) const {
    if (layer != inputLayer) {
        return false;
    }
    if (hasBlockRect && !drawingOverlay && CheckCollisionPointRec(mouse, blockRect)) {
        return false;
    }
    return CheckCollisionPointRec(mouse, area);
}

bool Ui::pressed(Rectangle area) const {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && hover(area);
}

void Ui::textIn(Font& f, float size, const string& value, float x, float y, Color color) {
    DrawTextEx(f, value.c_str(), Vector2{floorf(x), floorf(y)}, size, 0, color);
}

void Ui::text(const string& value, float x, float y, Color color) {
    textIn(font, fontSize, value, x, y, color);
}

void Ui::boldText(const string& value, float x, float y, Color color) {
    textIn(bold, fontSize, value, x, y, color);
}

float Ui::measure(const string& value) const {
    return MeasureTextEx(font, value.c_str(), fontSize, 0).x;
}

// Shortens text with "..." so it fits in maxWidth pixels.
string Ui::fit(const Font& f, float size, const string& value, float maxWidth) const {
    if (MeasureTextEx(f, value.c_str(), size, 0).x <= maxWidth) {
        return value;
    }
    string cut = value;
    while (!cut.empty()) {
        cut.erase(cut.size() - 1);
        string candidate = cut + "...";
        if (MeasureTextEx(f, candidate.c_str(), size, 0).x <= maxWidth) {
            return candidate;
        }
    }
    return "";
}

void Ui::panel(Rectangle area, const string& title) {
    DrawRectangleRounded(area, 0.03f, SEGMENTS, theme::PANEL);
    DrawRectangleRoundedLinesEx(area, 0.03f, SEGMENTS, 1, theme::BORDER);
    if (!title.empty()) {
        boldText(title, area.x + 14, area.y + 9, theme::TEXT);
    }
}

bool Ui::button(Rectangle area, const string& label, bool enabled, bool primary) {
    bool over = enabled && hover(area);
    bool down = over && IsMouseButtonDown(MOUSE_BUTTON_LEFT) &&
                CheckCollisionPointRec(pressPosition, area);
    // Primary buttons (Book, Add) are blue, the rest are white.
    Color fill;
    Color border;
    Color textColor;
    if (primary) {
        fill = theme::ACCENT;
        border = theme::ACCENT;
        textColor = WHITE;
        if (!enabled) {
            fill = Color{160, 182, 228, 255};
            border = fill;
        } else if (down) {
            fill = Color{29, 78, 186, 255};
        } else if (over) {
            fill = Color{50, 115, 245, 255};
            border = fill;
        }
    } else {
        fill = theme::PANEL;
        border = theme::BORDER;
        textColor = theme::TEXT;
        if (!enabled) {
            fill = Color{238, 240, 244, 255};
            textColor = theme::MUTED;
        } else if (down) {
            fill = Color{226, 232, 240, 255};
        } else if (over) {
            fill = Color{241, 245, 250, 255};
            border = theme::ACCENT;
        }
    }
    DrawRectangleRounded(area, ROUNDNESS, SEGMENTS, fill);
    DrawRectangleRoundedLinesEx(area, ROUNDNESS, SEGMENTS, 1, border);

    string shown = fit(font, fontSize, label, area.width - 12);
    float width = measure(shown);
    text(shown, area.x + (area.width - width) / 2, area.y + (area.height - fontSize) / 2 - 1, textColor);

    if (over) {
        wantedCursor = MOUSE_CURSOR_POINTING_HAND;
    }
    // A click counts only if the mouse was pressed AND released on this button.
    return over && IsMouseButtonReleased(MOUSE_BUTTON_LEFT) &&
           CheckCollisionPointRec(pressPosition, area);
}

bool Ui::tab(Rectangle area, const string& label, bool active) {
    bool over = hover(area);
    if (active) {
        DrawRectangleRec(area, theme::BACKGROUND);
        DrawRectangle((int)area.x, (int)(area.y + area.height - 3), (int)area.width, 3, theme::ACCENT);
    } else if (over) {
        DrawRectangleRec(area, Color{232, 236, 243, 255});
    }
    Font& f = active ? bold : font;
    Color color = theme::MUTED;
    if (active) {
        color = theme::ACCENT;
    } else if (over) {
        color = theme::TEXT;
    }
    float width = MeasureTextEx(f, label.c_str(), fontSize, 0).x;
    textIn(f, fontSize, label, area.x + (area.width - width) / 2, area.y + (area.height - fontSize) / 2 - 1, color);
    if (over) {
        wantedCursor = MOUSE_CURSOR_POINTING_HAND;
    }
    return pressed(area);
}

bool Ui::textField(Rectangle area, TextBuffer& buffer, const string& placeholder, bool* submitted) {
    if (submitted != nullptr) {
        *submitted = false;
    }
    bool changed = false;
    float padding = 8;
    float innerWidth = area.width - 2 * padding;
    if (buffer.cursor > (int)buffer.text.size()) {
        buffer.cursor = (int)buffer.text.size();
    }

    // If the text is longer than the box, slide it left so the cursor stays visible.
    float cursorX = MeasureTextEx(font, buffer.text.substr(0, buffer.cursor).c_str(), fontSize, 0).x;
    float offset = cursorX > innerWidth - 2 ? cursorX - (innerWidth - 2) : 0;

    bool over = hover(area);
    if (over) {
        wantedCursor = MOUSE_CURSOR_IBEAM;
    }
    if (pressed(area)) {
        focus = &buffer;
        clearFocusAtEnd = false;
        // Move the cursor to the character closest to where the user clicked.
        float clickX = mouse.x - (area.x + padding) + offset;
        int best = (int)buffer.text.size();
        for (int i = 0; i <= (int)buffer.text.size(); i++) {
            float x = MeasureTextEx(font, buffer.text.substr(0, i).c_str(), fontSize, 0).x;
            if (x >= clickX) {
                float previous = i > 0 ? MeasureTextEx(font, buffer.text.substr(0, i - 1).c_str(), fontSize, 0).x : 0;
                best = (i > 0 && clickX - previous < x - clickX) ? i - 1 : i;
                break;
            }
        }
        buffer.cursor = best;
    }

    bool focused = focus == &buffer;
    // Keyboard input only goes to the text box that has focus.
    if (focused && canType()) {
        int c = GetCharPressed();
        while (c > 0) {
            if (isPrintable(c) && (int)buffer.text.size() < buffer.maxLength) {
                buffer.text.insert(buffer.cursor, 1, (char)c);
                buffer.cursor++;
                changed = true;
            }
            c = GetCharPressed();
        }
        bool control = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && buffer.cursor > 0) {
            buffer.text.erase(buffer.cursor - 1, 1);
            buffer.cursor--;
            changed = true;
        }
        if ((IsKeyPressed(KEY_DELETE) || IsKeyPressedRepeat(KEY_DELETE)) &&
            buffer.cursor < (int)buffer.text.size()) {
            buffer.text.erase(buffer.cursor, 1);
            changed = true;
        }
        if ((IsKeyPressed(KEY_LEFT) || IsKeyPressedRepeat(KEY_LEFT)) && buffer.cursor > 0) {
            buffer.cursor--;
        }
        if ((IsKeyPressed(KEY_RIGHT) || IsKeyPressedRepeat(KEY_RIGHT)) &&
            buffer.cursor < (int)buffer.text.size()) {
            buffer.cursor++;
        }
        if (IsKeyPressed(KEY_HOME)) {
            buffer.cursor = 0;
        }
        if (IsKeyPressed(KEY_END)) {
            buffer.cursor = (int)buffer.text.size();
        }
        if (control && IsKeyPressed(KEY_V)) {
            const char* clip = GetClipboardText();
            if (clip != nullptr) {
                for (const char* p = clip; *p != '\0'; p++) {
                    if (isPrintable((unsigned char)*p) && (int)buffer.text.size() < buffer.maxLength) {
                        buffer.text.insert(buffer.cursor, 1, *p);
                        buffer.cursor++;
                        changed = true;
                    }
                }
            }
        }
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
            if (submitted != nullptr) {
                *submitted = true;
            }
        }
        if (changed) {
            cursorX = MeasureTextEx(font, buffer.text.substr(0, buffer.cursor).c_str(), fontSize, 0).x;
            offset = cursorX > innerWidth - 2 ? cursorX - (innerWidth - 2) : 0;
        }
    }

    Color borderColor = theme::BORDER;
    float borderWidth = 1.0f;
    if (focused) {
        borderColor = theme::ACCENT;
        borderWidth = 2.0f;
    } else if (over) {
        borderColor = Color{160, 170, 185, 255};
    }
    DrawRectangleRounded(area, ROUNDNESS, SEGMENTS, theme::PANEL);
    DrawRectangleRoundedLinesEx(area, ROUNDNESS, SEGMENTS, borderWidth, borderColor);

    float textY = area.y + (area.height - fontSize) / 2 - 1;
    BeginScissorMode((int)(area.x + padding - 1), (int)area.y, (int)(innerWidth + 2), (int)area.height);
    if (buffer.text.empty() && !focused) {
        text(placeholder, area.x + padding, textY, Color{160, 166, 176, 255});
    } else if (buffer.text.empty()) {
        text(placeholder, area.x + padding, textY, Color{190, 195, 203, 255});
    } else {
        text(buffer.text, area.x + padding - offset, textY, theme::TEXT);
    }
    // Blinking cursor: visible for a bit over half of every second.
    if (focused && fmod(GetTime(), 1.0) < 0.55) {
        float x = area.x + padding + cursorX - offset;
        DrawRectangle((int)x, (int)(textY + 1), 1, (int)fontSize, theme::TEXT);
    }
    EndScissorMode();
    return changed;
}

// Draws the scrollbar and lets the user drag it. Does nothing if everything fits.
void Ui::scrollbar(Rectangle area, float contentHeight, float& scroll) {
    float maxScroll = contentHeight - area.height;
    if (maxScroll <= 0) {
        scroll = 0;
        return;
    }
    Rectangle track = {area.x + area.width - 8, area.y + 2, 6, area.height - 4};
    float thumbHeight = track.height * area.height / contentHeight;
    if (thumbHeight < 24) {
        thumbHeight = 24;
    }
    if (pressed(Rectangle{track.x - 4, track.y, track.width + 6, track.height})) {
        draggingScroll = &scroll;
        clearFocusAtEnd = false;
    }
    if (draggingScroll == &scroll) {
        float t = (mouse.y - track.y - thumbHeight / 2) / (track.height - thumbHeight);
        scroll = t * maxScroll;
    }
    if (scroll < 0) scroll = 0;
    if (scroll > maxScroll) scroll = maxScroll;
    float thumbY = track.y + (track.height - thumbHeight) * (scroll / maxScroll);
    DrawRectangleRounded(Rectangle{track.x, thumbY, track.width, thumbHeight}, 1.0f, SEGMENTS,
                         draggingScroll == &scroll ? Color{120, 130, 145, 255} : Color{185, 192, 203, 255});
}

bool Ui::table(Rectangle area, TableData& data) {
    bool changed = false;
    DrawRectangleRec(area, theme::PANEL);

    // Column titles
    Rectangle header = {area.x, area.y, area.width, HEADER_HEIGHT};
    DrawRectangleRec(header, Color{236, 240, 246, 255});
    float x = area.x;
    for (int column = 0; column < data.columns; column++) {
        float width = area.width * data.widths[column];
        textIn(bold, fontSize, fit(bold, fontSize, data.headers[column], width - 14), x + 8,
               area.y + (HEADER_HEIGHT - fontSize) / 2 - 1, theme::TEXT);
        x += width;
    }

    Rectangle body = {area.x, area.y + HEADER_HEIGHT, area.width, area.height - HEADER_HEIGHT};
    float contentHeight = data.getRowCount() * ROW_HEIGHT;
    if (hover(body)) {
        float wheel = GetMouseWheelMove();
        if (wheel != 0) {
            data.scroll -= wheel * ROW_HEIGHT * 3;
        }
    }
    float maxScroll = contentHeight - body.height;
    if (data.scroll > maxScroll) data.scroll = maxScroll;
    if (data.scroll < 0) data.scroll = 0;

    // Scissor mode stops rows from being drawn outside the table.
    // We also skip rows above the visible area instead of drawing all of them.
    BeginScissorMode((int)body.x, (int)body.y, (int)body.width, (int)body.height);
    int first = (int)(data.scroll / ROW_HEIGHT);
    for (int row = first; row < data.getRowCount(); row++) {
        float y = body.y + row * ROW_HEIGHT - data.scroll;
        if (y > body.y + body.height) {
            break;
        }
        Rectangle rowRect = {body.x, y, body.width - 10, ROW_HEIGHT};
        bool headerRow = data.isRowHeader(row);
        bool over = hover(rowRect) && CheckCollisionPointRec(mouse, body);
        Color fill = theme::PANEL;
        if (row % 2 == 1) {
            fill = theme::ROW_ALT;  // striped rows are easier to read
        }
        if (headerRow) {
            fill = theme::ACCENT_SOFT;
        }
        if (row == data.selected) {
            fill = Color{205, 222, 252, 255};
        } else if (over) {
            fill = Color{234, 241, 253, 255};
        }
        DrawRectangle((int)body.x, (int)y, (int)body.width, (int)ROW_HEIGHT, fill);
        if (row == data.selected) {
            DrawRectangle((int)body.x, (int)y, 3, (int)ROW_HEIGHT, theme::ACCENT);
        }
        float cellX = body.x;
        for (int column = 0; column < data.columns; column++) {
            float width = body.width * data.widths[column];
            Font& f = headerRow ? bold : font;
            textIn(f, fontSize, fit(f, fontSize, data.get(row, column), width - 14), cellX + 8,
                   y + (ROW_HEIGHT - fontSize) / 2 - 1, data.getColor(row, column));
            cellX += width;
        }
        if (over && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (data.selected != row) {
                data.selected = row;
                changed = true;
            }
        }
    }
    if (data.getRowCount() == 0) {
        text("No rows.", body.x + 10, body.y + 8, theme::MUTED);
    }
    EndScissorMode();
    scrollbar(body, contentHeight, data.scroll);
    DrawRectangleLinesEx(area, 1, theme::BORDER);
    return changed;
}

void Ui::textView(Rectangle area, LineBuffer& lines, bool monospace, const string& placeholder) {
    DrawRectangleRec(area, theme::PANEL);
    Font& f = monospace ? mono : font;
    float size = monospace ? monoSize : fontSize;
    float lineHeight = size + 5;
    float padding = 8;
    float contentHeight = lines.getCount() * lineHeight + 2 * padding;
    float maxScroll = contentHeight - area.height;
    if (maxScroll < 0) maxScroll = 0;

    if (hover(area)) {
        float wheel = GetMouseWheelMove();
        if (wheel != 0) {
            lines.scroll -= wheel * lineHeight * 3;
            lines.followBottom = false;
        }
    }
    if (lines.autoScroll && lines.followBottom && draggingScroll != &lines.scroll) {
        lines.scroll = maxScroll;
    }
    if (lines.scroll > maxScroll) lines.scroll = maxScroll;
    if (lines.scroll < 0) lines.scroll = 0;
    if (lines.scroll >= maxScroll - 1) {
        lines.followBottom = true;
    }

    BeginScissorMode((int)area.x, (int)area.y, (int)area.width, (int)area.height);
    if (lines.getCount() == 0) {
        text(placeholder, area.x + padding, area.y + padding, theme::MUTED);
    }
    int first = (int)((lines.scroll - padding) / lineHeight);
    if (first < 0) first = 0;
    for (int i = first; i < lines.getCount(); i++) {
        float y = area.y + padding + i * lineHeight - lines.scroll;
        if (y > area.y + area.height) {
            break;
        }
        textIn(f, size, lines.getLine(i), area.x + padding, y, lines.getColor(i));
    }
    EndScissorMode();
    scrollbar(area, contentHeight, lines.scroll);
    if (draggingScroll == &lines.scroll) {
        lines.followBottom = lines.scroll >= maxScroll - 1;
    }
    DrawRectangleLinesEx(area, 1, theme::BORDER);
}
