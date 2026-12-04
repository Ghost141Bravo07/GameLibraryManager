#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_GAMES 500
#define FIELD 100

#define ID_NAME       101
#define ID_GENRE      102
#define ID_PLATFORM   103
#define ID_STATUS     104
#define ID_RATING     105
#define ID_SEARCH     106
#define ID_ADD        201
#define ID_DELETE     202
#define ID_CLEAR      203
#define ID_FIND       204
#define ID_SHOWALL    205
#define ID_LIST       301

typedef struct {
    char name[FIELD];
    char genre[FIELD];
    char platform[FIELD];
    char status[FIELD];
    char rating[FIELD];
} Game;

static Game games[MAX_GAMES];
static int gameCount = 0;
static HWND hName, hGenre, hPlatform, hStatus, hRating, hSearch, hList, hMain;
static HFONT hFont = NULL;

static void set_font(HWND control) {
    if (hFont) SendMessageA(control, WM_SETFONT, (WPARAM)hFont, TRUE);
}

static HWND make_control(DWORD exStyle, const char *className, const char *text,
                         DWORD style, int x, int y, int w, int h, int id) {
    HWND control = CreateWindowExA(exStyle, className, text, style,
        x, y, w, h, hMain, (HMENU)(INT_PTR)id,
        (HINSTANCE)GetWindowLongPtrA(hMain, GWLP_HINSTANCE), NULL);
    set_font(control);
    return control;
}

static void clean_field(char *s) {
    for (int i = 0; s[i]; i++) {
        if (s[i] == '|' || s[i] == '\r' || s[i] == '\n' || s[i] == '\t')
            s[i] = ' ';
    }
}

static void save_games(void) {
    FILE *file = fopen("games.txt", "w");
    if (!file) {
        MessageBoxA(hMain, "Could not save games.txt. Check folder permissions.",
                    "Save error", MB_OK | MB_ICONERROR);
        return;
    }
    for (int i = 0; i < gameCount; i++) {
        fprintf(file, "%s|%s|%s|%s|%s\n",
                games[i].name, games[i].genre, games[i].platform,
                games[i].status, games[i].rating);
    }
    fclose(file);
}

static void load_games(void) {
    FILE *file = fopen("games.txt", "r");
    if (!file) return;

    char line[600];
    while (fgets(line, sizeof(line), file) && gameCount < MAX_GAMES) {
        char *parts[5];
        char *token = strtok(line, "|\r\n");
        int count = 0;
        while (token && count < 5) {
            parts[count++] = token;
            token = strtok(NULL, "|\r\n");
        }
        if (count == 5) {
            snprintf(games[gameCount].name, FIELD, "%s", parts[0]);
            snprintf(games[gameCount].genre, FIELD, "%s", parts[1]);
            snprintf(games[gameCount].platform, FIELD, "%s", parts[2]);
            snprintf(games[gameCount].status, FIELD, "%s", parts[3]);
            snprintf(games[gameCount].rating, FIELD, "%s", parts[4]);
            gameCount++;
        }
    }
    fclose(file);
}

static int contains_case_insensitive(const char *text, const char *query) {
    char a[FIELD * 2], b[FIELD * 2];
    snprintf(a, sizeof(a), "%s", text);
    snprintf(b, sizeof(b), "%s", query);
    for (int i = 0; a[i]; i++) a[i] = (char)tolower((unsigned char)a[i]);
    for (int i = 0; b[i]; i++) b[i] = (char)tolower((unsigned char)b[i]);
    return strstr(a, b) != NULL;
}

static void refresh_list(const char *query) {
    ListView_DeleteAllItems(hList);
    int visibleRow = 0;

    for (int i = 0; i < gameCount; i++) {
        int match = !query || !query[0] ||
            contains_case_insensitive(games[i].name, query) ||
            contains_case_insensitive(games[i].genre, query) ||
            contains_case_insensitive(games[i].platform, query) ||
            contains_case_insensitive(games[i].status, query);

        if (!match) continue;

        LVITEMA item;
        ZeroMemory(&item, sizeof(item));
        item.mask = LVIF_TEXT | LVIF_PARAM;
        item.iItem = visibleRow;
        item.pszText = games[i].name;
        item.lParam = i;
        ListView_InsertItem(hList, &item);

        ListView_SetItemText(hList, visibleRow, 1, games[i].genre);
        ListView_SetItemText(hList, visibleRow, 2, games[i].platform);
        ListView_SetItemText(hList, visibleRow, 3, games[i].status);
        ListView_SetItemText(hList, visibleRow, 4, games[i].rating);
        visibleRow++;
    }
}

static void clear_inputs(void) {
    SetWindowTextA(hName, "");
    SetWindowTextA(hGenre, "");
    SetWindowTextA(hPlatform, "");
    SetWindowTextA(hRating, "");
    SendMessageA(hStatus, CB_SETCURSEL, 0, 0);
    SetFocus(hName);
}

static void add_game(void) {
    if (gameCount >= MAX_GAMES) {
        MessageBoxA(hMain, "The library is full (500 games maximum).",
                    "Limit reached", MB_OK | MB_ICONWARNING);
        return;
    }

    Game g;
    GetWindowTextA(hName, g.name, FIELD);
    GetWindowTextA(hGenre, g.genre, FIELD);
    GetWindowTextA(hPlatform, g.platform, FIELD);
    GetWindowTextA(hRating, g.rating, FIELD);

    int statusIndex = (int)SendMessageA(hStatus, CB_GETCURSEL, 0, 0);
    if (!g.name[0] || !g.genre[0] || !g.platform[0] || !g.rating[0] || statusIndex == CB_ERR) {
        MessageBoxA(hMain, "Please fill in every field before adding a game.",
                    "Missing information", MB_OK | MB_ICONWARNING);
        return;
    }

    char *end = NULL;
    long rating = strtol(g.rating, &end, 10);
    if (*end != '\0' || rating < 1 || rating > 10) {
        MessageBoxA(hMain, "Rating must be a whole number from 1 to 10.",
                    "Invalid rating", MB_OK | MB_ICONWARNING);
        return;
    }

    SendMessageA(hStatus, CB_GETLBTEXT, statusIndex, (LPARAM)g.status);
    clean_field(g.name);
    clean_field(g.genre);
    clean_field(g.platform);
    clean_field(g.status);
    clean_field(g.rating);

    games[gameCount++] = g;
    save_games();
    refresh_list(NULL);
    clear_inputs();
}

static void delete_selected(void) {
    int row = ListView_GetNextItem(hList, -1, LVNI_SELECTED);
    if (row < 0) {
        MessageBoxA(hMain, "Select a game from the list first.",
                    "No game selected", MB_OK | MB_ICONINFORMATION);
        return;
    }

    LVITEMA item;
    ZeroMemory(&item, sizeof(item));
    item.mask = LVIF_PARAM;
    item.iItem = row;
    if (!ListView_GetItem(hList, &item)) return;

    int index = (int)item.lParam;
    if (index < 0 || index >= gameCount) return;

    for (int i = index; i < gameCount - 1; i++)
        games[i] = games[i + 1];

    gameCount--;
    save_games();

    char query[FIELD];
    GetWindowTextA(hSearch, query, FIELD);
    refresh_list(query);
}

static void add_column(int index, const char *heading, int width) {
    LVCOLUMNA col;
    ZeroMemory(&col, sizeof(col));
    col.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
    col.pszText = (LPSTR)heading;
    col.cx = width;
    col.iSubItem = index;
    ListView_InsertColumn(hList, index, &col);
}

static void create_interface(HWND hwnd) {
    hMain = hwnd;
    hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

    make_control(0, "STATIC", "GAME LIBRARY MANAGER",
                 WS_CHILD | WS_VISIBLE, 24, 16, 400, 28, 0);

    make_control(0, "STATIC", "Game name", WS_CHILD | WS_VISIBLE, 24, 58, 100, 20, 0);
    hName = make_control(WS_EX_CLIENTEDGE, "EDIT", "",
                 WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 24, 80, 210, 27, ID_NAME);

    make_control(0, "STATIC", "Genre", WS_CHILD | WS_VISIBLE, 250, 58, 100, 20, 0);
    hGenre = make_control(WS_EX_CLIENTEDGE, "EDIT", "",
                 WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 250, 80, 160, 27, ID_GENRE);

    make_control(0, "STATIC", "Platform", WS_CHILD | WS_VISIBLE, 426, 58, 100, 20, 0);
    hPlatform = make_control(WS_EX_CLIENTEDGE, "EDIT", "",
                 WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 426, 80, 160, 27, ID_PLATFORM);

    make_control(0, "STATIC", "Status", WS_CHILD | WS_VISIBLE, 602, 58, 90, 20, 0);
    hStatus = make_control(0, "COMBOBOX", "",
                 WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
                 602, 80, 130, 150, ID_STATUS);
    SendMessageA(hStatus, CB_ADDSTRING, 0, (LPARAM)"Playing");
    SendMessageA(hStatus, CB_ADDSTRING, 0, (LPARAM)"Completed");
    SendMessageA(hStatus, CB_ADDSTRING, 0, (LPARAM)"Pending");
    SendMessageA(hStatus, CB_SETCURSEL, 0, 0);

    make_control(0, "STATIC", "Rating (1-10)", WS_CHILD | WS_VISIBLE, 748, 58, 100, 20, 0);
    hRating = make_control(WS_EX_CLIENTEDGE, "EDIT", "",
                 WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 748, 80, 100, 27, ID_RATING);

    make_control(0, "BUTTON", "Add Game",
                 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 24, 122, 110, 32, ID_ADD);
    make_control(0, "BUTTON", "Delete Selected",
                 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 144, 122, 130, 32, ID_DELETE);
    make_control(0, "BUTTON", "Clear Fields",
                 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 284, 122, 110, 32, ID_CLEAR);

    make_control(0, "STATIC", "Search by game, genre, platform or status:",
                 WS_CHILD | WS_VISIBLE, 24, 176, 310, 20, 0);
    hSearch = make_control(WS_EX_CLIENTEDGE, "EDIT", "",
                 WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 24, 198, 300, 27, ID_SEARCH);
    make_control(0, "BUTTON", "Search",
                 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 336, 197, 90, 30, ID_FIND);
    make_control(0, "BUTTON", "Show All",
                 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 436, 197, 90, 30, ID_SHOWALL);

    hList = make_control(WS_EX_CLIENTEDGE, WC_LISTVIEWA, "",
                 WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                 24, 244, 824, 285, ID_LIST);

    ListView_SetExtendedListViewStyle(hList, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    add_column(0, "Game", 190);
    add_column(1, "Genre", 145);
    add_column(2, "Platform", 145);
    add_column(3, "Status", 145);
    add_column(4, "Rating", 100);

    make_control(0, "STATIC",
                 "Tip: Select a row before choosing Delete Selected. Games are saved in games.txt.",
                 WS_CHILD | WS_VISIBLE, 24, 540, 820, 22, 0);

    refresh_list(NULL);
}

static LRESULT CALLBACK window_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            create_interface(hwnd);
            load_games();
            refresh_list(NULL);
            return 0;

        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case ID_ADD:
                    add_game();
                    return 0;
                case ID_DELETE:
                    delete_selected();
                    return 0;
                case ID_CLEAR:
                    clear_inputs();
                    return 0;
                case ID_FIND: {
                    char query[FIELD];
                    GetWindowTextA(hSearch, query, FIELD);
                    refresh_list(query);
                    return 0;
                }
                case ID_SHOWALL:
                    SetWindowTextA(hSearch, "");
                    refresh_list(NULL);
                    return 0;
            }
            break;

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR commandLine, int showCommand) {
    (void)previous;
    (void)commandLine;

    INITCOMMONCONTROLSEX controls;
    controls.dwSize = sizeof(controls);
    controls.dwICC = ICC_LISTVIEW_CLASSES;
    InitCommonControlsEx(&controls);

    const char CLASS_NAME[] = "GameLibraryManagerWindow";
    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);

    if (!RegisterClassA(&wc)) {
        MessageBoxA(NULL, "Could not register the application window.",
                    "Startup error", MB_OK | MB_ICONERROR);
        return 1;
    }

    HWND hwnd = CreateWindowExA(
        0, CLASS_NAME, "Game Library Manager",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 890, 640,
        NULL, NULL, instance, NULL
    );

    if (!hwnd) {
        MessageBoxA(NULL, "Could not create the application window.",
                    "Startup error", MB_OK | MB_ICONERROR);
        return 1;
    }

    ShowWindow(hwnd, showCommand);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return (int)msg.wParam;
}
