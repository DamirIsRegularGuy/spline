#include <QtGui>
#include "drawarea.h"
#include "mainwindow.h"
#include "cyclicmatrix.h"
#include "bcontour.h"

// #define PRINT_RESULTS

using namespace std;

static int CATCH_DISTANCE = 4;  // In pixels

double f(double x);

double f(double x) {
    return 4.*sin(2.*x)/(1. + 0.2*x*x);
}

DrawArea::DrawArea(QWidget *parent):
    QWidget(parent),
    bgColor(Qt::lightGray),
    xSize(0),
    ySize(0),
    xmin(-8.),
    xmax(8.),
    ymin(-6.),
    ymax(6.),
    xCoeff(50.),        // == 800./(xmax-xmin)
    yCoeff(50.),        // == 600./(ymax-ymin)
    numPoints(0),
    n(0),
    drawSpline(false),
    showControlPoints(false),
    closedContour(false),
    detectCornerPoints(false),
    cornerPointMinAngle(PI*2./3.),
    catchState(CATCH_NONE),
    catchPointIdx(-1),
    catchInitialPos()
{
    setAttribute(Qt::WA_StaticContents); // for optimizing painting events
    setMouseTracking(true);
    drawArea = this;
}

void DrawArea::paintEvent(QPaintEvent* /* event */) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(0, 0, width(), height(), bgColor);

    drawCoordSystem(&painter);
    drawPoints(&painter);

    if (drawSpline) {
        drawBezierSpline(&painter);
        drawControlPoints(&painter);
    }
}

void DrawArea::drawBezierSpline(QPainter* painter) {
    if (!drawSpline)
        return;
    R2Point p[4];
    QPen pen(Qt::red);
    pen.setWidth(3);
    painter->setPen(pen);

    int m = n;  // Number of segments of non-closed spline
    if (n >= 2 && closedContour)
        m = n + 1;      // Number of nodes
    for (int i = 0; i < m; ++i) {
        p[0] = q[i];
        p[1] = a[i];
        p[2] = b[i];
        if (i == n)
            p[3] = q[0];
        else
            p[3] = q[i+1];
        drawBezierCurve(painter, 4, p);
    }
}

void DrawArea::drawControlPoints(QPainter* painter) {
    if (!showControlPoints || !drawSpline)
        return;
    QPoint dx(4, 0);
    QPoint dy(0, 4);
    QPen penNode(Qt::blue, 2);
    QPen penA(Qt::magenta, 2);
    QPen penB(Qt::darkGreen, 2);
    painter->setPen(penNode);
    for (int i = 0; i < numPoints; ++i) {
        QPoint p = map(q[i]);
        painter->drawLine(p-dx, p+dx);
        painter->drawLine(p-dy, p+dy);
    }
    int numSegments = n;
    if (closedContour)
        ++numSegments;
    for (int i = 0; i < numSegments; ++i) {
        painter->setPen(penA);
        QPoint pa = map(a[i]);
        painter->drawLine(pa-dx-dy, pa+dx+dy);
        painter->drawLine(pa-dx+dy, pa+dx-dy);

        painter->setPen(penB);
        QPoint pb = map(b[i]);
        painter->drawLine(pb-dx-dy, pb+dx+dy);
        painter->drawLine(pb-dx+dy, pb+dx-dy);
    }
}

void DrawArea::resizeEvent(QResizeEvent* /* event */) {
    int w = width();
    int h = height();
    if (
        w != 0 && h != 0 && (
            xSize == 0 || ySize == 0 ||
            xSize != width() || ySize != height()
        )
    ) {
        xSize = w;
        ySize = h;
        initializeMap();
        mainWindow->showCoordRange(
            xmin, xmax, ymin, ymax
        );
    }
}

void DrawArea::initializeMap() {
    int w = width();
    if (w == 0)
        return;

    int h = height();
    if (h == 0)
        return;

    // We try to save the relative position of center
    double yCenter = (0. - ymin)/(ymax - ymin);

    double aspect = (double) h / (double) w;
    double dx = xmax - xmin;
    double dy = dx*aspect;
    ymin = 0. - dy*yCenter;
    ymax = ymin + dy;

    xCoeff = (double) w / dx;
    yCoeff = (double) h / dy;
}

QPoint DrawArea::map(const R2Point& p) const {
    return QPoint(
        floor((p.x - xmin)*xCoeff + 0.5),
        floor((ymax - p.y)*yCoeff + 0.5)
    );
}

QPointF DrawArea::mapF(const R2Point& p) const {
    return QPoint(
        (p.x - xmin)*xCoeff,
        (ymax - p.y)*yCoeff
    );
}

R2Point DrawArea::invMap(const QPointF& p) const {
    return R2Point(
        xmin + (p.x()/xCoeff),
        ymax - (p.y()/yCoeff)
    );
}

R2Point DrawArea::invMap(const QPoint& p) const {
    return R2Point(
        xmin + (p.x()/xCoeff),
        ymax - (p.y()/yCoeff)
    );
}

void DrawArea::setCoordinates(
    double xMin, double xMax,
    double yMin, double yMax
) {
    if (xMax <= xMin || yMax <= yMin)   // Incorrect parameters
        return;
    xmin = xMin; xmax = xMax;
    ymin = yMin; ymax = yMax;
    initializeMap();
    update();
}

void DrawArea::onDraw() {
    if (n > 0) {
        solve();
        drawSpline = true;
        update();   // Redraw the picture in window
    }
}

void DrawArea::drawCoordSystem(QPainter* qp) {
    int w = width();
    int h = height();
    if (w == 0 || h == 0)
        return;

    QColor lightGray(220, 220, 220);
    QColor gray(128, 128, 128);
    QColor black(0, 0, 0);

    qp->setBrush(QBrush(lightGray));
    qp->drawRect(0, 0, w, h);

    qp->setPen(gray);

    QPoint p0, p1;
    int ix = (int) xmin;
    while (ix <= (int) xmax) {
        if (ix == 0) {
            ++ix;
            continue;
        }
        p0 = map(R2Point(ix, ymin));
        p1 = map(R2Point(ix, ymax));
        qp->drawLine(p0, p1);
        ++ix;
    }

    int iy = (int) ymin;
    while (iy <= (int) ymax) {
        if (iy == 0) {
            ++iy;
            continue;
        }
        p0 = map(R2Point(xmin, iy));
        p1 = map(R2Point(xmax, iy));
        qp->drawLine(p0, p1);
        ++iy;
    }

    qp->setPen(black);
    p0 = map(R2Point(xmin, 0.));
    p1 = map(R2Point(xmax, 0.));
    qp->drawLine(p0, p1);

    p0 = map(R2Point(0., ymin));
    p1 = map(R2Point(0., ymax));
    qp->drawLine(p0, p1);
}

void DrawArea::mousePressEvent(QMouseEvent* event) {
    if (numPoints <= 0 || catchState != CATCH_SHOW)
        return;

    catchState = CATCH_DRAG;
    catchInitialPos = invMap(event->pos());
    setCursor(Qt::OpenHandCursor);
}

void DrawArea::mouseReleaseEvent(QMouseEvent* event) {
    R2Point p = invMap(event->pos());

    if (catchState != CATCH_DRAG) {
        if (n >= MAX_POINTS)
            return;

        mouseButtons[numPoints] = event->button();
        R2Point p = invMap(event->pos());
        q[numPoints] = p;
        ++numPoints;
        n = numPoints - 1;
        if (n > 0) {
            onDraw();
        }
        update();
    } else {
        if (catchPointIdx >= 0) {
            q[catchPointIdx] = p;
            onDraw();
        }
    }

    catchState = CATCH_NONE;
    catchPointIdx = (-1);
    setCursor(Qt::ArrowCursor);
}

void DrawArea::mouseMoveEvent(QMouseEvent* event) {
    R2Point p = invMap(event->pos());
    /*
    printf(
        "Mouse move: pos=(%d, %d)\n",
        event->pos().x(), event->pos().y()
    );
    */
    int pointIdx = (-1);
    if (catchState != CATCH_DRAG) {
        pointIdx = findPoint(p);
    }

    if (catchState == CATCH_NONE) {
        if (pointIdx >= 0) {
            catchState = CATCH_SHOW;
            catchPointIdx = pointIdx;
            setCursor(Qt::OpenHandCursor);
        }
    } else if (catchState == CATCH_SHOW) {
        if (pointIdx < 0) {
            catchState = CATCH_NONE;
            catchPointIdx = (-1);
            setCursor(Qt::ArrowCursor);
        }
    } else if (catchState == CATCH_DRAG) {
        assert(catchPointIdx >= 0);
        if (catchPointIdx >= 0) {
            q[catchPointIdx] = p;
            onDraw();
        }
    }
}

void DrawArea::drawPoints(QPainter* painter) {
    QPen bluePen(Qt::blue);
    bluePen.setWidth(2);

    QPen redPen(Qt::red);
    redPen.setWidth(2);

    QPen magentaPen(Qt::magenta);
    magentaPen.setWidth(2);

    QPoint dx(8, 0);
    QPoint dy(0, 8);
    for (int i = 0; i < numPoints; ++i) {
        if (mouseButtons[i] == Qt::LeftButton)
            painter->setPen(bluePen);
        else if (mouseButtons[i] == Qt::RightButton)
            painter->setPen(redPen);
        else // Qt::MiddleButton
            painter->setPen(magentaPen);

        QPoint t = map(q[i]);
        painter->drawLine(t-dx, t+dx);
        painter->drawLine(t-dy, t+dy);
    }
}

int DrawArea::findPoint(const R2Point& pos) const {
    if (numPoints <= 0)
        return (-1);

    // Define the catch distance in math. coordinates
    QPoint q0(0, 0), q1(1, 0);
    double pixelSize = invMap(q0).distance(invMap(q1));
    double nearPointDist = 1e+30;   // Infinity
    int nearPointIdx = (-1);
    for (int i = 0; i < numPoints; ++i) {
        double d = pos.distance(q[i]);
        if (d < nearPointDist) {
            nearPointDist = d;
            nearPointIdx = i;
        }
    }
    if (nearPointDist > pixelSize*CATCH_DISTANCE) {
        return (-1);
    } else {
        return nearPointIdx;
    }
}

void DrawArea::clear() {
    numPoints = 0;
    n = 0;
    drawSpline = false;
    update();
}

void DrawArea::drawBezierCurve(
    QPainter* painter,
    int numPoints,
    const R2Point *q
) {
    if (numPoints <= 1)
        return;
    double t = 0.;
    double dt = 0.05;
    R2Point p0 = q[0];
    while (t < 1.) {
        t += dt;
        R2Point p1 = bezierCurve(numPoints, q, t);
        painter->drawLine(map(p0), map(p1));
        p0 = p1;
    }
    painter->drawLine(map(p0), map(q[numPoints - 1]));
}

R2Point bezierCurve(
    int numPoints,
    const R2Point *q,       // Control points
    double t                // 0. <= t <= 1.
) {
    assert(numPoints > 0);
    if (numPoints <= 0.)
        return R2Point(0., 0.);
    if (numPoints == 1)
        return q[0];
    if (numPoints == 2)
        return q[0] * (1. - t) + q[1] * t;

    R2Point p0 = bezierCurve(numPoints-1, q, t);
    R2Point p1 = bezierCurve(numPoints-1, q+1, t);
    return p0 * (1. - t) + p1 * t;
}

void DrawArea::solve() {
    if (n <= 0)
        return;

    R2Contour nodes(n + 1);
    for (int i = 0; i <= n; ++i) {
        nodes[i] = q[i];
    }
    BezierContour bezierContour;

    int m = n;  // Number of spline segments
    if (!closedContour || n < 2) {
        bezierContour.computeSplineSegment(nodes);
    } else {
        // Closed contour
        ++m;
        if (!detectCornerPoints) {
            bezierContour.computeClosedSpline(nodes);
        } else {
            std::vector<int> cornerPointsIndices;
            BezierContour::defineCornerPoints(
                nodes, cornerPointsIndices, cornerPointMinAngle
            );
            bezierContour.computeSpline(nodes, cornerPointsIndices);
        }
    }
    for (int i = 0; i < m; ++i) {
        q[i] = bezierContour[i].p[0];
        a[i] = bezierContour[i].p[1];
        b[i] = bezierContour[i].p[2];
    }
    if (!closedContour || n < 2) {
        q[n] = bezierContour[n-1].p[3];
    }
}
