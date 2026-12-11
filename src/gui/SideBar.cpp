/*
 * SideBar.cpp - side-bar in LM-daw's MainWindow
 *
 * Copyright (c) 2004-2014 Tobias Doerffel <tobydox/at/users.sourceforge.net>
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

#include <QStyleOptionToolButton>
#include <QStylePainter>
#include <QPainter>
#include <QToolButton>

#include "DiamondPaint.h"
#include "UiAnim.h"

#include "SideBar.h"
#include "SideBarWidget.h"

namespace lmms::gui
{


// internal helper class allowing to create QToolButtons with
// vertical orientation
class SideBarButton : public QToolButton
{
public:
	SideBarButton( Qt::Orientation _orientation, QWidget * _parent ) :
		QToolButton( _parent ),
		m_orientation( _orientation )
	{
		m_hover.setCallback([this] { update(); });
	}

	~SideBarButton() override = default;

	Qt::Orientation orientation() const
	{
		return m_orientation;
	}

	QSize sizeHint() const override
	{
		QSize s = QToolButton::sizeHint();
		s.setWidth( s.width() + 8 );
		if( orientation() == Qt::Horizontal )
		{
			return s;
		}
		return QSize( s.height(), s.width() );
	}


protected:
	void paintEvent( QPaintEvent * ) override
	{
		QStylePainter p( this );
		QStyleOptionToolButton opt;
		initStyleOption( &opt );
		if( orientation() == Qt::Vertical )
		{
			const QSize s = sizeHint();
			p.rotate( 270 );
			p.translate( -s.height(), 0 );
			opt.rect = QRect( 0, 0, s.height(), s.width() );
		}
		p.drawComplexControl( QStyle::CC_ToolButton, opt );

		const qreal t = m_hover.value();
		if (t > 0.001)
		{
			p.setRenderHint(QPainter::Antialiasing, true);
			p.setPen(Qt::NoPen);
			p.setBrush(QColor(0xd6, 0x3a, 0x24, static_cast<int>(70 * t)));
			p.drawPolygon(diamondPolygon(QRectF(rect())));
		}
	}

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
	void enterEvent(QEnterEvent* event) override
#else
	void enterEvent(QEvent* event) override
#endif
	{
		m_hover.setTarget(true);
		QToolButton::enterEvent(event);
	}

	void leaveEvent(QEvent* event) override
	{
		m_hover.setTarget(false);
		QToolButton::leaveEvent(event);
	}


private:
	Qt::Orientation m_orientation;
	UiHoverAnimation m_hover{this};

} ;


SideBar::SideBar( Qt::Orientation _orientation, QWidget * _parent ) :
	QToolBar( _parent ),
	m_btnGroup( this )
{
	setOrientation( _orientation );
	setIconSize( QSize( 16, 16 ) );

	m_btnGroup.setExclusive( false );
	connect( &m_btnGroup, SIGNAL(buttonClicked(QAbstractButton*)),
				this, SLOT(toggleButton(QAbstractButton*)));
}




void SideBar::appendTab( SideBarWidget *widget )
{
	auto button = new SideBarButton(orientation(), this);
	button->setText( " " + widget->title() );
	button->setIcon( widget->icon() );
	button->setLayoutDirection( Qt::RightToLeft );
	button->setCheckable( true );
	m_widgets[button] = widget;
	m_btnGroup.addButton( button );
	addWidget( button );

	widget->hide();
	widget->setMinimumWidth( 200 );

	button->setToolTip(widget->title());

	connect(widget, &SideBarWidget::closeButtonClicked,
		[=]() { button->click(); });
}




void SideBar::toggleButton( QAbstractButton * button )
{
	QToolButton *toolButton = nullptr;
	QWidget *activeWidget = nullptr;

	for( auto it = m_widgets.begin(); it != m_widgets.end(); ++it )
	{
		QToolButton *curBtn = it.key();
		QWidget *curWidget = it.value();

		if( curBtn == button )
		{
			toolButton = curBtn;
			activeWidget = curWidget;
		}
		else
		{
			curBtn->setChecked( false );
			curBtn->setToolButtonStyle( Qt::ToolButtonIconOnly );
		}

		if( curWidget )
		{
			curWidget->hide();
		}
	}

	if( toolButton && activeWidget )
	{
		activeWidget->setVisible( button->isChecked() );
		toolButton->setToolButtonStyle( button->isChecked() ?
				Qt::ToolButtonTextBesideIcon : Qt::ToolButtonIconOnly );
	}
}


} // namespace lmms::gui
