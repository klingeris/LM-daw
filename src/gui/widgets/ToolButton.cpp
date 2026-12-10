/*
 * ToolButton.cpp - implementation of LM-daw-tool-button for common (cool) look
 *
 * Copyright (c) 2005-2006 Tobias Doerffel <tobydox/at/users.sourceforge.net>
 * 
 * This file is part of LMMS - https://lmms.io
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public
 * License along with this program (see COPYING); if not, write to the
 * Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301 USA.
 *
 */
 

#include "ToolButton.h"

#include <QPainter>
#include <QPolygonF>

#include "DiamondPaint.h"

namespace lmms::gui
{


ToolButton::ToolButton( const QPixmap & _pixmap, const QString & _tooltip,
			QObject * _receiver, const char * _slot,
			QWidget * _parent ) :
	QToolButton( _parent )
{
	initAnimation();
	setAutoFillBackground( false );

	if( _receiver != nullptr && _slot != nullptr )
	{
		connect( this, SIGNAL(clicked()), _receiver, _slot );
	}
	setToolTip(_tooltip);
	setIcon( _pixmap );
}


void ToolButton::initAnimation()
{
	m_hover.setCallback([this] { update(); });
	connect(this, &QToolButton::clicked, this, [this] { m_hover.flash(180); });
}


void ToolButton::paintEvent(QPaintEvent* event)
{
	QToolButton::paintEvent(event);

	const qreal t = m_hover.value();
	if (t <= 0.001) { return; }

	// Quad-eased diamond glow on top of the stylesheet's diamond face.
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing, true);
	const QRectF r = rect().adjusted(1.5, 1.5, -1.5, -1.5);
	p.setPen(Qt::NoPen);
	p.setBrush(QColor(0xd6, 0x3a, 0x24, static_cast<int>(74 * t)));
	p.drawPolygon(diamondPolygon(r));
	p.setPen(QColor(0xff, 0xd0, 0xaa, static_cast<int>(150 * t)));
	p.setBrush(Qt::NoBrush);
	p.drawPolygon(diamondPolygon(r.adjusted(2, 2, -2, -2)));
}


#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
void ToolButton::enterEvent(QEnterEvent* event)
#else
void ToolButton::enterEvent(QEvent* event)
#endif
{
	m_hover.setTarget(true);
	QToolButton::enterEvent(event);
}


void ToolButton::leaveEvent(QEvent* event)
{
	m_hover.setTarget(false);
	QToolButton::leaveEvent(event);
}


} // namespace lmms::gui