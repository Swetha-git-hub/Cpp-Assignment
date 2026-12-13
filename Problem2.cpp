#include <windows.h>
#include <vector>
#include <cmath>
#include <string>
#include <sstream>

using namespace std;

const int GRID_SIZE = 20;
const int START_X = 80;
const int START_Y = 80;
const int SPACING = 30;
const int POINT_RADIUS = 5;

struct Point {
    double x;
    double y;
};

vector<Point> selectedPoints;

bool circleVisible = false;
double circleX = 0;
double circleY = 0;
double circleRadius = 0;

bool FitCircle() {
    int n = (int)selectedPoints.size();

    if (n < 3)
        return false;

    double sx = 0, sy = 0;
    double sxx = 0, syy = 0, sxy = 0;
    double sz = 0, sxz = 0, syz = 0;

    for (const Point& p : selectedPoints) {
        double x = p.x;
        double y = p.y;
        double z = x * x + y * y;

        sx += x;
        sy += y;
        sxx += x * x;
        syy += y * y;
        sxy += x * y;

        sz += z;
        sxz += x * z;
        syz += y * z;
    }

    double a[3][4] = {
        {sxx, sxy, sx, -sxz},
        {sxy, syy, sy, -syz},
        {sx,  sy,  (double)n, -sz}
    };

    // Solve the equations using Gaussian elimination.
    for (int i = 0; i < 3; i++) {
        int pivot = i;

        for (int j = i + 1; j < 3; j++) {
            if (fabs(a[j][i]) > fabs(a[pivot][i]))
                pivot = j;
        }

        if (fabs(a[pivot][i]) < 0.000001)
            return false;

        for (int j = 0; j < 4; j++) {
            swap(a[i][j], a[pivot][j]);
        }

        double divisor = a[i][i];

        for (int j = i; j < 4; j++)
            a[i][j] /= divisor;

        for (int k = 0; k < 3; k++) {
            if (k == i)
                continue;

            double factor = a[k][i];

            for (int j = i; j < 4; j++)
                a[k][j] -= factor * a[i][j];
        }
    }

    double A = a[0][3];
    double B = a[1][3];
    double C = a[2][3];

    circleX = -A / 2.0;
    circleY = -B / 2.0;

    double radiusSquared =
        circleX * circleX + circleY * circleY - C;

    if (radiusSquared <= 0)
        return false;

    circleRadius = sqrt(radiusSquared);
    return true;
}

void DrawGrid(HDC hdc) {
    HBRUSH grayBrush = CreateSolidBrush(RGB(150, 150, 150));
    HBRUSH blueBrush = CreateSolidBrush(RGB(0, 80, 220));

    for (int row = 0; row < GRID_SIZE; row++) {
        for (int col = 0; col < GRID_SIZE; col++) {

            int x = START_X + col * SPACING;
            int y = START_Y + row * SPACING;

            bool selected = false;

            for (const Point& p : selectedPoints) {
                if (p.x == col && p.y == row) {
                    selected = true;
                    break;
                }
            }

            HBRUSH brush = selected ? blueBrush : grayBrush;

            SelectObject(hdc, brush);

            Ellipse(hdc,
                x - POINT_RADIUS,
                y - POINT_RADIUS,
                x + POINT_RADIUS,
                y + POINT_RADIUS);
        }
    }

    DeleteObject(grayBrush);
    DeleteObject(blueBrush);
}

void DrawCircle(HDC hdc) {
    if (!circleVisible)
        return;

    int x = START_X + (int)(circleX * SPACING);
    int y = START_Y + (int)(circleY * SPACING);
    int r = (int)(circleRadius * SPACING);

    HPEN pen = CreatePen(PS_SOLID, 3, RGB(220, 30, 30));
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);

    HBRUSH oldBrush =
        (HBRUSH)SelectObject(hdc, GetStockObject(HOLLOW_BRUSH));

    Ellipse(hdc, x - r, y - r, x + r, y + r);

    SelectObject(hdc, oldPen);
    SelectObject(hdc, oldBrush);

    DeleteObject(pen);
}

void DrawMessage(HDC hdc) {
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(30, 30, 30));

    TextOutW(hdc, 80, 700,
        L"Click points to select. Press G to fit circle. Press C to clear.",
        65);
}

LRESULT CALLBACK WindowProcedure(
    HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {

    switch (message) {

    case WM_LBUTTONDOWN: {
        int mouseX = LOWORD(lParam);
        int mouseY = HIWORD(lParam);

        int col = (int)round(
            (mouseX - START_X) / (double)SPACING);

        int row = (int)round(
            (mouseY - START_Y) / (double)SPACING);

        if (col >= 0 && col < GRID_SIZE &&
            row >= 0 && row < GRID_SIZE) {

            int pointX = START_X + col * SPACING;
            int pointY = START_Y + row * SPACING;

            if (abs(mouseX - pointX) <= 12 &&
                abs(mouseY - pointY) <= 12) {

                bool found = false;

                for (int i = 0; i < (int)selectedPoints.size(); i++) {
                    if (selectedPoints[i].x == col &&
                        selectedPoints[i].y == row) {

                        selectedPoints.erase(
                            selectedPoints.begin() + i);

                        found = true;
                        break;
                    }
                }

                if (!found)
                    selectedPoints.push_back({(double)col, (double)row});

                circleVisible = false;
                InvalidateRect(hwnd, NULL, TRUE);
            }
        }

        return 0;
    }

    case WM_KEYDOWN:
        if (wParam == 'G') {
            circleVisible = FitCircle();
            InvalidateRect(hwnd, NULL, TRUE);
        }

        if (wParam == 'C') {
            selectedPoints.clear();
            circleVisible = false;
            InvalidateRect(hwnd, NULL, TRUE);
        }

        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);

        DrawGrid(hdc);
        DrawCircle(hdc);
        DrawMessage(hdc);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, message, wParam, lParam);
}

int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    LPSTR lpCmdLine,
    int nCmdShow) {

    const wchar_t CLASS_NAME[] = L"BestFitCircleWindow";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WindowProcedure;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_CROSS);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowW(
        CLASS_NAME,
        L"Problem 2 - Best Fit Circle",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        800, 800,
        NULL, NULL, hInstance, NULL);

    if (!hwnd)
        return 1;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg = {};

    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}
