/*
 * LcdWidget.cpp - a widget for displaying numbers in LCD style
 *
 * Copyright (c) 2005-2014 Tobias Doerffel <tobydox/at/users.sourceforge.net>
 * Copyright (c) 2008 Paul Giblock <pgllama/at/gmail.com>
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



#include <QStyleOptionFrame>
#include <QPainter>

#include "LcdWidget.h"
#include "DeprecationHelper.h"
#include "FontHelper.h"
#include "GuiApplication.h"
#include "embed.h"
#include "UiTheme.h"


namespace lmms::gui
{

LcdWidget::LcdWidget(QWidget* parent, const QString& name, bool leadingZero) :
	LcdWidget(1, parent, name, leadingZero)
{
}




LcdWidget::LcdWidget(int numDigits, QWidget* parent, const QString& name, bool leadingZero) :
	LcdWidget(numDigits, QString("19red"), parent, name, leadingZero)
{
	// LM-daw style: no old LCD skin, render as flat themed number field.
	setStyleSheet(
		"background: transparent;"
		"border: 1px solid #14171c;"
		"color: #f0f0f0;"
	);
}




LcdWidget::LcdWidget(int numDigits, const QString& style, QWidget* parent, const QString& name, bool leadingZero) :
	QWidget( parent ),
	m_label(),
	m_textColor( 255, 255, 255 ),
	m_textShadowColor( 64, 64, 64 ),
	m_numDigits(numDigits),
	m_seamlessLeft(false),
	m_seamlessRight(false),
	m_leadingZero(leadingZero)
{
	initUi( name, style );
}

void LcdWidget::setValue(int value)
{
	QString s = m_textForValue[value];
	if (s.isEmpty())
	{
		s = QString::number(value);
		if (m_leadingZero)
		{
			s = s.rightJustified(m_numDigits, '0');
		}
	}

	if (m_display != s)
	{
		m_display = s;

		update();
	}
}

void LcdWidget::setValue(float value)
{
	if (-1 < value && value < 0)
	{
		QString s = QString::number(static_cast<int>(value));
		s.prepend('-');
		
		if (m_display != s)
		{
			m_display = s;
			update();
		}
	}
	else
	{
		setValue(static_cast<int>(value));
	}
}




QColor LcdWidget::textColor() const
{
	return m_textColor;
}

void LcdWidget::setTextColor( const QColor & c )
{
	m_textColor = c;
}




QColor LcdWidget::textShadowColor() const
{
	return m_textShadowColor;
}

void LcdWidget::setTextShadowColor( const QColor & c )
{
	m_textShadowColor = c;
}




void LcdWidget::paintEvent( QPaintEvent* )
{
	QPainter p( this );
	p.setRenderHint(QPainter::Antialiasing, false);

	const int margin = 1;
	const int marginX1 = m_seamlessLeft ? 0 : margin + m_marginWidth;
	const int marginX2 = m_seamlessRight ? 0 : margin + m_marginWidth;
	const int displayH = m_label.isEmpty() ? height() : (m_cellHeight + margin * 2);
	const QRect displayRect(0, 0, m_cellWidth * m_numDigits + marginX1 + marginX2, displayH);

	// Flat LM-daw style number field (same color family as buttons).
	QColor top(0x4a, 0x4e, 0x56);
	QColor bottom(0x24, 0x27, 0x2c);
	if (!isEnabled())
	{
		top = top.darker(130);
		bottom = bottom.darker(130);
	}
	QLinearGradient g(displayRect.topLeft(), displayRect.bottomLeft());
	g.setColorAt(0.0, top);
	g.setColorAt(1.0, bottom);
	p.fillRect(displayRect, g);
	p.setPen(QColor(0x0a, 0x0b, 0x0e));
	p.drawRect(displayRect.adjusted(0, 0, -1, -1));

	// Value
	QString s = m_display.isEmpty() ? QString("0") : m_display;
	QFont valueFont = p.font();
	valueFont.setBold(true);
	p.setFont(adjustedToPixelSize(valueFont, 11));
	p.setPen(isEnabled() ? UiTheme::text() : UiTheme::textMuted());
	const QRect valueRect = m_label.isEmpty() ? displayRect.adjusted(2, 0, -2, -1)
		: QRect(displayRect.left() + 2, displayRect.top() + 1, displayRect.width() - 4, 13);
	p.drawText(valueRect, Qt::AlignCenter, s);

	// Label (compact, inside the 24px control) - only when explicitly set.
	if( !m_label.isEmpty() )
	{
		QFont labelFont = p.font();
		labelFont.setBold(false);
		p.setFont(adjustedToPixelSize(labelFont, 8));
		p.setPen(UiTheme::textMuted());
		p.drawText(QRect(displayRect.left() + 2, displayRect.top() + 13, displayRect.width() - 4, 10),
			Qt::AlignHCenter | Qt::AlignVCenter, m_label);
	}
}




void LcdWidget::setLabel( const QString& label )
{
	m_label = label;
	updateSize();
}




void LcdWidget::setMarginWidth( int width )
{
	m_marginWidth = width;

	updateSize();
}




void LcdWidget::updateSize()
{
	const int marginX1 = m_seamlessLeft ? 0 : 1 + m_marginWidth;
	const int marginX2 = m_seamlessRight ? 0 : 1 + m_marginWidth;
	if (m_label.isEmpty())
	{
		setFixedSize(
			m_cellWidth * m_numDigits + marginX1 + marginX2,
			24
		);
	}
	else
	{
		// Compact LM-daw top-bar style.
		setFixedSize(
			qMax<int>(
				m_cellWidth * m_numDigits + marginX1 + marginX2,
				QFontMetrics(adjustedToPixelSize(font(), DEFAULT_FONT_SIZE)).horizontalAdvance(m_label) + 8
			),
			24
		);
	}

	update();
}




void LcdWidget::initUi(const QString& name , const QString& style)
{
	setEnabled( true );

	setWindowTitle( name );

	// Keep pixmap metrics for compatibility but LM-daw draws a flat themed field now.
	m_lcdPixmap = embed::getIconPixmap(QString("lcd_" + style).toUtf8().constData());
	m_cellWidth = m_lcdPixmap.size().width() / LcdWidget::charsPerPixmap;
	m_cellHeight = 24;
	m_marginWidth = 4;

	updateSize();
}

} // namespace lmms::gui
