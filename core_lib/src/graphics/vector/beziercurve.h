/*

Pencil2D - Traditional Animation Software
Copyright (C) 2005-2007 Patrick Corrieri & Pascal Naidon

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; version 2 of the License.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

*/
#ifndef BEZIERCURVE_H
#define BEZIERCURVE_H

#include <atomic>

#include <QPainter>

class Object;
class Status;
class QXmlStreamWriter;
class QDomElement;

struct Intersection
{
    QPointF point;
    qreal t1 = 0.0;
    qreal t2 = 0.0;
};

// Returns a globally unique, monotonically increasing tick used to version
// vector geometry and selection state. Every mutation of a BezierCurve or
// BezierArea obtains a fresh tick, which allows render caches to detect
// exactly which elements changed between two paints without comparing the
// actual geometry.
inline quint64 nextVectorModTick()
{
    static std::atomic<quint64> sCounter{ 1 };
    return sCounter.fetch_add(1, std::memory_order_relaxed);
}

class BezierCurve
{
public:
    explicit BezierCurve();
    explicit BezierCurve(const QList<QPointF>& pointList, bool smooth=true);
    explicit BezierCurve(const QList<QPointF>& pointList, const QList<qreal>& pressureList, double tol, bool smooth=true);

    Status createDomElement(QXmlStreamWriter &xmlStream);
    void loadDomElement(const QDomElement& element);

    qreal getWidth() const { return width; }
    qreal getFeather() const { return feather; }
    bool getVariableWidth() const { return variableWidth; }
    int getColorNumber() const { return colorNumber; }
    void decreaseColorNumber() { colorNumber--; touchGeometry(); }
    int getVertexSize() const { return vertex.size(); }
    QPointF getOrigin() const {	return origin; }
    QPointF getVertex(int i) const { if (i==-1) { return origin; } else { return vertex.at(i);} }
    QPointF getC1(int i) const { return c1.at(i); }
    QPointF getC2(int i) const { return c2.at(i); }
    qreal getPressure(int i) const { return pressure.at(i); }
    bool isSelected(int vertex) const { return selected.at(vertex+1); }
    bool isSelected() const { bool result=true; for(int i=0; i<selected.size(); i++) result = result && selected[i]; return result; }
    bool isPartlySelected() const { bool result=false; for(int i=0; i<selected.size(); i++) result = result || selected[i]; return result; }
    bool isInvisible() const { return invisible; }
    bool intersects(QPointF point, qreal distance) const;
    bool intersects(QRectF rectangle) const;
    bool isFilled() const { return mFilled; }

    // Versioning of the curve content. The geometry tick changes whenever the
    // points, width, color or visibility of the curve change; the selection
    // tick changes whenever the selection state of the curve changes.
    quint64 geometryTick() const { return mGeometryTick; }
    quint64 selectionTick() const { return mSelectionTick; }

    void setOrigin(const QPointF& point);
    void setOrigin(const QPointF& point, const qreal& pressureValue, const bool& trueOrFalse);
    void setC1(int i, const QPointF& point);
    void setC2(int i, const QPointF& point);
    void setVertex(int i, const QPointF& point);
    void setLastVertex(const QPointF& point);
    void setWidth(qreal desiredWidth);
    void setFeather(qreal desiredFeather);
    void setVariableWidth(bool YesOrNo);
    void setInvisibility(bool YesOrNo);
    void setColorNumber(int colorNumber) { this->colorNumber = colorNumber; touchGeometry(); }
    void setSelected(bool YesOrNo) { for(int i=0; i<selected.size(); i++) { selected[i] = YesOrNo; } touchSelection(); }
    void setSelected(int i, bool YesOrNo);
    void setFilled(bool yesOrNo);

    BezierCurve transformed(QTransform transformation) const;
    void transform(QTransform transformation);

    void appendCubic(const QPointF& c1Point, const QPointF& c2Point, const QPointF& vertexPoint, qreal pressureValue);
    void addPoint(int position, const QPointF point);
    void addPoint(int position, const qreal fraction);
    QPointF getPointOnCubic(int i, qreal t);
    void removeVertex(int i);
    QPainterPath getStraightPath() const;
    QPainterPath getSimplePath() const;
    QPainterPath getStrokedPath() const;
    QPainterPath getStrokedPath(qreal width) const;
    QPainterPath getStrokedPath(qreal width, bool pressure) const;
    QRectF getBoundingRect() const;

    void drawPath(QPainter& painter, const Object& object, QTransform transformation, bool simplified, bool showThinLines ) const;
    void createCurve(const QList<QPointF>& pointList, const QList<qreal>& pressureList , bool smooth);
    void smoothCurve();

    static void simplify(double tol, const QList<QPointF>& inputList, int j, int k, QList<bool>& markList);

    // general useful functions -> to be placed elsewhere?
    static qreal eLength(const QPointF point); // returns the Euclidean length of a point (seen as a vector)
    static qreal mLength(const QPointF point); // returns the Manhattan length of a point (seen as a vector)
    static void normalise(QPointF& point); // normalises a point (seen as a vector);
    static qreal findDistance(BezierCurve curve, int i, QPointF P, QPointF& nearestPoint, qreal& t); //finds the distance between a cubic section and a point
    static bool findIntersection(BezierCurve curve1, int i1, BezierCurve curve2, int i2, QList<Intersection>& intersections); //finds the intersection between two cubic sections

private:
    void touchGeometry() { mGeometryTick = nextVectorModTick(); }
    void touchSelection() { mSelectionTick = nextVectorModTick(); }

    QPointF origin;
    QList<QPointF> c1;
    QList<QPointF> c2;
    QList<QPointF> vertex;
    QList<float> pressure; // this list has one more element than the other list (the first element is for the origin)
    int colorNumber = 0;
    float width = 0.f;
    float feather = 0.f;
    bool variableWidth = 0.f;
    bool invisible = false;
    bool mFilled = false;
    QList<bool> selected; // this list has one more element than the other list (the first element is for the origin)

    // Content versioning, see geometryTick()/selectionTick()
    quint64 mGeometryTick = nextVectorModTick();
    quint64 mSelectionTick = 0;

    // Lazily built caches, invalidated through mGeometryTick
    mutable quint64 mSimplePathTick = 0;
    mutable QPainterPath mSimplePathCache;
    mutable quint64 mBoundingRectTick = 0;
    mutable QRectF mBoundingRectCache;
};

#endif
