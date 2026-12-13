#include <windows.h>
#include <windowsx.h>
#include <vector>
#include <cmath>
#include <algorithm>

const int GRID_SIZE = 20;
const int POINT_RADIUS = 4;

struct GridPoint {
    int x;
    int y;
    bool selected;
};

std::vector<GridPoint> points;
bool isDragging = false;
bool hasCircle = false;
POINT circleCenter = {0, 0};
double circleRadius = 0.0;
double innerRadius = 0.0;
double outerRadius = 0.0;
int gridSpacing = 25;
int gridLeft = 0;
int gridTop = 0;

void CreateGrid(int width, int height) {
    points.clear();

    // Keep the grid square and centered in the window.
    gridSpacing = std::max(12, std::min(width, height) / (GRID_SIZE + 2));
    int gridWidth = gridSpacing * (GRID_SIZE - 1);
    int gridHeight = gridSpacing * (GRID_SIZE - 1);
    gridLeft = (width - gridWidth) / 2;
    gridTop = (height - gridHeight) / 2;

    for (int row = 0; row < GRID_SIZE; ++row) {
        for (int col = 0; col < GRID_SIZE; ++col) {
            GridPoint point;
            point.x = gridLeft + col * gridSpacing;
            point.y = gridTop + row * gridSpacing;
            point.selected = false;
            points.push_back(point);
        }
    }
}

void ResetGrid() {
    for (auto& point : points) {
        point.selected = false;
    }
    hasCircle = false;
    isDragging = false;
}

void SelectCirclePoints() {
    std::vector<double> errors;
    errors.reserve(points.size());

    // Distance from each grid point to the user's circle boundary.
    double smallestError = 1.0e30;
    for (const auto& point : points) {
        double dx = point.x - circleCenter.x;
        double dy = point.y - circleCenter.y;
        double distance = std::sqrt(dx * dx + dy * dy);
        double error = std::fabs(distance - circleRadius);
        errors.push_back(error);
        smallestError = std::min(smallestError, error);
    }

    // A grid point represents the circle when its radial error is
    // no greater than half the grid spacing. If none qualify, use
    // every point tied for the smallest radial error.
    double tolerance = gridSpacing / 2.0;
    bool anySelected = false;

    for (size_t i = 0; i < points.size(); ++i) {
        points[i].selected = (errors[i] <= tolerance);
        if (points[i].selected) anySelected = true;
    }

    if (!anySelected) {
        const double epsilon = 0.000001;
        for (size_t i = 0; i < points.size(); ++i) {
            points[i].selected = (std::fabs(errors[i] - smallestError) < epsilon);
        }
    }

    // The inner and outer circles pass through the nearest and
    // farthest selected grid points, respectively.
    innerRadius = 1.0e30;
    outerRadius = 0.0;

    for (const auto& point : points) {
        if (!point.selected) continue;

        double dx = point.x - circleCenter.x;
        double dy = point.y - circleCenter.y;
        double distance = std::sqrt(dx * dx + dy * dy);

        innerRadius = std::min(innerRadius, distance);
        outerRadius = std::max(outerRadius, distance);
    }

    if (innerRadius == 1.0e30) innerRadius = 0.0;
}

void DrawCircle(HDC hdc, int centerX, int centerY, double radius,
                COLORREF color, int penWidth) {
    if (radius <= 0.0) return;

    HPEN pen = CreatePen(PS_SOLID, penWidth, color);
    HGDIOBJ oldPen = SelectObject(hdc, pen);
    HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(HOLLOW_BRUSH));

    int r = static_cast<int>(std::round(radius));
    Ellipse(hdc, centerX - r, centerY - r, centerX + r, centerY + r);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(pen);
}

void DrawGrid(HDC hdc) {
    for (const auto& point : points) {
        HBRUSH brush = CreateSolidBrush(
            point.selected ? RGB(30, 100, 230) : RGB(170, 170, 170));

        HGDIOBJ oldBrush = SelectObject(hdc, brush);
        HGDIOBJ oldPen = SelectObject(hdc, GetStockObject(NULL_PEN));

        Ellipse(hdc,
                point.x - POINT_RADIUS, point.y - POINT_RADIUS,
                point.x + POINT_RADIUS, point.y + POINT_RADIUS);

        SelectObject(hdc, oldPen);
        SelectObject(hdc, oldBrush);
        DeleteObject(brush);
    }
}

LRESULT CALLBACK WindowProcedure(HWND hwnd, UINT message,
                                  WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_SIZE: {
        RECT client;
        GetClientRect(hwnd, &client);
        CreateGrid(client.right, client.bottom);
        InvalidateRect(hwnd, NULL, TRUE);
        return 0;
    }

    case WM_LBUTTONDOWN:
        ResetGrid();
        circleCenter.x = GET_X_LPARAM(lParam);
        circleCenter.y = GET_Y_LPARAM(lParam);
        circleRadius = 0.0;
        isDragging = true;
        SetCapture(hwnd);
        InvalidateRect(hwnd, NULL, TRUE);
        return 0;

    case WM_MOUSEMOVE:
        if (isDragging) {
            int mouseX = GET_X_LPARAM(lParam);
            int mouseY = GET_Y_LPARAM(lParam);
            double dx = mouseX - circleCenter.x;
            double dy = mouseY - circleCenter.y;
            circleRadius = std::sqrt(dx * dx + dy * dy);
            InvalidateRect(hwnd, NULL, TRUE);
        }
        return 0;

    case WM_LBUTTONUP:
        if (isDragging) {
            int mouseX = GET_X_LPARAM(lParam);
            int mouseY = GET_Y_LPARAM(lParam);
            double dx = mouseX - circleCenter.x;
            double dy = mouseY - circleCenter.y;
            circleRadius = std::sqrt(dx * dx + dy * dy);

            isDragging = false;
            ReleaseCapture();
            hasCircle = true;
            SelectCirclePoints();
            InvalidateRect(hwnd, NULL, TRUE);
        }
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        RECT client;
        GetClientRect(hwnd, &client);
        FillRect(hdc, &client, (HBRUSH)(COLOR_WINDOW + 1));

        DrawGrid(hdc);

        if (isDragging) {
            DrawCircle(hdc, circleCenter.x, circleCenter.y,
                       circleRadius, RGB(30, 100, 230), 3);
        } else if (hasCircle) {
            DrawCircle(hdc, circleCenter.x, circleCenter.y,
                       circleRadius, RGB(30, 100, 230), 3);
            DrawCircle(hdc, circleCenter.x, circleCenter.y,
                       innerRadius, RGB(220, 40, 40), 1);
            DrawCircle(hdc, circleCenter.x, circleCenter.y,
                       outerRadius, RGB(220, 40, 40), 1);
        }

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, message, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCommand) {
    const wchar_t CLASS_NAME[] = L"CircleRasterizationWindow";

    WNDCLASSW windowClass = {};
    windowClass.lpfnWndProc = WindowProcedure;
    windowClass.hInstance = instance;
    windowClass.lpszClassName = CLASS_NAME;
    windowClass.hCursor = LoadCursor(NULL, IDC_CROSS);
    windowClass.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    if (!RegisterClassW(&windowClass)) return 1;

    HWND hwnd = CreateWindowExW(
        0, CLASS_NAME, L"Problem 1 - Circle Rasterization",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 700,
        NULL, NULL, instance, NULL);

    if (!hwnd) return 1;

    RECT client;
    GetClientRect(hwnd, &client);
    CreateGrid(client.right, client.bottom);

    ShowWindow(hwnd, showCommand);
    UpdateWindow(hwnd);

    MSG message;
    while (GetMessage(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessage(&message);
    }

    return static_cast<int>(message.wParam);
}
