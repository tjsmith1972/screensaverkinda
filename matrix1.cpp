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

class MatrixScreensaver {
private:
    HWND hwnd;
    HDC hdc;
    HBITMAP hBitmap;
    HDC memDC;
    int screenWidth;
    int screenHeight;
    std::vector<MatrixColumn> columns;
    std::mt19937 rng;
    HFONT hFont;
    
    // Matrix characters (mix of katakana, numbers, and symbols)
    const char* matrixChars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!@#$%^&*()_+-=[]{}|;:,.<>?";
    
public:
    MatrixScreensaver() : rng(static_cast<unsigned>(time(nullptr))) {
        screenWidth = GetSystemMetrics(SM_CXSCREEN);
        screenHeight = GetSystemMetrics(SM_CYSCREEN);
    }
    
    void Initialize(HWND window) {
        hwnd = window;
        hdc = GetDC(hwnd);
        
        // Create memory DC for double buffering
        memDC = CreateCompatibleDC(hdc);
        hBitmap = CreateCompatibleBitmap(hdc, screenWidth, screenHeight);
        SelectObject(memDC, hBitmap);
        
        // Create font
        hFont = CreateFont(
            16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, "Courier New"
        );
        SelectObject(memDC, hFont);
        
        // Initialize columns
        int columnWidth = 12;
        int numColumns = screenWidth / columnWidth;
        columns.resize(numColumns);
        
        for (int i = 0; i < numColumns; i++) {
            InitializeColumn(i, columnWidth);
        }
        
        // Set initial background to black
        RECT rect = {0, 0, screenWidth, screenHeight};
        HBRUSH blackBrush = CreateSolidBrush(RGB(0, 0, 0));
        FillRect(memDC, &rect, blackBrush);
        DeleteObject(blackBrush);
    }
    
    void InitializeColumn(int index, int columnWidth) {
        MatrixColumn& col = columns[index];
        col.x = index * columnWidth;
        col.y = -(rng() % 100);
        col.length = 10 + (rng() % 20);
        col.speed = 1 + (rng() % 3);
        col.chars.resize(col.length);
        col.isActive = (rng() % 100) < 70; // 70% chance of being active
        
        // Fill with random characters
        for (int i = 0; i < col.length; i++) {
            col.chars[i] = matrixChars[rng() % strlen(matrixChars)];
        }
    }
    
    void Update() {
        // Fade effect - fill with semi-transparent black
        RECT rect = {0, 0, screenWidth, screenHeight};
        HBRUSH fadeBrush = CreateSolidBrush(RGB(0, 0, 0));
        
        // Create a pattern for fade effect
        for (int y = 0; y < screenHeight; y += 2) {
            for (int x = 0; x < screenWidth; x += 2) {
                SetPixel(memDC, x, y, RGB(0, 0, 0));
            }
        }
        
        DeleteObject(fadeBrush);
        
        // Update each column
        for (size_t i = 0; i < columns.size(); i++) {
            MatrixColumn& col = columns[i];
            
            if (!col.isActive) {
                // Randomly reactivate columns
                if ((rng() % 1000) < 5) {
                    InitializeColumn(i, 12);
                }
                continue;
            }
            
            // Move column down
            col.y += col.speed;
            
            // Draw characters in column
            for (int j = 0; j < col.length; j++) {
                int charY = col.y + (j * 16);
                
                if (charY >= 0 && charY < screenHeight) {
                    // Calculate color intensity (brighter at the head)
                    int intensity = 255 - (j * 255 / col.length);
                    if (j == 0) intensity = 255; // Head is always brightest
                    
                    COLORREF color = RGB(0, intensity, 0);
                    SetTextColor(memDC, color);
                    SetBkColor(memDC, RGB(0, 0, 0));
                    
                    // Occasionally change character
                    if ((rng() % 100) < 10) {
                        col.chars[j] = matrixChars[rng() % strlen(matrixChars)];
                    }
                    
                    // Draw character
                    char str[2] = {col.chars[j], '\0'};
                    TextOut(memDC, col.x, charY, str, 1);
                }
            }
            
            // Reset column when it goes off screen
            if (col.y > screenHeight + (col.length * 16)) {
                InitializeColumn(i, 12);
                // Sometimes deactivate for variety
                if ((rng() % 100) < 20) {
                    col.isActive = false;
                }
            }
        }
    }
    
    void Render() {
        // Copy from memory DC to screen
        BitBlt(hdc, 0, 0, screenWidth, screenHeight, memDC, 0, 0, SRCCOPY);
    }
    
    void Cleanup() {
        if (hFont) DeleteObject(hFont);
        if (hBitmap) DeleteObject(hBitmap);
        if (memDC) DeleteDC(memDC);
        if (hdc) ReleaseDC(hwnd, hdc);
    }
};

// Global variables
MatrixScreensaver* g_screensaver = nullptr;
bool g_isPreview = false;

// Window procedure
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_CREATE:
            SetTimer(hwnd, 1, 50, nullptr); // 20 FPS
            if (g_screensaver) {
                g_screensaver->Initialize(hwnd);
            }
            return 0;
            
        case WM_TIMER:
            if (g_screensaver) {
                g_screensaver->Update();
                g_screensaver->Render();
            }
            return 0;
            
        case WM_KEYDOWN:
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MOUSEMOVE:
            if (!g_isPreview) {
                PostQuitMessage(0);
            }
            return 0;
            
        case WM_DESTROY:
            KillTimer(hwnd, 1);
            if (g_screensaver) {
                g_screensaver->Cleanup();
                delete g_screensaver;
                g_screensaver = nullptr;
            }
            PostQuitMessage(0);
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
                case 'c': // Configuration (not implemented)
                    MessageBox(nullptr, "Matrix Screensaver\n\nNo configuration options available.", 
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
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    
    RegisterClass(&wc);
    
    // Create screensaver instance
    g_screensaver = new MatrixScreensaver();
    
    // Create window
    HWND hwnd;
    if (g_isPreview) {
        // Preview mode - smaller window
        hwnd = CreateWindowEx(
            0, CLASS_NAME, "Matrix Screensaver",
            WS_CHILD | WS_VISIBLE,
            0, 0, 200, 150,
            GetDesktopWindow(), nullptr, hInstance, nullptr
        );
    } else {
        // Full screen mode
        hwnd = CreateWindowEx(
            WS_EX_TOPMOST, CLASS_NAME, "Matrix Screensaver",
            WS_POPUP | WS_VISIBLE,
            0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN),
            nullptr, nullptr, hInstance, nullptr
        );
        ShowCursor(FALSE);
    }
    
    if (!hwnd) {
        delete g_screensaver;
        return -1;
    }
    
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    
    // Message loop
    MSG msg = {};
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    if (!g_isPreview) {
        ShowCursor(TRUE);
    }
    
    return 0;
}
