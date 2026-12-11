/*
 * LedCheckBox.cpp - class LedCheckBox, an improved QCheckBox
 *
 * Copyright (c) 2005-2014 Tobias Doerffel <tobydox/at/users.sourceforge.net>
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

#include "LedCheckBox.h"

#include <QFontMetrics>
#include <QPainter>
#include <array>

#include "DeprecationHelper.h"
#include "DiamondPaint.h"
#include "embed.h"
#include "FontHelper.h"
#include "UiAnim.h"

namespace lmms::gui
{


static const auto names = std::array<QString, 3>
{
	"led_yellow", "led_red", "led_green"
} ;




LedCheckBox::LedCheckBox( const QString & _text, QWidget * _parent,
				const QString & _name, LedColor _color, bool legacyMode ) :
	AutomatableButton( _parent, _name ),
	m_text( _text ),
	m_legacyMode(legacyMode)
{
	m_hover.setCallback([this] { update(); });
	connect(this, &QAbstractButton::clicked, this, [this] { m_hover.flash(160); });
	setLedColor(_color);
}




LedCheckBox::LedCheckBox( QWidget * _parent,
				const QString & _name, LedColor _color, bool legacyMode ) :
	LedCheckBox( QString(), _parent, _name, _color, legacyMode )
{
}

void LedCheckBox::setText( const QString &s )
{
	m_text = s;
	onTextUpdated();
}




void LedCheckBox::paintEvent( QPaintEvent * pe )
{
	if (!m_legacyMode)
	{
		paintNonLegacy(pe);
	}
	else
	{
		paintLegacy(pe);
	}
}




void LedCheckBox::setLedColor(LedColor color)
{
	setCheckable( true );

	m_colorIndex = static_cast<int>(color);
	m_ledOnPixmap = embed::getIconPixmap(names[static_cast<std::size_t>(color)].toUtf8().constData());
	m_ledOffPixmap = embed::getIconPixmap("led_off");

	if (m_legacyMode){ setFont(adjustedToPixelSize(font(), DEFAULT_FONT_SIZE)); }

	setText( m_text );
}




void LedCheckBox::onTextUpdated()
{
	QFontMetrics const fm = fontMetrics();

	int const width = m_ledOffPixmap.width() + 5 + fm.horizontalAdvance(text());
	int const height = m_legacyMode ? m_ledOffPixmap.height() : qMax(m_ledOffPixmap.height(), fm.height());

	setFixedSize(width, height);
}

//! Diamond drawn in code instead of the old round PNG LEDs. The size matches
//! the old sprites so no layout moves.
static void paintLedDiamond(QPainter& p, const QRectF& rect, bool on, int colorIndex)
{
	// Order matches the LedColor enum: Yellow, Green, Red
	static const std::array<std::array<QColor, 2>, 3> onColors{{
		{ QColor(255, 226, 110), QColor(200, 140, 0) },
		{ QColor(160, 245, 120), QColor(30, 150, 45) },
		{ QColor(255, 125, 110), QColor(165, 20, 25) }
	}};
	static const std::array<QColor, 2> offColors{ QColor(84, 84, 90), QColor(34, 34, 38) };
	const auto& c = on ? onColors[colorIndex] : offColors;
	paintDiamond(p, rect, c[0], c[1], QColor(12, 12, 14, 220));
}

static void paintHoverGlow(QPainter& p, const QRectF& rect, qreal t)
{
	if (t <= 0.001) { return; }
	p.save();
	p.setPen(QColor(0xff, 0xa0, 0x6a, static_cast<int>(170 * t)));
	p.setBrush(Qt::NoBrush);
	p.drawPolygon(diamondPolygon(rect.adjusted(-1, -1, 1, 1)));
	p.restore();
}

void LedCheckBox::paintLegacy(QPaintEvent * pe)
{
	QPainter p( this );
	p.setFont(adjustedToPixelSize(font(), DEFAULT_FONT_SIZE));

	const QRectF ledRect(1, 0, m_ledOffPixmap.height(), m_ledOffPixmap.height());
	paintLedDiamond(p, ledRect, model()->value(), m_colorIndex);
	paintHoverGlow(p, ledRect, m_hover.value());

	p.setPen( QColor( 64, 64, 64 ) );
	p.drawText(m_ledOffPixmap.width() + 4, 11, text());
	p.setPen( QColor( 255, 255, 255 ) );
	p.drawText(m_ledOffPixmap.width() + 3, 10, text());
}

void LedCheckBox::paintNonLegacy(QPaintEvent * pe)
{
	QPainter p(this);

	const int ledSize = m_ledOffPixmap.height();
	const QRectF ledRect(1, rect().height() / 2.0 - ledSize / 2.0, ledSize, ledSize);
	paintLedDiamond(p, ledRect, model()->value(), m_colorIndex);
	paintHoverGlow(p, ledRect, m_hover.value());

	QRect r = rect();
	r -= QMargins(m_ledOffPixmap.width() + 5, 0, 0, 0);
	p.drawText(r, text());
}


#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
void LedCheckBox::enterEvent(QEnterEvent* event)
#else
void LedCheckBox::enterEvent(QEvent* event)
#endif
{
	m_hover.setTarget(true);
	AutomatableButton::enterEvent(event);
}


void LedCheckBox::leaveEvent(QEvent* event)
{
	m_hover.setTarget(false);
	AutomatableButton::leaveEvent(event);
}


} // namespace lmms::gui
