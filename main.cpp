
#include <windows.h>
#include <gdiplus.h>

// Global variables
HWND hwnd;
ULONG_PTR gdiplusToken;
Gdiplus::Image* gifImage = nullptr;
UINT frameCount = 0;
GUID frameGuid = Gdiplus::FrameDimensionTime;
UINT currentFrame = 0;
int windowWidth = 300;
int windowHeight = 300;

// Function declarations
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void InitializeGIF(const wchar_t* filePath);
void RenderFrame(UINT frameIndex);
void Cleanup();

/**
 * Entry point of the application
 */
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE /*hPrevInstance*/, LPSTR /*lpCmdLine*/, int nCmdShow) {
    // Register window class
    const wchar_t CLASS_NAME[] = L"GIF Player Window";
    
    WNDCLASSEXW wc = { };
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL; // No background brush for transparency
    wc.lpszClassName = CLASS_NAME;
    
    RegisterClassExW(&wc);
    
    // Get desktop work area
    RECT desktopRect;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &desktopRect, 0);
    
    // Create window with layered style for transparency
    hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_TRANSPARENT,
        CLASS_NAME,
        L"GIF Player",
        WS_POPUP,
        desktopRect.right - windowWidth,
        desktopRect.bottom - windowHeight,
        windowWidth,
        windowHeight,
        NULL,
        NULL,
        hInstance,
        NULL
    );
    
    if (hwnd == NULL) {
        return 0;
    }
    
    // Initialize GDI+
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);
    
    // Load GIF file - replace with your actual GIF path
    InitializeGIF(L"animation.gif");
    
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);
    
    // Message loop
    MSG msg = { };
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    // Cleanup resources
    Cleanup();
    Gdiplus::GdiplusShutdown(gdiplusToken);
    
    return 0;
}

/**
 * Window procedure function
 */
LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    static UINT_PTR timerId = 1;
    
    switch (uMsg) {
        case WM_CREATE:
            // Start timer for animation (100ms default)
            SetTimer(hwnd, timerId, 60, NULL);
            break;
        
        case WM_TIMER:
            if (frameCount > 0) {
                currentFrame = (currentFrame + 1) % frameCount;
                RenderFrame(currentFrame);
            }
            break;
        
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            
            // Create memory DC for double buffering
            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP memBitmap = CreateCompatibleBitmap(hdc, windowWidth, windowHeight);
            HBITMAP oldBitmap = (HBITMAP)SelectObject(memDC, memBitmap);
            
            // Create GDI+ graphics object from memory DC
            Gdiplus::Graphics graphics(memDC);
            
            // Clear with transparent color
            graphics.Clear(Gdiplus::Color(0, 0, 0, 0));
            
            if (gifImage) {
                // Draw GIF frame
                graphics.DrawImage(gifImage, 0, 0);
            }
            
            // Update layered window
            POINT ptSrc = {0, 0};
            RECT rcClient;
            GetClientRect(hwnd, &rcClient);
            SIZE size = {rcClient.right, rcClient.bottom};
            BLENDFUNCTION blend = {0};
            blend.BlendOp = AC_SRC_OVER;
            blend.SourceConstantAlpha = 255;
            blend.AlphaFormat = AC_SRC_ALPHA;
            
            UpdateLayeredWindow(hwnd, NULL, NULL, &size, memDC, &ptSrc, 0, &blend, ULW_ALPHA);
            
            // Cleanup
            SelectObject(memDC, oldBitmap);
            DeleteObject(memBitmap);
            DeleteDC(memDC);
            
            EndPaint(hwnd, &ps);
            break;
        }
        
        case WM_ERASEBKGND:
            // Prevent background erasing
            return 1;
        
        case WM_DESTROY:
            KillTimer(hwnd, timerId);
            PostQuitMessage(0);
            return 0;
    }
    
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

/**
 * Initialize and load GIF image, automatically adjust window size to match GIF dimensions
 */
void InitializeGIF(const wchar_t* filePath) {
    // Load image from file
    gifImage = Gdiplus::Image::FromFile(filePath);
    
    if (gifImage && gifImage->GetLastStatus() == Gdiplus::Ok) {
        // Get actual GIF dimensions
        windowWidth = gifImage->GetWidth();
        windowHeight = gifImage->GetHeight();
        
        // Update window position and size to match GIF
        RECT desktopRect;
        SystemParametersInfoW(SPI_GETWORKAREA, 0, &desktopRect, 0);
        
        SetWindowPos(
            hwnd,
            HWND_TOPMOST,
            desktopRect.right - windowWidth,
            desktopRect.bottom - windowHeight,
            windowWidth,
            windowHeight,
            SWP_SHOWWINDOW | SWP_NOACTIVATE
        );
        
        // Get frame dimensions count correctly
        UINT dimensionCount = gifImage->GetFrameDimensionsCount();
        
        if (dimensionCount > 0) {
            // Allocate memory for dimension IDs
            GUID* pDimensionIDs = new GUID[dimensionCount];
            
            // Get actual dimension IDs
            Gdiplus::Status status = gifImage->GetFrameDimensionsList(pDimensionIDs, dimensionCount);
            
            if (status == Gdiplus::Ok) {
                // For GIFs, we typically want the time dimension
                frameGuid = pDimensionIDs[0];
                
                // Get frame count for this dimension
                frameCount = gifImage->GetFrameCount(&frameGuid);
            }
            
            delete[] pDimensionIDs;
        }
    }
}

/**
 * Render specific frame of the GIF
 */
void RenderFrame(UINT frameIndex) {
    if (gifImage && frameCount > 0) {
        // Select active frame
        gifImage->SelectActiveFrame(&frameGuid, frameIndex);
        
        // Trigger repaint
        InvalidateRect(hwnd, NULL, FALSE);
    }
}

/**
 * Cleanup allocated resources
 */
void Cleanup() {
    if (gifImage) {
        delete gifImage;
        gifImage = nullptr;
    }
}
