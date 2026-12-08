/*
 * DiamondPaint.h - shared drawing helpers for LM-daw's diamond / gradient look
 *
 * This file is part of LM-daw
 *
 * LM-daw is free software; you can redistribute it and/or modify it under the
 * terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later
 * version.
 */

#ifndef LMMS_GUI_DIAMOND_PAINT_H
#define LMMS_GUI_DIAMOND_PAINT_H

#include <QColor>
#include <QLinearGradient>
#include <QPainter>
#include <QPen>
#include <QPointF>
#include <QPolygonF>
#include <QRectF>
#include <QSize>

namespace lmms::gui
{

//! @brief The four corners of a diamond (a square turned 45 degrees) that
//! touches the middle of every side of @p rect.
inline QPolygonF diamondPolygon(const QRectF& rect)
{
	const QPointF c = rect.center();
	QPolygonF polygon;
	polygon << QPointF(c.x(), rect.top())
		<< QPointF(rect.right(), c.y())
		<< QPointF(c.x(), rect.bottom())
		<< QPointF(rect.left(), c.y());
	return polygon;
}

//! @brief A plain vertical gradient from @p top to @p bottom over @p rect.
//! Swap the two colors for a bottom-to-top gradient.
inline QLinearGradient verticalGradient(const QRectF& rect, const QColor& top, const QColor& bottom)
{
	QLinearGradient gradient(rect.topLeft(), rect.bottomLeft());
	gradient.setColorAt(0.0, top);
	gradient.setColorAt(1.0, bottom);
	return gradient;
}

//! @brief Fill a diamond with a top-to-bottom gradient and a thin edge line.
//! The shape is inset by half the edge width so the outline is not clipped.
inline void paintDiamond(QPainter& p, const QRectF& rect,
	const QColor& top, const QColor& bottom, const QColor& edge, qreal edgeWidth = 1.0)
{
	p.save();
	p.setRenderHint(QPainter::Antialiasing, true);
	const QRectF inner = rect.adjusted(edgeWidth / 2, edgeWidth / 2, -edgeWidth / 2, -edgeWidth / 2);
	p.setBrush(verticalGradient(inner, top, bottom));
	p.setPen(edgeWidth > 0.0 ? QPen(edge, edgeWidth, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin) : QPen(Qt::NoPen));
	p.drawPolygon(diamondPolygon(inner));
	p.restore();
}

//! @brief A simple top-to-bottom gradient fill (no rounding). Colors come from the caller/palette.
inline void paintVerticalGradientRect(QPainter& p, const QRectF& rect, const QColor& top, const QColor& bottom)
{
	p.save();
	p.fillRect(rect, verticalGradient(rect, top, bottom));
	p.restore();
}

//! @brief A prominent diamond checkerboard pattern. `cell` is the diamond tile size in pixels.
inline void paintDiamondCheckerboard(QPainter& p, const QRectF& rect,
	const QColor& colorA, const QColor& colorB, int cell = 14)
{
	if (cell < 4) { cell = 4; }
	p.save();
	p.setRenderHint(QPainter::Antialiasing, false);
	p.setPen(Qt::NoPen);
	// tile grid; alternate colors to form a checkerboard of diamonds
	const int startX = static_cast<int>(rect.left()) - (static_cast<int>(rect.left()) % cell) - cell;
	const int startY = static_cast<int>(rect.top()) - (static_cast<int>(rect.top()) % cell) - cell;
	for (int y = startY; y < rect.bottom() + cell; y += cell)
	{
		for (int x = startX; x < rect.right() + cell; x += cell)
		{
			const bool alt = ((x / cell) + (y / cell)) & 1;
			p.setBrush(alt ? colorB : colorA);
			const QRectF r(x, y, cell, cell);
			const QPointF c = r.center();
			QPolygonF poly;
			poly << QPointF(c.x(), r.top()) << QPointF(r.right(), c.y())
				 << QPointF(c.x(), r.bottom()) << QPointF(r.left(), c.y());
			p.drawPolygon(poly);
		}
	}
	p.restore();
}

} // namespace lmms::gui

#endif // LMMS_GUI_DIAMOND_PAINT_H
