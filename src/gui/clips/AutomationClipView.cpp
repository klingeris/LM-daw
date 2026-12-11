/*
 * AutomationClipView.cpp - implementation of view for AutomationClip
 *
 * Copyright (c) 2008-2010 Tobias Doerffel <tobydox/at/users.sourceforge.net>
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
#include "AutomationClipView.h"

#include "DiamondPaint.h"

#include <algorithm>
#include <cmath>

#include <QAction>
#include <QApplication>
#include <QContextMenuEvent>
#include <QMouseEvent>
#include <QMutexLocker>
#include <QPainter>
#include <QPainterPath>  // IWYU pragma: keep
#include <QMenu>

#include "AutomationClip.h"
#include "AutomationEditor.h"
#include "AutomationNode.h"
#include "AutomatableModel.h"
#include "DeprecationHelper.h"
#include "embed.h"
#include "GuiApplication.h"
#include "ProjectJournal.h"
#include "RenameDialog.h"
#include "Song.h"
#include "SongEditor.h"
#include "StringPairDrag.h"
#include "TextFloat.h"
#include "TimePos.h"
#include "Track.h"
#include "TrackContainerView.h"
#include "TrackView.h"

#include "Engine.h"


namespace lmms::gui
{

AutomationClipView::AutomationClipView( AutomationClip * _clip,
						TrackView * _parent ) :
	ClipView( _clip, _parent ),
	m_clip( _clip ),
	m_paintPixmap()
{
	connect( m_clip, SIGNAL(dataChanged()),
			this, SLOT(update()));
	connect( getGUI()->automationEditor(), SIGNAL(currentClipChanged()),
			this, SLOT(update()));

	// Only show a tooltip for names the user explicitly set. The automatic
	// name is derived from the first connected control (e.g. "Tempo") and
	// would cover the clip while editing it.
	setToolTip(m_clip->Clip::name());
	setStyle( QApplication::style() );
	update();
}




void AutomationClipView::openInAutomationEditor()
{
	if(getGUI() != nullptr)
		getGUI()->automationEditor()->open(m_clip);
}


void AutomationClipView::update()
{
	setToolTip(m_clip->Clip::name());

	ClipView::update();
}



void AutomationClipView::resetName()
{
	m_clip->setName( QString() );
}




void AutomationClipView::changeName()
{
	// Start with the user-set name rather than the automatic name derived
	// from the connected controls, so accepting the dialog doesn't turn the
	// automatic name into a permanent label.
	QString s = m_clip->Clip::name();
	RenameDialog rename_dlg( s );
	rename_dlg.exec();
	m_clip->setName( s );
	update();
}




void AutomationClipView::disconnectObject( QAction * _a )
{
	JournallingObject * j = Engine::projectJournal()->
				journallingObject( _a->data().toInt() );
	if( j && dynamic_cast<AutomatableModel *>( j ) )
	{
		float oldMin = m_clip->getMin();
		float oldMax = m_clip->getMax();

		m_clip->m_objects.erase( std::find( m_clip->m_objects.begin(),
					m_clip->m_objects.end(),
				dynamic_cast<AutomatableModel *>( j ) ) );
		update();

		//If automation editor is opened, update its display after disconnection
		if( getGUI()->automationEditor() )
		{
			getGUI()->automationEditor()->m_editor->updateAfterClipChange();
		}

		//if there is no more connection connected to the AutomationClip
		if( m_clip->m_objects.size() == 0 )
		{
			//scale the points to fit the new min. and max. value
			this->scaleTimemapToFit( oldMin, oldMax );
		}
	}
}


void AutomationClipView::toggleRecording()
{
	m_clip->setRecording( ! m_clip->isRecording() );
	update();
}




void AutomationClipView::flipY()
{
	m_clip->flipY( m_clip->getMin(), m_clip->getMax() );
	update();
}




void AutomationClipView::flipX()
{
	m_clip->flipX(std::max(0, -m_clip->startTimeOffset()), std::max(0, m_clip->length() - m_clip->startTimeOffset()));
	update();
}




void AutomationClipView::constructContextMenu( QMenu * _cm )
{
	auto a = new QAction(embed::getIconPixmap("automation"), tr("Open in Automation editor"), _cm);
	_cm->insertAction( _cm->actions()[0], a );
	connect(a, SIGNAL(triggered()), this, SLOT(openInAutomationEditor()));
	_cm->insertSeparator( _cm->actions()[1] );

	_cm->addSeparator();

	_cm->addAction( embed::getIconPixmap( "edit_erase" ),
			tr( "Clear" ), m_clip, SLOT(clear()));
	_cm->addSeparator();

	_cm->addAction( embed::getIconPixmap( "reload" ), tr( "Reset name" ),
						this, SLOT(resetName()));
	_cm->addAction( embed::getIconPixmap( "edit_rename" ),
						tr( "Change name" ),
						this, SLOT(changeName()));
	_cm->addAction( embed::getIconPixmap( "record" ),
						tr( "Set/clear record" ),
						this, SLOT(toggleRecording()));
	_cm->addAction( embed::getIconPixmap( "flip_y" ),
						tr( "Flip Vertically (Visible)" ),
						this, SLOT(flipY()));
	_cm->addAction( embed::getIconPixmap( "flip_x" ),
						tr( "Flip Horizontally (Visible)" ),
						this, SLOT(flipX()));
	
	if (!m_clip->m_objects.empty())
	{
		_cm->addSeparator();
		auto m = new QMenu(tr("%1 Connections").arg(m_clip->m_objects.size()), _cm);
		for (const auto& object : m_clip->m_objects)
		{
			if (object)
			{
				a = new QAction(tr("Disconnect \"%1\"").arg(object->fullDisplayName()), m);
				a->setData(object->id());
				m->addAction( a );
			}
		}
		connect( m, SIGNAL(triggered(QAction*)),
				this, SLOT(disconnectObject(QAction*)));
		_cm->addMenu( m );
	}
}




void AutomationClipView::mouseDoubleClickEvent( QMouseEvent * me )
{
	if (m_trackView->trackContainerView()->knifeMode()) { return; }

	if(me->button() != Qt::LeftButton)
	{
		me->ignore();
		return;
	}
	openInAutomationEditor();
}




void AutomationClipView::mousePressEvent( QMouseEvent * me )
{
	const QPoint pos = position( me );
	m_baseInteraction = false;

	// Right-clicking a node should open the node menu, not the clip shortcuts
	if( me->button() == Qt::RightButton && nodeAt( pos ).found )
	{
		me->accept();
		return;
	}

	// In knife mode let the base class split the clip as usual
	// Shift+click is left to the base class so the clip can still be selected
	// and moved from anywhere on its body
	if( me->button() == Qt::LeftButton &&
		!( me->modifiers() & Qt::ShiftModifier ) &&
		!m_trackView->trackContainerView()->knifeMode() )
	{
		const NodeHit hit = nodeAt( pos );

		// Empty space in the "clip interaction" strip still moves/resizes
		// the clip, while the rest of the clip is used for automation editing
		if( !hit.found && isClipInteractionArea( pos ) )
		{
			m_baseInteraction = true;
			ClipView::mousePressEvent( me );
			return;
		}

		int tick = hit.found
			? hit.tick
			: snappedTick( std::max( 0, static_cast<int>( std::lround( tickFromX( pos.x() ) ) ) ),
				me->modifiers() );
		tick = std::max( 0, tick );

		m_clip->addJournalCheckPoint();
		m_draggingNode = true;
		m_draggedTick = m_clip->setDragValue( TimePos( tick ), valueFromY( pos.y() ),
			false, me->modifiers() & Qt::ControlModifier );
		m_hoverTick = m_draggedTick;

		Engine::getSong()->setModified();
		setCursor( Qt::SizeAllCursor );
		update();
		me->accept();
		return;
	}

	m_baseInteraction = true;
	ClipView::mousePressEvent( me );
}




void AutomationClipView::mouseMoveEvent( QMouseEvent * me )
{
	const QPoint pos = position( me );

	if( m_draggingNode )
	{
		int tick = std::max( 0, static_cast<int>( std::lround( tickFromX( pos.x() ) ) ) );
		tick = std::max( 0, snappedTick( tick, me->modifiers() ) );

		m_draggedTick = m_clip->setDragValue( TimePos( tick ), valueFromY( pos.y() ),
			false, me->modifiers() & Qt::ControlModifier );
		m_hoverTick = m_draggedTick;

		Engine::getSong()->setModified();
		setCursor( Qt::SizeAllCursor );
		update();
		return;
	}

	if( m_baseInteraction )
	{
		ClipView::mouseMoveEvent( me );
		return;
	}

	m_hovered = true;
	const NodeHit hit = nodeAt( pos );
	const int newHover = hit.found ? hit.tick : -1;
	if( newHover != m_hoverTick )
	{
		m_hoverTick = newHover;
		update();
	}

	if( hit.found )
	{
		setCursor( Qt::SizeAllCursor );
	}
	else if( isClipInteractionArea( pos ) )
	{
		const int grip = std::clamp( width() / 10, 1, 8 );
		if( pos.x() <= grip || pos.x() >= width() - grip )
		{
			setCursor( Qt::SizeHorCursor );
		}
		else
		{
			setCursor( Qt::SizeAllCursor );
		}
	}
	else
	{
		setCursor( Qt::CrossCursor );
	}
}




void AutomationClipView::mouseReleaseEvent( QMouseEvent * me )
{
	if( m_draggingNode && me->button() == Qt::LeftButton )
	{
		m_clip->applyDragValue();
		m_draggingNode = false;
		m_draggedTick = -1;

		Engine::getSong()->setModified();
		update();
		return;
	}

	if( m_baseInteraction )
	{
		ClipView::mouseReleaseEvent( me );
		m_baseInteraction = false;
		return;
	}

	ClipView::mouseReleaseEvent( me );
}




#if (QT_VERSION >= QT_VERSION_CHECK(6, 0, 0))
void AutomationClipView::enterEvent( QEnterEvent * event )
#else
void AutomationClipView::enterEvent( QEvent * event )
#endif
{
	m_hovered = true;
	update();
	QWidget::enterEvent( event );
}




void AutomationClipView::leaveEvent( QEvent * event )
{
	m_hovered = false;
	m_hoverTick = -1;
	if( !m_draggingNode )
	{
		setCursor( Qt::PointingHandCursor );
	}
	update();
	QWidget::leaveEvent( event );
}




void AutomationClipView::contextMenuEvent( QContextMenuEvent * cme )
{
	const NodeHit hit = nodeAt( cme->pos() );
	if( hit.found )
	{
		showNodeContextMenu( hit.tick, cme->globalPos() );
		cme->accept();
		return;
	}

	ClipView::contextMenuEvent( cme );
}




void AutomationClipView::showNodeContextMenu( int tick, const QPoint& globalPos )
{
	QMenu menu( this );

	menu.addAction( embed::getIconPixmap( "edit_erase" ),
		tr( "Delete Point" ), [this, tick]() { deleteNode( tick ); } );

	QMenu* easeMenu = menu.addMenu( tr( "Ease" ) );
	auto addEase = [this, easeMenu, tick]( const QString& label, EaseType type )
	{
		easeMenu->addAction( label, [this, tick, type]()
		{
			applyEase( tick, m_easeOutSide, type );
		} );
	};

	addEase( tr( "Linear" ), EaseType::Linear );
	addEase( tr( "Ease In" ), EaseType::EaseIn );
	addEase( tr( "Ease Out" ), EaseType::EaseOut );
	addEase( tr( "Ease In Out" ), EaseType::EaseInOut );
	easeMenu->addSeparator();
	addEase( tr( "Auto (reset)" ), EaseType::Auto );

	menu.addSeparator();

	QAction* sideAction = menu.addAction( tr( "Ease applies to Out side" ) );
	sideAction->setCheckable( true );
	sideAction->setChecked( m_easeOutSide );
	sideAction->setToolTip( tr( "Checked: edit the curve after the point.\n"
		"Unchecked: edit the curve before the point." ) );
	connect( sideAction, &QAction::toggled, this, [this]( bool checked )
	{
		m_easeOutSide = checked;
	} );

	menu.exec( globalPos );
}




void AutomationClipView::deleteNode( int tick )
{
	if( !m_clip->getTimeMap().contains( tick ) ) { return; }

	m_clip->addJournalCheckPoint();
	m_clip->removeNode( TimePos( tick ) );
	Engine::getSong()->setModified();

	m_hoverTick = -1;
	m_draggedTick = -1;
	update();
}




void AutomationClipView::applyEase( int tick, bool outSide, EaseType type )
{
	// The audio thread reads the nodes under this mutex while the song plays
	QMutexLocker clipLocker( &m_clip->clipMutex() );

	AutomationClip::timeMap& tm = m_clip->getTimeMap();
	auto it = tm.find( tick );
	if( it == tm.end() ) { return; }

	// Pick the segment on the requested side of the point
	auto a = it;
	auto b = std::next( it );
	if( !outSide )
	{
		if( it == tm.begin() ) { return; }
		a = std::prev( it );
		b = it;
	}
	if( b == tm.end() ) { return; }

	const int tickSpan = POS( b ) - POS( a );
	if( tickSpan <= 0 ) { return; }

	const float slope = ( INVAL( b ) - OUTVAL( a ) ) / static_cast<float>( tickSpan );

	m_clip->addJournalCheckPoint();

	switch( type )
	{
		case EaseType::Linear:
			a.value().setOutTangent( slope );
			b.value().setInTangent( slope );
			break;
		case EaseType::EaseIn:
			// Slow start, fast end
			a.value().setOutTangent( 0.0f );
			b.value().setInTangent( 2.0f * slope );
			break;
		case EaseType::EaseOut:
			// Fast start, slow end
			a.value().setOutTangent( 2.0f * slope );
			b.value().setInTangent( 0.0f );
			break;
		case EaseType::EaseInOut:
			// Slow at both ends
			a.value().setOutTangent( 0.0f );
			b.value().setInTangent( 0.0f );
			break;
		case EaseType::Auto:
			a.value().setLockedTangents( false );
			b.value().setLockedTangents( false );
			m_clip->generateTangents( a, 2 );
			break;
	}

	if( type != EaseType::Auto )
	{
		// Keep the manual tangents from being recalculated
		a.value().setLockedTangents( true );
		b.value().setLockedTangents( true );

		// Easing is shaped through cubic hermite tangents, so switch to that
		// interpolation. This also emits dataChanged() for the automation editor.
		m_clip->setProgressionType( AutomationClip::ProgressionType::CubicHermite );
	}
	else
	{
		// Re-emit even when the progression type did not change
		m_clip->setProgressionType( m_clip->progressionType() );
	}

	Engine::getSong()->setModified();
	update();
}




float AutomationClipView::displayPixelsPerBar() const
{
	if( m_trackView->trackContainerView()->fixedClips() )
	{
		const int bars = std::max( 1, m_clip->length().getBar() );
		return ( parentWidget()->width() - 2 * BORDER_WIDTH ) / static_cast<float>( bars );
	}
	return pixelsPerBar();
}




bool AutomationClipView::isClipInteractionArea( const QPoint& pos ) const
{
	const int grip = std::clamp( width() / 10, 1, 8 );
	const int topStrip = 10;

	return pos.y() < topStrip ||
		pos.x() <= grip ||
		pos.x() >= width() - grip;
}




AutomationClipView::NodeHit AutomationClipView::nodeAt( const QPoint& pos ) const
{
	NodeHit result;

	const auto& tm = m_clip->getTimeMap();
	if( tm.isEmpty() || !m_clip->firstObject() ) { return result; }

	constexpr int tolX = 6;
	constexpr int tolY = 7;

	for( auto it = tm.begin(); it != tm.end(); ++it )
	{
		const int x = static_cast<int>( std::lround( xFromTick( POS( it ) ) ) );
		if( std::abs( pos.x() - x ) > tolX ) { continue; }

		bool matches = std::abs( pos.y() -
			static_cast<int>( std::lround( yFromValue( INVAL( it ) ) ) ) ) <= tolY;

		if( !matches && OUTVAL( it ) != INVAL( it ) )
		{
			matches = std::abs( pos.y() -
				static_cast<int>( std::lround( yFromValue( OUTVAL( it ) ) ) ) ) <= tolY;
		}

		if( matches )
		{
			result.found = true;
			result.tick = POS( it );
			result.value = INVAL( it );
			break;
		}
	}

	return result;
}




float AutomationClipView::tickFromX( float x ) const
{
	const float ppTick = displayPixelsPerBar() / TimePos::ticksPerBar();
	if( ppTick <= 0.0f ) { return 0.0f; }
	const float offset = m_clip->startTimeOffset() * ppTick;
	return ( x - offset ) / ppTick;
}




float AutomationClipView::xFromTick( int tick ) const
{
	const float ppTick = displayPixelsPerBar() / TimePos::ticksPerBar();
	const float offset = m_clip->startTimeOffset() * ppTick;
	return tick * ppTick + offset;
}




float AutomationClipView::valueFromY( float y ) const
{
	const auto* object = m_clip->firstObject();
	const float min = object ? object->minValue<float>() : 0.0f;
	const float max = object ? object->maxValue<float>() : 1.0f;

	const float range = max - min;
	if( range <= 0.0f ) { return min; }

	const float h = ( height() - 2 * BORDER_WIDTH ) / range;
	if( h <= 0.0f ) { return min; }

	const float value = max - ( y - BORDER_WIDTH ) / h;
	return std::clamp( value, min, max );
}




float AutomationClipView::yFromValue( float value ) const
{
	const auto* object = m_clip->firstObject();
	const float min = object ? object->minValue<float>() : 0.0f;
	const float max = object ? object->maxValue<float>() : 1.0f;

	const float range = max - min;
	if( range <= 0.0f ) { return height() * 0.5f; }

	const float h = ( height() - 2 * BORDER_WIDTH ) / range;
	return BORDER_WIDTH + ( max - value ) * h;
}




int AutomationClipView::snappedTick( int tick, Qt::KeyboardModifiers modifiers ) const
{
	// Ctrl/Alt keep the position unquantized, matching ClipView behavior
	if( modifiers & ( Qt::ControlModifier | Qt::AltModifier ) )
	{
		return tick;
	}

	float snapBars = 1.0f;
	if( getGUI() && getGUI()->songEditor() && getGUI()->songEditor()->m_editor )
	{
		snapBars = getGUI()->songEditor()->m_editor->getSnapSize();
	}

	if( snapBars <= 0.0f ) { return tick; }

	return TimePos( tick ).quantize( snapBars );
}




void AutomationClipView::paintAutomationOverlay( QPainter& painter )
{
	if( !( m_hovered || m_draggingNode ) ) { return; }

	const auto& tm = m_clip->getTimeMap();
	if( tm.isEmpty() || !m_clip->firstObject() ) { return; }

	const int w = width();
	if( w <= 0 ) { return; }

	painter.save();
	painter.setRenderHint( QPainter::Antialiasing, true );

	const QColor curveColor = m_clip->getTrack()->isMuted()
		? QColor( 200, 200, 200, 180 )
		: QColor( 255, 255, 255, 220 );

	// Draw the actual interpolation curve by sampling the model
	const float ppTick = displayPixelsPerBar() / TimePos::ticksPerBar();
	const float offset = m_clip->startTimeOffset() * ppTick;

	const int startX = std::clamp(
		static_cast<int>( std::floor( POS( tm.begin() ) * ppTick + offset ) ), 0, w - 1 );
	const int endX = w - 1;

	QPainterPath curve;
	bool started = false;
	for( int x = startX; x <= endX; x += 2 )
	{
		const int tick = std::max( 0, static_cast<int>( std::lround( tickFromX( x ) ) ) );
		const float value = m_clip->valueAt( TimePos( tick ) );
		const QPointF point( x, yFromValue( value ) );

		if( !started )
		{
			curve.moveTo( point );
			started = true;
		}
		else
		{
			curve.lineTo( point );
		}
	}

	if( started )
	{
		painter.setPen( QPen( curveColor, 1.5 ) );
		painter.setBrush( Qt::NoBrush );
		painter.drawPath( curve );
	}

	// Draw the nodes themselves
	const int radius = 3;
	for( auto it = tm.begin(); it != tm.end(); ++it )
	{
		const int x = static_cast<int>( std::lround( xFromTick( POS( it ) ) ) );
		if( x < -radius || x > w + radius ) { continue; }

		if( OUTVAL( it ) != INVAL( it ) )
		{
			const int yOut = static_cast<int>( std::lround( yFromValue( OUTVAL( it ) ) ) );
			paintDiamond(painter, QRectF(x - radius, yOut - radius, radius * 2, radius * 2),
				QColor(255, 220, 140), QColor(190, 120, 40), QColor(20, 20, 20, 220), 1.0);
		}

		const bool hot = ( POS( it ) == m_hoverTick ) ||
			( m_draggingNode && POS( it ) == m_draggedTick );
		const int r = hot ? radius + 1 : radius;

		const int yIn = static_cast<int>( std::lround( yFromValue( INVAL( it ) ) ) );
		const QColor nodeColor = hot ? QColor(255, 242, 228) : QColor(214, 90, 36);
		paintDiamond(painter, QRectF(x - r, yIn - r, r * 2, r * 2),
			nodeColor.lighter(140), nodeColor.darker(130), QColor(10, 10, 10, 240), hot ? 1.5 : 1.0);
	}

	painter.restore();
}




void AutomationClipView::paintEvent( QPaintEvent * )
{
	QPainter painter( this );

	if( !needsUpdate() )
	{
		painter.drawPixmap( 0, 0, m_paintPixmap );
		return;
	}

	setNeedsUpdate( false );

	if (m_paintPixmap.isNull() || m_paintPixmap.size() != size())
	{
		m_paintPixmap = QPixmap(size());
	}

	QPainter p( &m_paintPixmap );

	QLinearGradient lingrad( 0, 0, 0, height() );
	QColor c = getColorForDisplay( painter.background().color() );
	bool muted = m_clip->getTrack()->isMuted() || m_clip->isMuted();
	bool current = getGUI()->automationEditor()->currentClip() == m_clip;

	lingrad.setColorAt( 1, c.darker( 300 ) );
	lingrad.setColorAt( 0, c );

	// paint a black rectangle under the clip to prevent glitches with transparent backgrounds
	p.fillRect( rect(), QColor( 0, 0, 0 ) );

	if( gradient() )
	{
		p.fillRect( rect(), lingrad );
	}
	else
	{
		p.fillRect( rect(), c );
	}

	// pixels per bar
	const float ppb = displayPixelsPerBar();

	const auto min = m_clip->firstObject()->minValue<float>();
	const auto max = m_clip->firstObject()->maxValue<float>();

	const float y_scale = max - min;
	const float h = ( height() - 2 * BORDER_WIDTH ) / y_scale;
	const float ppTick  = ppb / TimePos::ticksPerBar();
	const int offset =  m_clip->startTimeOffset() * ppTick;

	p.translate( 0.0f, max * height() / y_scale - BORDER_WIDTH );
	p.scale( 1.0f, -h );

	QLinearGradient lin2grad( 0, min, 0, max );
	QColor col;

	col = !muted ? painter.pen().brush().color() : mutedColor();

	lin2grad.setColorAt( 1, col.lighter( 150 ) );
	lin2grad.setColorAt( 0.5, col );
	lin2grad.setColorAt( 0, col.darker( 150 ) );

	p.setRenderHints( QPainter::Antialiasing, true );
	for( AutomationClip::timeMap::const_iterator it =
						m_clip->getTimeMap().begin();
					it != m_clip->getTimeMap().end(); ++it )
	{
		const auto nit = std::next(it);

		if (nit == m_clip->getTimeMap().end())
		{
			const float x1 = POS(it) * ppTick + offset;
			const auto x2 = (float)(width() - BORDER_WIDTH);
			if( x1 > ( width() - BORDER_WIDTH ) ) break;
			// We are drawing the space after the last node, so we use the outValue
			if( gradient() )
			{
				p.fillRect(QRectF(x1, 0.0f, x2 - x1, OUTVAL(it)), lin2grad);
			}
			else
			{
				p.fillRect(QRectF(x1, 0.0f, x2 - x1, OUTVAL(it)), col);
			}
			break;
		}

		float *values = m_clip->valuesAfter(POS(it));

		// We are creating a path to draw a polygon representing the values between two
		// nodes. When we have two nodes with discrete progression, we will basically have
		// a rectangle with the outValue of the first node (that's why nextValue will match
		// the outValue of the current node). When we have nodes with linear or cubic progression
		// the value of the end of the shape between the two nodes will be the inValue of
		// the next node.
		float nextValue = m_clip->progressionType() == AutomationClip::ProgressionType::Discrete
			? OUTVAL(it)
			: INVAL(nit);

		QPainterPath path;
		QPointF origin = QPointF(POS(it) * ppTick + offset, 0.0f);
		path.moveTo(origin);
		path.moveTo(QPointF(POS(it) * ppTick + offset, values[0]));
		for (int i = POS(it) + 1; i < POS(nit); ++i)
		{
			float x = i * ppTick + offset;
			if(x > (width() - BORDER_WIDTH)) break;
			float value = values[i - POS(it)];
			path.lineTo(QPointF(x, value));
		}
		path.lineTo((POS(nit)) * ppTick + offset, nextValue);
		path.lineTo((POS(nit)) * ppTick + offset, 0.0f);
		path.lineTo(origin);

		if( gradient() )
		{
			p.fillPath( path, lin2grad );
		}
		else
		{
			p.fillPath( path, col );
		}
		delete [] values;
	}

	p.setRenderHints( QPainter::Antialiasing, false );
	p.resetTransform();

	// Nodes and easing curve are only shown while interacting with the clip
	paintAutomationOverlay( p );

	// bar lines
	const int lineSize = 3;
	p.setPen( c.darker( 300 ) );

	for (bar_t b = 1; b < width() - BORDER_WIDTH; ++b)
	{
		const int bx = BORDER_WIDTH + static_cast<int>(ppb * b) - 2;

		//top line
		p.drawLine(bx + offset, BORDER_WIDTH, bx + offset, BORDER_WIDTH + lineSize);

		//bottom line
		p.drawLine(bx + offset, rect().bottom() - (lineSize + BORDER_WIDTH), bx + offset, rect().bottom() - BORDER_WIDTH);
	}

	// recording icon for when recording automation
	if( m_clip->isRecording() )
	{
		static auto s_clipRec = embed::getIconPixmap("clip_rec");
		p.drawPixmap(1, rect().bottom() - s_clipRec.height(), s_clipRec);
	}

	// clip name (only if the user explicitly named the clip)
	const QString customName = m_clip->Clip::name();
	if( !customName.isEmpty() )
	{
		paintTextLabel(customName, p);
	}

	// inner border
	p.setPen( c.lighter( current ? 160 : 130 ) );
	p.drawRect( 1, 1, rect().right() - BORDER_WIDTH,
		rect().bottom() - BORDER_WIDTH );

	// outer border
	p.setPen( current? c.lighter( 130 ) : c.darker( 300 ) );
	p.drawRect( 0, 0, rect().right(), rect().bottom() );

	// draw the 'muted' pixmap only if the clip was manually muted
	if( m_clip->isMuted() )
	{
		const int spacing = BORDER_WIDTH;
		const int size = 14;
		p.drawPixmap( spacing, height() - ( size + spacing ),
			embed::getIconPixmap( "muted", size, size ) );
	}
	
	if (m_marker)
	{
		p.setPen(markerColor());
		p.drawLine(m_markerPos, rect().bottom(), m_markerPos, rect().top());
	}

	p.end();

	painter.drawPixmap( 0, 0, m_paintPixmap );
}




void AutomationClipView::dragEnterEvent( QDragEnterEvent * _dee )
{
	StringPairDrag::processDragEnterEvent( _dee, "automatable_model" );
	if( !_dee->isAccepted() )
	{
		ClipView::dragEnterEvent( _dee );
	}
}




void AutomationClipView::dropEvent( QDropEvent * _de )
{
	QString type = StringPairDrag::decodeKey( _de );
	QString val = StringPairDrag::decodeValue( _de );
	if( type == "automatable_model" )
	{
		auto mod = dynamic_cast<AutomatableModel*>(Engine::projectJournal()->journallingObject(val.toInt()));
		if( mod != nullptr )
		{
			bool added = m_clip->addObject( mod );
			if ( !added )
			{
				TextFloat::displayMessage( mod->displayName(),
							   tr( "Model is already connected "
							   "to this clip." ),
							   embed::getIconPixmap( "automation" ),
							   2000 );
			}
		}
		update();

		if( getGUI()->automationEditor() &&
			getGUI()->automationEditor()->currentClip() == m_clip )
		{
			getGUI()->automationEditor()->setCurrentClip( m_clip );
		}
	}
	else
	{
		ClipView::dropEvent( _de );
	}
}




void AutomationClipView::scaleTimemapToFit( float oldMin, float oldMax )
{
	float newMin = m_clip->getMin();
	float newMax = m_clip->getMax();

	if( oldMin == newMin && oldMax == newMax )
	{
		return;
	}

	// TODO: Currently when rescaling the timeMap values to fit the new range of values (newMin and newMax)
	// only the inValue is being considered and the outValue is being reset to the inValue (so discrete jumps
	// are discarded). Possibly later we will want discrete jumps to be maintained so we will need to upgrade
	// the logic to account for them.
	for( AutomationClip::timeMap::iterator it = m_clip->m_timeMap.begin();
		it != m_clip->m_timeMap.end(); ++it )
	{
		// If the values are out of the previous range, fix them so they are
		// between oldMin and oldMax.
		if (INVAL(it) < oldMin)
		{
			it.value().setInValue(oldMin);
		}
		else if (INVAL(it) > oldMax)
		{
			it.value().setInValue(oldMax);
		}
		// Calculate what the value would be proportionally in the new range
		it.value().setInValue((INVAL(it) - oldMin) * (newMax - newMin) / (oldMax - oldMin) + newMin);
		// Read earlier TODO comment: For now I'm discarding the discrete jumps during the rescaling
		it.value().setOutValue(INVAL(it));
	}

	m_clip->generateTangents();
}

} // namespace lmms::gui
