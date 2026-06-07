#include "DrawEngine.h"

#pragma comment(lib, "gdiplus.lib")

DrawEngine::DrawEngine(HDC hdc, HWND hwnd, int pxPerBlock,
                       int width, int height) :
hdc(hdc), hwnd(hwnd), width(width), height(height),
pxPerBlock(pxPerBlock), mascotImage(NULL)
{
    GetClientRect(hwnd, &rect);
    clientHeight = rect.bottom;

    // Initialize GDI+
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, NULL);

    // Load mascot image from file next to the executable
    WCHAR exePath[MAX_PATH];
    GetModuleFileNameW(NULL, exePath, MAX_PATH);
    WCHAR *lastSlash = wcsrchr(exePath, L'\\');
    if (lastSlash) *(lastSlash + 1) = L'\0';
    if (wcslen(exePath) + wcslen(L"mascot.png") < MAX_PATH) {
        wcscat(exePath, L"mascot.png");
        mascotImage = Gdiplus::Image::FromFile(exePath);
        if (mascotImage && mascotImage->GetLastStatus() != Gdiplus::Ok) {
            delete mascotImage;
            mascotImage = NULL;
        }
    }

    SaveDC(hdc);

    // Set up coordinate system
    SetMapMode(hdc, MM_ISOTROPIC);
    SetViewportExtEx(hdc, pxPerBlock, pxPerBlock, 0);
    SetWindowExtEx(hdc, 1, -1, 0);
    SetViewportOrgEx(hdc, 0, rect.bottom, 0);

    // Set default colors
    SetTextColor(hdc, RGB(255,255,255));
    SetBkColor(hdc, RGB(70,70,70));
    SetBkMode(hdc, TRANSPARENT);
}

DrawEngine::~DrawEngine()
{
    // Restore coordinate system
    RestoreDC(hdc, -1);

    // Clean up GDI+
    if (mascotImage) {
        delete mascotImage;
        mascotImage = NULL;
    }
    Gdiplus::GdiplusShutdown(gdiplusToken);
}

void DrawEngine::drawBlock(int x, int y, COLORREF color)
{
    HBRUSH hBrush = CreateSolidBrush(color);
    rect.left = x;
    rect.right = x + 1;
    rect.top = y;
    rect.bottom = y + 1;

    FillRect(hdc, &rect, hBrush);

    // Draw mascot on colored blocks (not black background)
    if (mascotImage && color != RGB(0,0,0)) {
        // Calculate device (pixel) coordinates
        int px = x * pxPerBlock;
        int py = clientHeight - (y + 1) * pxPerBlock;

        // Save GDI state and switch to device coordinates
        int savedDC = SaveDC(hdc);
        SetMapMode(hdc, MM_TEXT);
        SetViewportOrgEx(hdc, 0, 0, NULL);

        // Use GDI+ in device coordinate space
        {
            Gdiplus::Graphics graphics(hdc);
            graphics.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);

            int pad = 1;
            Gdiplus::Rect destRect(px + pad, py + pad,
                                   pxPerBlock - 2 * pad, pxPerBlock - 2 * pad);
            graphics.DrawImage(mascotImage, destRect);
        }

        // Restore GDI state (mapping mode etc.)
        RestoreDC(hdc, savedDC);
    }

    // Draw left and bottom black border
    MoveToEx(hdc, x, y + 1, NULL);
    LineTo(hdc, x, y);
    LineTo(hdc, x + 1, y);
    DeleteObject(hBrush);
}

void DrawEngine::drawInterface()
{
    // Draw a gray area at the right
    HBRUSH hBrush = CreateSolidBrush(RGB(70,70,70));
    rect.top = height;
    rect.left = width;
    rect.bottom = 0;
    rect.right = width + 8;
    FillRect(hdc, &rect, hBrush);
    DeleteObject(hBrush);
}

void DrawEngine::drawText(TCHAR *szText, int x, int y) const
{
    TextOut(hdc, x, y, szText, lstrlen(szText));
}

void DrawEngine::drawScore(int score, int x, int y) const
{
    TCHAR szBuffer[20];
    int len = wsprintf(szBuffer, TEXT("Score: %6d"), score);
    SetBkMode(hdc, OPAQUE);
    TextOut(hdc, x, y, szBuffer, len);
    SetBkMode(hdc, TRANSPARENT);
}

void DrawEngine::drawSpeed(int speed, int x, int y) const
{
    TCHAR szBuffer[20];
    int len = wsprintf(szBuffer, TEXT("Speed: %6d"), speed);
    SetBkMode(hdc, OPAQUE);
    TextOut(hdc, x, y, szBuffer, len);
    SetBkMode(hdc, TRANSPARENT);
}

void DrawEngine::drawNextPiece(Piece &piece, int x, int y)
{
    TCHAR szBuffer[] = TEXT("Next:");
    TextOut(hdc, x, y + 5, szBuffer, lstrlen(szBuffer));
    COLORREF color = piece.getColor();

    // Draw the piece in a 4x4 square area
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            if (piece.isPointExists(i, j))
                drawBlock(i + x, j + y, color);
            else
                drawBlock(i + x, j + y, RGB(0,0,0));
        }
    }
}
