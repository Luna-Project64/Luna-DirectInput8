#include "gui.h"
#include "resource.h"
#include "config.h"
#ifndef DOWS
#include <windowsx.h> // Not present in the DOWS SDK; unused there.
#endif
#include <shlwapi.h>
#include <stdlib.h>
#include <shellapi.h>

static HINSTANCE sInstance;
static HWND parentVariable;
static DInput* sKeyboard = NULL;

#define TIMER_KEYSCAN 1
#define INTERVAL_KEYSCAN 50
#define KEYSCAN_MAX_POLLS 100

static struct {
    BOOL running;
    int dlgItem;
    BYTE* target;
    int polls;
    HWND hBlocker;
    HWND hFocus;
} sScan;

static void getEditBoxContent(HWND hWndDlg, int nIDDlgItem, BYTE* returnVariable);
static void getFloatEditBoxContent(HWND hwndDlg, int nIDDlgItem, float* returnVariable);
static void getConfigKey(HWND hwndDlg, int nIDDlgItem, BYTE* returnVariable);
static void stopKeyScan(HWND hwndDlg);
static BOOL pollKeyScan(HWND hwndDlg);
static void setButtonLabel(HWND hwndDlg, int nIDDlgItem, BYTE returnVariable);
static void setEditBoxContent(HWND hwndDlg, int nIDDlgItem, BYTE* returnVariable);
static void setFloatEditBoxContent(HWND hwndDlg, int nIDDlgItem, float* returnVariable);
static void resetButtonLabels(HWND hwndDlg);
static void setListRow(HWND hwndDlg, int Index, int Key, float multX, float multY);

#define BLOCKER_CLASS "LunaDInputBlockerClass"

static LRESULT CALLBACK BlockerProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    PAINTSTRUCT ps;

    switch (msg) {
    case WM_CREATE:
        return 0;
    case WM_PAINT:
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        return 0;
    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
}

static BOOL initOverlay(void)
{
    static BOOL registered = FALSE;
    WNDCLASSA wc;

    if (registered)
        return TRUE;

    memset(&wc, 0, sizeof(wc));
    wc.style = 0;
    wc.lpfnWndProc = BlockerProc;
    wc.hInstance = sInstance;
    wc.hCursor = NULL;
    wc.hbrBackground = NULL;
    wc.lpszClassName = BLOCKER_CLASS;

    registered = RegisterClassA(&wc) != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS;
    return registered;
}

static HWND makeOverlay(HWND owner)
{
    HWND hwnd;
    RECT size;

    if (!initOverlay())
        return NULL;

    GetWindowRect(owner, &size);

    hwnd = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        BLOCKER_CLASS,
        "Blocker",
        WS_POPUP,
        size.left,
        size.top,
        size.right - size.left,
        size.bottom - size.top,
        owner,
        (HMENU)NULL,
        sInstance,
        (LPVOID)NULL);

    if (!hwnd)
        return NULL;

    // for xlu purposes to ensure mouse gets captured
    SetLayeredWindowAttributes(hwnd, 0, 1, LWA_ALPHA);

    ShowWindow(hwnd, SW_SHOWNOACTIVATE);
    return hwnd;
}

static INT_PTR CALLBACK DlgProc(HWND hwndDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    static BYTE selectedKey = 0;
    static int selectedIndex = 0;
    static float selectedX = 0;
    static float selectedY = 0;

    int i;
    LVCOLUMNA LvColumn;
    LVITEMA LvItem;
    HWND hDlgItem;

    switch (message)
    {
    case WM_INITDIALOG:
        sKeyboard = DInputInit(sInstance, hwndDlg);
        hDlgItem = GetDlgItem(hwndDlg, IDC_MODIFIERS);
        memset(&LvColumn, 0, sizeof(LvColumn));
        LvColumn.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM;
        LvColumn.cx = 0x28;
        LvColumn.pszText = "Key";
        LvColumn.cx = 0x42;
        SendMessageA(hDlgItem, LVM_INSERTCOLUMNA, 0, (LPARAM)&LvColumn);
        LvColumn.pszText = "X";
        SendMessageA(hDlgItem, LVM_INSERTCOLUMNA, 1, (LPARAM)&LvColumn);
        LvColumn.pszText = "Y";
        SendMessageA(hDlgItem, LVM_INSERTCOLUMNA, 2, (LPARAM)&LvColumn);
        LvItem = (LVITEMA){0};
        LvItem.mask = LVIF_TEXT;
        LvItem.cchTextMax = 256;
        LvItem.pszText = "Init";
        LvItem.iSubItem = 0;
        for (i = 0; i < 50; i++) {
            LvItem.iItem = i;
            SendMessageA(hDlgItem, LVM_INSERTITEMA, 0, (LPARAM)&LvItem);
        }
        SendMessageA(hDlgItem, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);

        resetButtonLabels(hwndDlg);
        break;

    case WM_TIMER:
        if (wParam == TIMER_KEYSCAN && sScan.running) {
            if (pollKeyScan(hwndDlg) || ++sScan.polls >= KEYSCAN_MAX_POLLS)
                stopKeyScan(hwndDlg);
            break;
        }
        return FALSE;

    case WM_DESTROY:
        stopKeyScan(hwndDlg);
        return FALSE;

    case WM_CLOSE:
        stopKeyScan(hwndDlg);
        loadConfig();
        EndDialog(hwndDlg, 0);
        DInputDeinit(sKeyboard);
        sKeyboard = NULL;
        break;

    case WM_NOTIFY:
        switch (((LPNMHDR)lParam)->code)
        {
            case NM_CLICK:
                hDlgItem = GetDlgItem(hwndDlg, IDC_MODIFIERS);
                selectedIndex = SendMessage(hDlgItem, LVM_GETNEXTITEM, -1, LVNI_FOCUSED);
                selectedKey = config.modifiers[selectedIndex].keybind;
                selectedX = config.modifiers[selectedIndex].multiplierX;
                selectedY = config.modifiers[selectedIndex].multiplierY;
                setButtonLabel(hwndDlg, IDC_MODIFIERKEY, config.modifiers[selectedIndex].keybind);
                setFloatEditBoxContent(hwndDlg, IDC_MODIFIERX, &config.modifiers[selectedIndex].multiplierX);
                setFloatEditBoxContent(hwndDlg, IDC_MODIFIERY, &config.modifiers[selectedIndex].multiplierY);
                break;
        }
        break;

    case WM_COMMAND:
        if (HIWORD(wParam) == EN_UPDATE) {
            switch (LOWORD(wParam))
            {
                case IDC_CARDINALX:
                    getEditBoxContent(hwndDlg, IDC_CARDINALX, &config.rangeCardinalX);
                    break;
                case IDC_CARDINALY:
                    getEditBoxContent(hwndDlg, IDC_CARDINALY, &config.rangeCardinalY);
                    break;
                case IDC_DIAGONALX:
                    getEditBoxContent(hwndDlg, IDC_DIAGONALX, &config.rangeDiagonalX);
                    break;
                case IDC_DIAGONALY:
                    getEditBoxContent(hwndDlg, IDC_DIAGONALY, &config.rangeDiagonalY);
                    break;

                case IDC_MODIFIERX:
                    getFloatEditBoxContent(hwndDlg, IDC_MODIFIERX, &selectedX);
                    break;
                case IDC_MODIFIERY:
                    getFloatEditBoxContent(hwndDlg, IDC_MODIFIERY, &selectedY);
                    break;
            }
        }
        switch (wParam)
        {
        case IDCANCEL:
            stopKeyScan(hwndDlg);
            loadConfig();
            EndDialog(hwndDlg, 0);
            DInputDeinit(sKeyboard);
            sKeyboard = NULL;
            break;
        case IDOK:
            stopKeyScan(hwndDlg);
            saveConfig();
            EndDialog(hwndDlg, 0);
            DInputDeinit(sKeyboard);
            sKeyboard = NULL;
            break;
        case IDC_RESTOREDEFAULTS:
            restoreDefaults();
            resetButtonLabels(hwndDlg);
            break;

        case IDC_HELP:
            ShellExecuteA(0, 0, "http://sites.google.com/view/shurislibrary/luna-dinput8", 0, 0, SW_HIDE);
            break;


        case IDC_ABUTTON:
            getConfigKey(hwndDlg, IDC_ABUTTON, &config.keybindA);
            break;
        case IDC_BBUTTON:
            getConfigKey(hwndDlg, IDC_BBUTTON, &config.keybindB);
            break;
        case IDC_START:
            getConfigKey(hwndDlg, IDC_START, &config.keybindStart);
            break;
        case IDC_LTRIG:
            getConfigKey(hwndDlg, IDC_LTRIG, &config.keybindL);
            break;
        case IDC_ZTRIG:
            getConfigKey(hwndDlg, IDC_ZTRIG, &config.keybindZ);
            break;
        case IDC_RTRIG:
            getConfigKey(hwndDlg, IDC_RTRIG, &config.keybindR);
            break;

        case IDC_ANALOGLEFT:
            getConfigKey(hwndDlg, IDC_ANALOGLEFT, &config.keybindLeft);
            break;
        case IDC_ANALOGRIGHT:
            getConfigKey(hwndDlg, IDC_ANALOGRIGHT, &config.keybindRight);
            break;
        case IDC_ANALOGUP:
            getConfigKey(hwndDlg, IDC_ANALOGUP, &config.keybindUp);
            break;
        case IDC_ANALOGDOWN:
            getConfigKey(hwndDlg, IDC_ANALOGDOWN, &config.keybindDown);
            break;

        case IDC_CLEFT:
            getConfigKey(hwndDlg, IDC_CLEFT, &config.keybindCLeft);
            break;
        case IDC_CRIGHT:
            getConfigKey(hwndDlg, IDC_CRIGHT, &config.keybindCRight);
            break;
        case IDC_CUP:
            getConfigKey(hwndDlg, IDC_CUP, &config.keybindCUp);
            break;
        case IDC_CDOWN:
            getConfigKey(hwndDlg, IDC_CDOWN, &config.keybindCDown);
            break;

        case IDC_DPADLEFT:
            getConfigKey(hwndDlg, IDC_DPADLEFT, &config.keybindDpadLeft);
            break;
        case IDC_DPADRIGHT:
            getConfigKey(hwndDlg, IDC_DPADRIGHT, &config.keybindDpadRight);
            break;
        case IDC_DPADUP:
            getConfigKey(hwndDlg, IDC_DPADUP, &config.keybindDpadUp);
            break;
        case IDC_DPADDOWN:
            getConfigKey(hwndDlg, IDC_DPADDOWN, &config.keybindDpadDown);
            break;

        case IDC_MODIFIERKEY:
            getConfigKey(hwndDlg, IDC_MODIFIERKEY, &selectedKey);
            break;
        case IDC_MODIFIERADD:
            hDlgItem = GetDlgItem(hwndDlg, IDC_MODIFIERS);
            selectedIndex = SendMessage(hDlgItem, LVM_GETNEXTITEM, -1, LVNI_FOCUSED);
            if (selectedIndex >= 0) {
                config.modifiers[selectedIndex].keybind = selectedKey;
                config.modifiers[selectedIndex].multiplierX = selectedX;
                config.modifiers[selectedIndex].multiplierY = selectedY;
                setListRow(hwndDlg, selectedIndex, selectedKey, selectedX, selectedY);
            }
            break;
        case IDC_MODIFIERCLEAR:
            hDlgItem = GetDlgItem(hwndDlg, IDC_MODIFIERS);
            selectedIndex = SendMessage(hDlgItem, LVM_GETNEXTITEM, -1, LVNI_FOCUSED);
            if (selectedIndex >= 0) {
                config.modifiers[selectedIndex].keybind = 0;
                config.modifiers[selectedIndex].multiplierX = 0;
                config.modifiers[selectedIndex].multiplierY = 0;
                setListRow(hwndDlg, selectedIndex, 0, 0, 0);
            }
            break;
        }

    default:
        return FALSE;
    }
    return TRUE;
}

void OpenDialog(HINSTANCE hinst, HWND parent)
{
    sInstance = hinst;
    parentVariable = parent;
    DialogBox(hinst, MAKEINTRESOURCE(IDD_DIALOG1), parent, DlgProc);
}

static void getEditBoxContent(HWND hwndDlg, int nIDDlgItem, BYTE* returnVariable) {
    char lpch[4];
    HWND hDlgItem = GetDlgItem(hwndDlg, nIDDlgItem);
    GetWindowTextA(hDlgItem, lpch, sizeof(lpch));
    *returnVariable = atoi(lpch);
    if (*returnVariable > 127) {
        *returnVariable = 127;
        setEditBoxContent(hwndDlg, nIDDlgItem, returnVariable);
    }
}

static void getFloatEditBoxContent(HWND hwndDlg, int nIDDlgItem, float* returnVariable) {
    char lpch[32];
    HWND hDlgItem = GetDlgItem(hwndDlg, nIDDlgItem);
    GetWindowTextA(hDlgItem, lpch, sizeof(lpch));
    *returnVariable = (float) atof(lpch);
    if (*returnVariable < 0) {
        *returnVariable = (0.0f - *returnVariable);
    }
    if (*returnVariable > 1.0f) {
        *returnVariable = 1.0f;
        setFloatEditBoxContent(hwndDlg, nIDDlgItem, returnVariable);
    }
}

static void getConfigKey(HWND hwndDlg, int nIDDlgItem, BYTE* returnVariable) {
    if (sScan.running)
        return;

    sScan.dlgItem = nIDDlgItem;
    sScan.target = returnVariable;
    sScan.polls = 0;

    if (pollKeyScan(hwndDlg))
        return;

    sScan.hFocus = SetFocus(NULL);
    sScan.hBlocker = makeOverlay(hwndDlg);
    if (!SetTimer(hwndDlg, TIMER_KEYSCAN, INTERVAL_KEYSCAN, NULL)) {
        sScan.running = TRUE;
        stopKeyScan(hwndDlg);
        return;
    }
    sScan.running = TRUE;
}

static BOOL pollKeyScan(HWND hwndDlg) {
    int i;
    struct DInputState state = DInputGetKeys(sKeyboard, sInstance, hwndDlg);
    BYTE* deviceState = state.deviceState;
    deviceState[0] = 0;
    for (i = 0; i < (int)sizeof(state.deviceState); i++) {
        if (deviceState[i] >> 7) {
            *sScan.target = (BYTE)i;
            setButtonLabel(hwndDlg, sScan.dlgItem, *sScan.target);
            return TRUE;
        }
    }
    return FALSE;
}

static void stopKeyScan(HWND hwndDlg) {
    if (!sScan.running)
        return;

    sScan.running = FALSE;
    KillTimer(hwndDlg, TIMER_KEYSCAN);

    if (sScan.hBlocker)
        DestroyWindow(sScan.hBlocker);

    sScan.hBlocker = NULL;

    if (sScan.hFocus && IsWindow(sScan.hFocus))
        SetFocus(sScan.hFocus);

    sScan.hFocus = NULL;
}

static void setButtonLabel(HWND hwndDlg, int nIDDlgItem, BYTE returnVariable) {
    HWND hDlgItem = GetDlgItem(hwndDlg, nIDDlgItem);
    wchar_t* name = DInputGetKeyName(sKeyboard, returnVariable);
    SetWindowTextW(hDlgItem, name);
    free(name);
}

static void setEditBoxContent(HWND hwndDlg, int nIDDlgItem, BYTE* returnVariable) {
    char lpch[4];
    HWND hDlgItem = GetDlgItem(hwndDlg, nIDDlgItem);
    Edit_LimitText(hDlgItem, 3);
    _itoa_s(*returnVariable, lpch, sizeof(lpch), 10);
    SetWindowTextA(hDlgItem, lpch);
}

static void setFloatEditBoxContent(HWND hwndDlg, int nIDDlgItem, float* returnVariable) {
    char lpch[32];
    errno_t err;
    HWND hDlgItem = GetDlgItem(hwndDlg, nIDDlgItem);
    Edit_LimitText(hDlgItem, 8);
    err = _gcvt_s(lpch, sizeof(lpch), *returnVariable, 7);
    SetWindowTextA(hDlgItem, lpch);
}

static void setListRow(HWND hwndDlg, int Index, int Key, float multX, float multY) {
    HWND hDlgItem = GetDlgItem(hwndDlg, IDC_MODIFIERS);
    LVITEMA LvItem;
    LvItem = (LVITEMA){ 0 };
    LvItem.mask = LVIF_TEXT;
    LvItem.cchTextMax = 256;

    LvItem.iItem = Index;
    LvItem.iSubItem = 0;
    if (Key != 0) {
        wchar_t* name = DInputGetKeyName(sKeyboard, Key);
        LvItem.pszText = (char*)name; //this bich refuses to be ascii so gotta use unicode functions
        SendMessageW(hDlgItem, LVM_SETITEMW, 0, (LPARAM)&LvItem);
        free(name);
    }
    else {
        LvItem.pszText = "Not set";
        SendMessageA(hDlgItem, LVM_SETITEMA, 0, (LPARAM)&LvItem);
    }

    {
        char lpch[100];
        LvItem.iSubItem = 1;
        _gcvt_s(lpch, sizeof(lpch), multX, 5);
        LvItem.pszText = lpch;
        SendMessageA(hDlgItem, LVM_SETITEMA, 0, (LPARAM)&LvItem);

        LvItem.iSubItem = 2;
        _gcvt_s(lpch, sizeof(lpch), multY, 5);
        LvItem.pszText = lpch;
        SendMessageA(hDlgItem, LVM_SETITEMA, 0, (LPARAM)&LvItem);
    }
}

static void resetButtonLabels(HWND hwndDlg) {
    setEditBoxContent(hwndDlg, IDC_CARDINALX, &config.rangeCardinalX);
    setEditBoxContent(hwndDlg, IDC_CARDINALY, &config.rangeCardinalY);
    setEditBoxContent(hwndDlg, IDC_DIAGONALX, &config.rangeDiagonalX);
    setEditBoxContent(hwndDlg, IDC_DIAGONALY, &config.rangeDiagonalY);

    setButtonLabel(hwndDlg, IDC_ABUTTON, config.keybindA);
    setButtonLabel(hwndDlg, IDC_BBUTTON, config.keybindB);
    setButtonLabel(hwndDlg, IDC_START, config.keybindStart);
    setButtonLabel(hwndDlg, IDC_LTRIG, config.keybindL);
    setButtonLabel(hwndDlg, IDC_ZTRIG, config.keybindZ);
    setButtonLabel(hwndDlg, IDC_RTRIG, config.keybindR);
    setButtonLabel(hwndDlg, IDC_ANALOGLEFT, config.keybindLeft);
    setButtonLabel(hwndDlg, IDC_ANALOGRIGHT, config.keybindRight);
    setButtonLabel(hwndDlg, IDC_ANALOGUP, config.keybindUp);
    setButtonLabel(hwndDlg, IDC_ANALOGDOWN, config.keybindDown);
    setButtonLabel(hwndDlg, IDC_CLEFT, config.keybindCLeft);
    setButtonLabel(hwndDlg, IDC_CRIGHT, config.keybindCRight);
    setButtonLabel(hwndDlg, IDC_CUP, config.keybindCUp);
    setButtonLabel(hwndDlg, IDC_CDOWN, config.keybindCDown);
    setButtonLabel(hwndDlg, IDC_DPADLEFT, config.keybindDpadLeft);
    setButtonLabel(hwndDlg, IDC_DPADRIGHT, config.keybindDpadRight);
    setButtonLabel(hwndDlg, IDC_DPADUP, config.keybindDpadUp);
    setButtonLabel(hwndDlg, IDC_DPADDOWN, config.keybindDpadDown);

    int i;
    for (i = 0; i < 50; i++) {
        setListRow(hwndDlg, i, config.modifiers[i].keybind, config.modifiers[i].multiplierX, config.modifiers[i].multiplierY);
    }
}
