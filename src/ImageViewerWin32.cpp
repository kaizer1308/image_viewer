#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <string>
#include <vector>
#include <algorithm>
#include <memory>

using std::min;
using std::max;

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shlwapi.lib")

// all the app state lives here - easier than passing stuff around
struct AppState {
    HWND hwnd = nullptr;
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken = 0;
    
    std::unique_ptr<Gdiplus::Image> currentImage;
    std::wstring currentFilePath;
    std::wstring currentFolder;
    std::vector<std::wstring> imageFiles;
    size_t currentIndex = 0;
    
    float zoom = 1.0f;
    int panX = 0;
    int panY = 0;
    bool isPanning = false;
    POINT lastMousePos = {0, 0};
    
    int windowWidth = 1280;
    int windowHeight = 720;
    
    static constexpr float MIN_ZOOM = 0.1f;
    static constexpr float MAX_ZOOM = 20.0f;
};

AppState g_app;

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
void LoadImage(const std::wstring& path);
void ScanFolder(const std::wstring& folder);
void OpenFileDialog();
void NextImage();
void PreviousImage();
void ZoomIn();
void ZoomOut();
void FitToWindow();
void ResetView();
void UpdateTitle();
bool IsSupportedFormat(const std::wstring& path);

bool IsSupportedFormat(const std::wstring& path) {
    std::wstring ext = PathFindExtensionW(path.c_str());
    std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
    return ext == L".jpg" || ext == L".jpeg" || ext == L".png" || 
           ext == L".bmp" || ext == L".gif" || ext == L".tiff" || 
           ext == L".tif" || ext == L".ico" || ext == L".wmf" || ext == L".emf";
}

// grabs all images in a folder so we can navigate with arrow keys
void ScanFolder(const std::wstring& folder) {
    g_app.imageFiles.clear();
    g_app.currentFolder = folder;
    
    WIN32_FIND_DATAW findData;
    std::wstring searchPath = folder + L"\\*";
    HANDLE hFind = FindFirstFileW(searchPath.c_str(), &findData);
    
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                std::wstring filePath = folder + L"\\" + findData.cFileName;
                if (IsSupportedFormat(filePath)) {
                    g_app.imageFiles.push_back(filePath);
                }
            }
        } while (FindNextFileW(hFind, &findData));
        FindClose(hFind);
    }
    std::sort(g_app.imageFiles.begin(), g_app.imageFiles.end());
}

void LoadImage(const std::wstring& path) {
    g_app.currentImage.reset(Gdiplus::Image::FromFile(path.c_str()));
    
    if (g_app.currentImage && g_app.currentImage->GetLastStatus() == Gdiplus::Ok) {
        g_app.currentFilePath = path;
        
        // scan folder so user can browse other images too
        wchar_t folder[MAX_PATH];
        wcscpy_s(folder, path.c_str());
        PathRemoveFileSpecW(folder);
        if (g_app.currentFolder != folder) ScanFolder(folder);
        
        auto it = std::find(g_app.imageFiles.begin(), g_app.imageFiles.end(), path);
        if (it != g_app.imageFiles.end()) {
            g_app.currentIndex = std::distance(g_app.imageFiles.begin(), it);
        }
        
        ResetView();
        UpdateTitle();
        InvalidateRect(g_app.hwnd, nullptr, TRUE);
    } else {
        g_app.currentImage.reset();
        MessageBoxW(g_app.hwnd, L"Failed to load image", L"Error", MB_OK | MB_ICONERROR);
    }
}

void OpenFileDialog() {
    wchar_t filename[MAX_PATH] = L"";
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwnd;
    ofn.lpstrFilter = L"Image Files\0*.jpg;*.jpeg;*.png;*.bmp;*.gif;*.tiff;*.tif;*.ico\0All Files\0*.*\0";
    ofn.lpstrFile = filename;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = L"Open Image";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) LoadImage(filename);
}

void NextImage() {
    if (g_app.imageFiles.empty()) return;
    g_app.currentIndex = (g_app.currentIndex + 1) % g_app.imageFiles.size();
    LoadImage(g_app.imageFiles[g_app.currentIndex]);
}

void PreviousImage() {
    if (g_app.imageFiles.empty()) return;
    g_app.currentIndex = (g_app.currentIndex == 0) ? g_app.imageFiles.size() - 1 : g_app.currentIndex - 1;
    LoadImage(g_app.imageFiles[g_app.currentIndex]);
}

void ZoomIn() {
    g_app.zoom = min(g_app.zoom * 1.2f, AppState::MAX_ZOOM);
    InvalidateRect(g_app.hwnd, nullptr, TRUE);
    UpdateTitle();
}

void ZoomOut() {
    g_app.zoom = max(g_app.zoom / 1.2f, AppState::MIN_ZOOM);
    InvalidateRect(g_app.hwnd, nullptr, TRUE);
    UpdateTitle();
}

void FitToWindow() {
    if (!g_app.currentImage) return;
    RECT clientRect;
    GetClientRect(g_app.hwnd, &clientRect);
    float scaleX = (float)(clientRect.right - clientRect.left) / g_app.currentImage->GetWidth();
    float scaleY = (float)(clientRect.bottom - clientRect.top) / g_app.currentImage->GetHeight();
    g_app.zoom = min(scaleX, scaleY) * 0.95f;
    g_app.zoom = max(min(g_app.zoom, AppState::MAX_ZOOM), AppState::MIN_ZOOM);
    g_app.panX = 0;
    g_app.panY = 0;
    InvalidateRect(g_app.hwnd, nullptr, TRUE);
    UpdateTitle();
}

void ResetView() {
    g_app.zoom = 1.0f;
    g_app.panX = 0;
    g_app.panY = 0;
}

void UpdateTitle() {
    std::wstring title = L"Image Viewer";
    if (g_app.currentImage) {
        wchar_t filename[MAX_PATH];
        wcscpy_s(filename, g_app.currentFilePath.c_str());
        PathStripPathW(filename);
        wchar_t titleBuf[512];
        swprintf_s(titleBuf, L"%s - %dx%d - %.0f%% - [%zu/%zu] - Image Viewer",
            filename, g_app.currentImage->GetWidth(), g_app.currentImage->GetHeight(),
            g_app.zoom * 100.0f, g_app.currentIndex + 1, g_app.imageFiles.size());
        title = titleBuf;
    }
    SetWindowTextW(g_app.hwnd, title.c_str());
}

// double buffering to avoid flicker - draw to memory first, then blit to screen
void OnPaint(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    
    RECT clientRect;
    GetClientRect(hwnd, &clientRect);
    
    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBitmap = CreateCompatibleBitmap(hdc, clientRect.right, clientRect.bottom);
    HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);
    
    HBRUSH bgBrush = CreateSolidBrush(RGB(30, 30, 30));
    FillRect(memDC, &clientRect, bgBrush);
    DeleteObject(bgBrush);
    
    if (g_app.currentImage) {
        Gdiplus::Graphics graphics(memDC);
        graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
        graphics.SetSmoothingMode(Gdiplus::SmoothingModeHighQuality);
        
        int imgWidth = (int)(g_app.currentImage->GetWidth() * g_app.zoom);
        int imgHeight = (int)(g_app.currentImage->GetHeight() * g_app.zoom);
        int x = (clientRect.right - imgWidth) / 2 + g_app.panX;
        int y = (clientRect.bottom - imgHeight) / 2 + g_app.panY;
        
        graphics.DrawImage(g_app.currentImage.get(), x, y, imgWidth, imgHeight);
    } else {
        Gdiplus::Graphics graphics(memDC);
        Gdiplus::Font font(L"Segoe UI", 16);
        Gdiplus::SolidBrush brush(Gdiplus::Color(128, 128, 128));
        Gdiplus::RectF layoutRect(0, 0, (float)clientRect.right, (float)clientRect.bottom);
        Gdiplus::StringFormat format;
        format.SetAlignment(Gdiplus::StringAlignmentCenter);
        format.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        graphics.DrawString(L"Drag and drop an image here or press Ctrl+O to open", -1, &font, layoutRect, &format, &brush);
    }
    
    BitBlt(hdc, 0, 0, clientRect.right, clientRect.bottom, memDC, 0, 0, SRCCOPY);
    SelectObject(memDC, oldBitmap);
    DeleteObject(memBitmap);
    DeleteDC(memDC);
    EndPaint(hwnd, &ps);
}

// handles all the window messages - keyboard, mouse, drag drop etc
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE:
            DragAcceptFiles(hwnd, TRUE);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        case WM_PAINT:
            OnPaint(hwnd);
            return 0;
        case WM_SIZE:
            g_app.windowWidth = LOWORD(lParam);
            g_app.windowHeight = HIWORD(lParam);
            InvalidateRect(hwnd, nullptr, TRUE);
            return 0;
        case WM_DROPFILES: {
            HDROP hDrop = (HDROP)wParam;
            wchar_t filename[MAX_PATH];
            if (DragQueryFileW(hDrop, 0, filename, MAX_PATH)) LoadImage(filename);
            DragFinish(hDrop);
            return 0;
        }
        case WM_KEYDOWN:
            switch (wParam) {
                case VK_LEFT: PreviousImage(); break;
                case VK_RIGHT: NextImage(); break;
                case VK_OEM_PLUS: case VK_ADD: ZoomIn(); break;
                case VK_OEM_MINUS: case VK_SUBTRACT: ZoomOut(); break;
                case 'F': FitToWindow(); break;
                case '0': case VK_NUMPAD0: ResetView(); InvalidateRect(hwnd, nullptr, TRUE); UpdateTitle(); break;
                case 'O': if (GetKeyState(VK_CONTROL) & 0x8000) OpenFileDialog(); break;
                case VK_ESCAPE: DestroyWindow(hwnd); break;
            }
            return 0;
        case WM_MOUSEWHEEL:
            (GET_WHEEL_DELTA_WPARAM(wParam) > 0) ? ZoomIn() : ZoomOut();
            return 0;
        case WM_LBUTTONDOWN:
        case WM_MBUTTONDOWN:
            g_app.isPanning = true;
            g_app.lastMousePos.x = GET_X_LPARAM(lParam);
            g_app.lastMousePos.y = GET_Y_LPARAM(lParam);
            SetCapture(hwnd);
            return 0;
        case WM_LBUTTONUP:
        case WM_MBUTTONUP:
            g_app.isPanning = false;
            ReleaseCapture();
            return 0;
        case WM_MOUSEMOVE:
            if (g_app.isPanning) {
                int x = GET_X_LPARAM(lParam);
                int y = GET_Y_LPARAM(lParam);
                g_app.panX += x - g_app.lastMousePos.x;
                g_app.panY += y - g_app.lastMousePos.y;
                g_app.lastMousePos.x = x;
                g_app.lastMousePos.y = y;
                InvalidateRect(hwnd, nullptr, TRUE);
            }
            return 0;
        case WM_ERASEBKGND:
            return 1; // we handle this in WM_PAINT
    }
    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow) {
    Gdiplus::GdiplusStartup(&g_app.gdiplusToken, &g_app.gdiplusStartupInput, nullptr);
    
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = L"ImageViewerClass";
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hIconSm = LoadIcon(nullptr, IDI_APPLICATION);
    RegisterClassExW(&wc);
    
    g_app.hwnd = CreateWindowExW(0, L"ImageViewerClass", L"Image Viewer", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, g_app.windowWidth, g_app.windowHeight,
        nullptr, nullptr, hInstance, nullptr);
    
    if (!g_app.hwnd) return 1;
    
    ShowWindow(g_app.hwnd, nCmdShow);
    UpdateWindow(g_app.hwnd);
    
    // load image if passed via command line
    if (lpCmdLine && lpCmdLine[0]) {
        std::wstring cmdLine = lpCmdLine;
        if (cmdLine.front() == L'"' && cmdLine.back() == L'"') {
            cmdLine = cmdLine.substr(1, cmdLine.length() - 2);
        }
        LoadImage(cmdLine);
    }
    
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    
    g_app.currentImage.reset();
    Gdiplus::GdiplusShutdown(g_app.gdiplusToken);
    return (int)msg.wParam;
}
