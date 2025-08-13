#include <windows.h>
#include <time.h>
#include <vector>
#include <random>

// Window class name
const char* CLASS_NAME = "MatrixScreensaver";

// Matrix column structure
struct MatrixColumn {
    int x;
    int y;
    int length;
    int speed;
    std::vector<char> chars;
    bool isActive;
};

// Monitor information structure
struct MonitorInfo {
    RECT rect;
    HWND hwnd;
    HDC hdc;
    HDC memDC;
    HBITMAP hBitmap;
    HFONT hFont;
    std::vector<MatrixColumn> columns;
    int width;
    int height;
};

class MatrixScreensaver {
private:
    std::vector<MonitorInfo> monitors;
    std::mt19937 rng;
    
    // Matrix characters
    const char* matrixChars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!@#$%^&*()_+-=[]{}|;:,.<>?";
    
public:
    MatrixScreensaver() : rng(static_cast<unsigned>(time(nullptr))) {}
    
    // Callback for enumerating monitors
    static BOOL CALLBACK MonitorEnumProc(HMONITOR hMonitor, HDC hdcMonitor, LPRECT lprcMonitor, LPARAM dwData) {
        MatrixScreensaver* screensaver = reinterpret_cast<MatrixScreensaver*>(dwData);
        
        MONITORINFO mi;
        mi.cbSize = sizeof(MONITORINFO);
        GetMonitorInfo(hMonitor, &mi);
        
        MonitorInfo monInfo;
        monInfo.rect = mi.rcMonitor;
        monInfo.width = mi.rcMonitor.right - mi.rcMonitor.left;
        monInfo.height = mi.rcMonitor.bottom - mi.rcMonitor.top;
        monInfo.hwnd = nullptr;
        monInfo.hdc = nullptr;
        monInfo.memDC = nullptr;
        monInfo.hBitmap = nullptr;
        monInfo.hFont = nullptr;
        
        screensaver->monitors.push_back(monInfo);
        return TRUE;
    }
    
    void EnumerateMonitors() {
        monitors.clear();
        EnumDisplayMonitors(nullptr, nullptr, MonitorEnumProc, reinterpret_cast<LPARAM>(this));
    }
    
    void CreateWindowForMonitor(int monitorIndex, HINSTANCE hInstance) {
        MonitorInfo& monitor = monitors[monitorIndex];
        
        // Create window for this monitor
        monitor.hwnd = CreateWindowEx(
            WS_EX_TOPMOST,
            CLASS_NAME,
            "Matrix Screensaver",
            WS_POPUP,
            monitor.rect.left,
            monitor.rect.top,
            monitor.width,
            monitor.height,
            nullptr,
            nullptr,
            hInstance,
            reinterpret_cast<LPVOID>(static_cast<LONG_PTR>(monitorIndex))
        );
    }
    
    void InitializeMonitor(int monitorIndex) {
        MonitorInfo& monitor = monitors[monitorIndex];
        
        if (!monitor.hwnd) return;
        
        monitor.hdc = GetDC(monitor.hwnd);
        
        // Create memory DC for double buffering
        monitor.memDC = CreateCompatibleDC(monitor.hdc);
        monitor.hBitmap = CreateCompatibleBitmap(monitor.hdc, monitor.width, monitor.height);
        SelectObject(monitor.memDC, monitor.hBitmap);
        
        // Create font
        monitor.hFont = CreateFont(
            16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, "Courier New"
        );
        SelectObject(monitor.memDC, monitor.hFont);
        
        // Initialize columns for this monitor
        int columnWidth = 12;
        int numColumns = monitor.width / columnWidth;
        monitor.columns.resize(numColumns);
        
        for (int i = 0; i < numColumns; i++) {
            InitializeColumn(monitorIndex, i, columnWidth);
        }
        
        // Set initial background to black
        RECT rect = {0, 0, monitor.width, monitor.height};
        HBRUSH blackBrush = CreateSolidBrush(RGB(0, 0, 0));
        FillRect(monitor.memDC, &rect, blackBrush);
        DeleteObject(blackBrush);
    }
    
    void InitializeColumn(int monitorIndex, int columnIndex, int columnWidth) {
        MonitorInfo& monitor = monitors[monitorIndex];
        MatrixColumn& col = monitor.columns[columnIndex];
        
        col.x = columnIndex * columnWidth;
        col.y = -(rng() % 100);
        col.length = 10 + (rng() % 20);
        col.speed = 1 + (rng() % 3);
        col.chars.resize(col.length);
        col.isActive = (rng() % 100) < 70;
        
        // Fill with random characters
        for (int i = 0; i < col.length; i++) {
            col.chars[i] = matrixChars[rng() % strlen(matrixChars)];
        }
    }
    
    void UpdateMonitor(int monitorIndex) {
        MonitorInfo& monitor = monitors[monitorIndex];
        
        if (!monitor.memDC) return;
        
        // Better fade effect using FillRect with alpha blending simulation
        RECT fadeRect = {0, 0, monitor.width, monitor.height};
        HBRUSH fadeBrush = CreateSolidBrush(RGB(0, 0, 0));
        
        // Create a more efficient fade by drawing black rectangles with spacing
        for (int y = 0; y < monitor.height; y += 4) {
            for (int x = 0; x < monitor.width; x += 4) {
                RECT pixelRect = {x, y, x + 2, y + 2};
                FillRect(monitor.memDC, &pixelRect, fadeBrush);
            }
        }
        DeleteObject(fadeBrush);
        
        // Update each column on this monitor
        for (size_t i = 0; i < monitor.columns.size(); i++) {
            MatrixColumn& col = monitor.columns[i];
            
            if (!col.isActive) {
                if ((rng() % 1000) < 5) {
                    InitializeColumn(monitorIndex, i, 12);
                }
                continue;
            }
            
            col.y += col.speed;
            
            // Draw characters in column
            for (int j = 0; j < col.length; j++) {
                int charY = col.y + (j * 16);
                
                if (charY >= 0 && charY < monitor.height) {
                    int intensity = 255 - (j * 255 / col.length);
                    if (j == 0) intensity = 255;
                    
                    COLORREF color = RGB(0, intensity, 0);
                    SetTextColor(monitor.memDC, color);
                    SetBkColor(monitor.memDC, RGB(0, 0, 0));
                    
                    if ((rng() % 100) < 10) {
                        col.chars[j] = matrixChars[rng() % strlen(matrixChars)];
                    }
                    
                    char str[2] = {col.chars[j], '\0'};
                    TextOut(monitor.memDC, col.x, charY, str, 1);
                }
            }
            
            if (col.y > monitor.height + (col.length * 16)) {
                InitializeColumn(monitorIndex, i, 12);
                if ((rng() % 100) < 20) {
                    col.isActive = false;
                }
            }
        }
    }
    
    void RenderMonitor(int monitorIndex) {
        MonitorInfo& monitor = monitors[monitorIndex];
        
        if (!monitor.hdc || !monitor.memDC) return;
        
        BitBlt(monitor.hdc, 0, 0, monitor.width, monitor.height, 
               monitor.memDC, 0, 0, SRCCOPY);
    }
    
    void UpdateAll() {
        for (size_t i = 0; i < monitors.size(); i++) {
            UpdateMonitor(i);
        }
    }
    
    void RenderAll() {
        for (size_t i = 0; i < monitors.size(); i++) {
            RenderMonitor(i);
        }
    }
    
    void CleanupMonitor(int monitorIndex) {
        MonitorInfo& monitor = monitors[monitorIndex];
        
        if (monitor.hFont) DeleteObject(monitor.hFont);
        if (monitor.hBitmap) DeleteObject(monitor.hBitmap);
        if (monitor.memDC) DeleteDC(monitor.memDC);
        if (monitor.hdc) ReleaseDC(monitor.hwnd, monitor.hdc);
    }
    
    void CleanupAll() {
        for (size_t i = 0; i < monitors.size(); i++) {
            CleanupMonitor(i);
        }
        monitors.clear();
    }
    
    size_t GetMonitorCount() const {
        return monitors.size();
    }
    
    // Add public method to get monitor window handle
    HWND GetMonitorWindow(int monitorIndex) const {
        if (monitorIndex >= 0 && monitorIndex < static_cast<int>(monitors.size())) {
            return monitors[monitorIndex].hwnd;
        }
        return nullptr;
    }
    
    // Add public method to show all windows
    void ShowAllWindows() {
        for (size_t i = 0; i < monitors.size(); i++) {
            if (monitors[i].hwnd) {
                ShowWindow(monitors[i].hwnd, SW_SHOW);
                UpdateWindow(monitors[i].hwnd);
            }
        }
    }
};

// Global variables
MatrixScreensaver* g_screensaver = nullptr;
bool g_isPreview = false;
UINT_PTR g_timerId = 0;
POINT g_lastMousePos = {0, 0};
bool g_mouseInitialized = false;

// Window procedure
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    static int monitorIndex = -1;
    
    switch (uMsg) {
        case WM_CREATE: {
            CREATESTRUCT* cs = reinterpret_cast<CREATESTRUCT*>(lParam);
            monitorIndex = static_cast<int>(reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
            
            // Only set timer for the first monitor
            if (monitorIndex == 0 && g_screensaver) {
                g_timerId = SetTimer(hwnd, 1, 50, nullptr);
            }
            
            if (g_screensaver && monitorIndex >= 0) {
                g_screensaver->InitializeMonitor(monitorIndex);
            }
            return 0;
        }
            
        case WM_TIMER:
            if (monitorIndex == 0 && g_screensaver) {
                g_screensaver->UpdateAll();
                g_screensaver->RenderAll();
            }
            return 0;
            
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
            if (!g_isPreview) {
                PostQuitMessage(0);
            }
            return 0;
            
        case WM_MOUSEMOVE: {
            if (g_isPreview) return 0;
            
            POINT currentPos;
            GetCursorPos(&currentPos);
            
            if (!g_mouseInitialized) {
                g_lastMousePos = currentPos;
                g_mouseInitialized = true;
                return 0;
            }
            
            // Only exit if mouse moved significantly
            int deltaX = abs(currentPos.x - g_lastMousePos.x);
            int deltaY = abs(currentPos.y - g_lastMousePos.y);
            
            if (deltaX > 5 || deltaY > 5) {
                PostQuitMessage(0);
            }
            return 0;
        }
            
        case WM_ACTIVATE:
            if (LOWORD(wParam) == WA_INACTIVE && !g_isPreview) {
                PostQuitMessage(0);
            }
            return 0;
            
        case WM_DESTROY:
            if (monitorIndex == 0 && g_timerId) {
                KillTimer(hwnd, g_timerId);
                g_timerId = 0;
            }
            return 0;
            
        case WM_CLOSE:
            if (!g_isPreview) {
                PostQuitMessage(0);
            }
            return 0;
    }
    
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

// Entry point
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Parse command line
    if (strlen(lpCmdLine) > 0) {
        if (lpCmdLine[0] == '/' || lpCmdLine[0] == '-') {
            char option = tolower(lpCmdLine[1]);
            switch (option) {
                case 's': // Run screensaver
                    break;
                case 'p': // Preview mode
                    g_isPreview = true;
                    break;
                case 'c': // Configuration
                    MessageBox(nullptr, "Matrix Screensaver - Multi-Monitor Edition\n\nNo configuration options available.\n\nThis screensaver will run on all connected monitors simultaneously.", 
                              "Matrix Screensaver", MB_OK | MB_ICONINFORMATION);
                    return 0;
                default:
                    return 0;
            }
        }
    }
    
    // Register window class
    WNDCLASS wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.hCursor = nullptr; // Hide cursor
    wc.style = CS_HREDRAW | CS_VREDRAW;
    
    if (!RegisterClass(&wc)) {
        MessageBox(nullptr, "Failed to register window class!", "Error", MB_OK | MB_ICONERROR);
        return -1;
    }
    
    // Create screensaver instance
    g_screensaver = new MatrixScreensaver();
    
    if (g_isPreview) {
        // Preview mode - single small window
        HWND hwnd = CreateWindowEx(
            0, CLASS_NAME, "Matrix Screensaver",
            WS_CHILD | WS_VISIBLE,
            0, 0, 200, 150,
            GetDesktopWindow(), nullptr, hInstance, 
            reinterpret_cast<LPVOID>(static_cast<LONG_PTR>(0))
        );
        
        if (!hwnd) {
            MessageBox(nullptr, "Failed to create preview window!", "Error", MB_OK | MB_ICONERROR);
            delete g_screensaver;
            return -1;
        }
        
        ShowWindow(hwnd, nCmdShow);
        UpdateWindow(hwnd);
    } else {
        // Full screen mode
        g_screensaver->EnumerateMonitors();
        
        if (g_screensaver->GetMonitorCount() == 0) {
            MessageBox(nullptr, "No monitors detected!", "Error", MB_OK | MB_ICONERROR);
            delete g_screensaver;
            return -1;
        }
        
        // Create windows for all monitors
        for (size_t i = 0; i < g_screensaver->GetMonitorCount(); i++) {
            g_screensaver->CreateWindowForMonitor(static_cast<int>(i), hInstance);
        }
        
        // Show all windows using the public method
        g_screensaver->ShowAllWindows();
        
        ShowCursor(FALSE);
        
        // Initialize mouse position
        GetCursorPos(&g_lastMousePos);
        g_mouseInitialized = true;
    }
    
    // Message loop
    MSG msg = {};
    while (GetMessage(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    if (!g_isPreview) {
        ShowCursor(TRUE);
    }
    
    // Cleanup
    if (g_screensaver) {
        g_screensaver->CleanupAll();
        delete g_screensaver;
        g_screensaver = nullptr;
    }
    
    return 0;
}
