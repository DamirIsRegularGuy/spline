#ifndef DRAWAREA_H
#define DRAWAREA_H

#include <QWidget>
#include <QColor>
#include "r2geom.h"

R2Point bezierCurve(
    int numPoints,
    const R2Point *q,       // Control points
    double t                // 0. <= t <= 1.
);

const int MAX_POINTS = 100;

// Catch/drag state
const int CATCH_NONE = 0;
const int CATCH_SHOW = 1;
const int CATCH_DRAG = 2;

class DrawArea: public QWidget
{
    Q_OBJECT
private:
    friend class MainWindow;

    QColor bgColor; // Background color
    int xSize;      // Window width
    int ySize;      // Window height

    // Mathematical coordinate system in window
    double xmin, xmax, ymin, ymax;
    double xCoeff, yCoeff;

    // Correspondence betwwen pixel and mathematical coord. systems
    QPoint map(const R2Point& p) const;
    R2Point invMap(const QPoint& q) const;

    QPointF mapF(const R2Point& p) const;
    R2Point invMap(const QPointF& q) const;

    // The array of points defined by mouse clicks
    int numPoints;
    R2Point q[MAX_POINTS + 1];  // Nodes of interpolation
    Qt::MouseButton mouseButtons[MAX_POINTS + 1];
    int n;                      // Number of Bezier curves ==
                                //     number of nodes - 1
    R2Point a[MAX_POINTS];      // Control points a[i], b[i] for the
    R2Point b[MAX_POINTS];      // Bezier cubic curve (q[i], q[i+1])
    bool drawSpline;
    bool showControlPoints;
    bool closedContour;
    bool detectCornerPoints;
    double cornerPointMinAngle;

    // Catch/drag a point by mouse
    int catchState;             // CATCH_NONE/SHOW/DRAG
    int catchPointIdx;          // Index of a point catched
    R2Point catchInitialPos;    // Initial position of catched point

public:
    DrawArea(QWidget *parent = 0);

    double getXMin() const { return xmin; }
    double getXMax() const { return xmax; }
    double getYMin() const { return ymin; }
    double getYMax() const { return ymax; }

    void setCoordinates(
        double xMin, double xMax,
        double yMin, double yMax
    );
    void initializeMap();

    void drawCoordSystem(QPainter*);
    void drawPoints(QPainter*);
    void drawBezierSpline(QPainter*);
    void drawControlPoints(QPainter*);
    void drawBezierCurve(           // Draw a Bezier curve
        QPainter* painter,
        int numControlPoints,
        const R2Point *q            // Control points
    );
    void solve();

    void clear();
    void onDraw();  // Called when a user presses the "Draw" button

    int findPoint(const R2Point& pos) const;

protected:
    void paintEvent(QPaintEvent *event);
    void mousePressEvent(QMouseEvent* event);
    void mouseReleaseEvent(QMouseEvent* event);
    void mouseMoveEvent(QMouseEvent* event);
    void resizeEvent(QResizeEvent *event);
};

#endif // DRAWAREA_H
