/*
 * TrackContentWidget.cpp - implementation of TrackContentWidget class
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

#include "TrackContentWidget.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QMenu>
#include <QPainter>
#include <QTimer>

#include <algorithm>

#include "AutomationClip.h"
#include "Clipboard.h"
#include "DataFile.h"
#include "DeprecationHelper.h"
#include "Engine.h"
#include "GuiApplication.h"
#include "PatternEditor.h"
#include "PatternStore.h"
#include "Song.h"
#include "SongEditor.h"
#include "StringPairDrag.h"
#include "Track.h"
#include "TrackContainerView.h"
#include "ClipView.h"
#include "TrackView.h"

namespace lmms::gui
{

//! @brief Alternate between a darker and a lighter background color every 4 bars
const int BARS_PER_GROUP = 4;

//! Lines between bars will disappear if zoomed too far out (i.e. if there are less than 4 pixels between lines)
const int MIN_PIXELS_BETWEEN_LINES = 4;

TrackContentWidget::TrackContentWidget( TrackView * parent ) :
	QWidget( parent ),
	m_trackView( parent ),
	m_darkerColor( Qt::SolidPattern ),
	m_lighterColor( Qt::SolidPattern ),
	m_coarseGridColor( Qt::SolidPattern ),
	m_fineGridColor( Qt::SolidPattern ),
	m_horizontalColor( Qt::SolidPattern ),
	m_embossColor( Qt::SolidPattern ),
	m_coarseGridWidth(2),
	m_fineGridWidth(1),
	m_horizontalWidth(1),
	m_embossWidth(0),
	m_embossOffset(0)
{
	setAcceptDrops( true );
	setMouseTracking(true);

	// Update background if snap size changes
	connect(getGUI()->songEditor()->m_editor->snappingModel(), &Model::dataChanged,
			this, &TrackContentWidget::updateBackground);

	// Also update background if proportional snap is enabled/disabled
	connect(getGUI()->songEditor()->m_editor, &SongEditor::proportionalSnapChanged,
			this, &TrackContentWidget::updateBackground);

	setStyle( QApplication::style() );

	updateBackground();
}




void TrackContentWidget::updateBackground()
{		
	// use snapSize to determine number of lines to draw
	float snapSize = getGUI()->songEditor()->m_editor->getSnapSize();

	const TrackContainerView * tcv = m_trackView->trackContainerView();

	// Assume even-pixels-per-bar. Makes sense, should be like this anyways
	int ppb = static_cast<int>( tcv->pixelsPerBar() );

	// Coarse grid appears every bar (less frequently if quantization > 1 bar)
	float coarseGridResolution = (snapSize >= 1) ? snapSize : 1;
	// Fine grid appears within bars
	float fineGridResolution = snapSize;
	// Increase fine grid resolution (size between lines) if it results in less than	
	// 4 pixels between each line to avoid cluttering
	float pixelsBetweenLines = ppb * snapSize;
	if (pixelsBetweenLines < MIN_PIXELS_BETWEEN_LINES) {
		// Scale fineGridResolution so that there are enough pixels between lines
		// scaleFactor should be a power of 2
		int scaleFactor = 1 << static_cast<int>( std::ceil( std::log2( MIN_PIXELS_BETWEEN_LINES / pixelsBetweenLines ) ) );
		fineGridResolution *= scaleFactor;
	}

	int w = ppb * BARS_PER_GROUP;
	int h = height();
	m_background = QPixmap( w * 2, height() );
	QPainter pmp( &m_background );

	pmp.fillRect( 0, 0, w, h, darkerColor() );
	pmp.fillRect( w, 0, w , h, lighterColor() );

	// draw lines
	// draw fine grid
	pmp.setPen( QPen( fineGridColor(), fineGridWidth() ) );
	for (float x = 0; x < w * 2; x += ppb * fineGridResolution)
	{
		pmp.drawLine( QLineF( x, 0.0, x, h ) );
	}

	// draw coarse grid
	pmp.setPen( QPen( coarseGridColor(), coarseGridWidth() ) );
	for (float x = 0; x <= w * 2; x += ppb * coarseGridResolution)
	{
		pmp.drawLine( QLineF( x, 0.0, x, h ) );
	}

	pmp.setPen( QPen( embossColor(), embossWidth() ) );
	for (float x = (coarseGridWidth() + embossOffset()); x < w * 2; x += ppb * coarseGridResolution)
	{
		pmp.drawLine( QLineF( x, 0.0, x, h ) );
	}

	// draw horizontal line
	pmp.setPen( QPen( horizontalColor(), horizontalWidth() ) );
	pmp.drawLine(0, h - (horizontalWidth() + 1) / 2, w * 2, h - (horizontalWidth() + 1) / 2);

	pmp.end();

	// Force redraw
	update();
}




void TrackContentWidget::addClipView( ClipView * clipv )
{
	Clip * clip = clipv->getClip();

	m_clipViews.push_back( clipv );

	clip->saveJournallingState( false );
	changePosition();
	clip->restoreJournallingState();
}




void TrackContentWidget::removeClipView( ClipView * clipv )
{
	if (auto it = std::ranges::find(m_clipViews, clipv); it != m_clipViews.end())
	{
		m_clipViews.erase(it);
		Engine::getSong()->setModified();
	}
}




void TrackContentWidget::update()
{
	for (const auto& clipView : m_clipViews)
	{
		clipView->setFixedHeight(height() - 1);
		clipView->update();
	}
	QWidget::update();
}




void TrackContentWidget::changePosition( const TimePos & newPos )
{
	if (m_trackView->trackContainerView() == getGUI()->patternEditor()->m_editor)
	{
		const int curPattern = Engine::patternStore()->currentPattern();
		setUpdatesEnabled( false );

		// first show clip for current pattern...
		for (const auto& clipView : m_clipViews)
		{
			if (clipView->getClip()->startPosition().getBar() == curPattern)
			{
				clipView->move(0, clipView->y());
				clipView->raise();
				clipView->show();
			}
			else { clipView->lower(); }
		}
		// ...then hide others to avoid flickering
		for (const auto& clipView : m_clipViews)
		{
			if (clipView->getClip()->startPosition().getBar() != curPattern) { clipView->hide(); }
		}
		setUpdatesEnabled( true );
		return;
	}

	const TimePos begin = newPos < 0 ? m_trackView->trackContainerView()->currentPosition() : newPos;
	const float ppb = m_trackView->trackContainerView()->pixelsPerBar();

	setUpdatesEnabled(false);
	for (ClipView* clipView : m_clipViews)
	{
		Clip* clip = clipView->getClip();

		const auto xPos = static_cast<int>((clip->startPosition() - begin) * ppb / TimePos::ticksPerBar());
		clipView->move(xPos, clipView->y());
		if (!clipView->isVisible())
		{
			clipView->show();
		}
	}
	setUpdatesEnabled(true);

	updateBackground();
}




TimePos TrackContentWidget::getPosition( int mouseX )
{
	TrackContainerView * tv = m_trackView->trackContainerView();
	return TimePos( tv->currentPosition() +
					 mouseX *
					 TimePos::ticksPerBar() /
					 static_cast<int>( tv->pixelsPerBar() ) );
}




void TrackContentWidget::dragEnterEvent( QDragEnterEvent * dee )
{
	TimePos clipPos = getPosition(position(dee).x());
	if( canPasteSelection( clipPos, dee ) == false )
	{
		dee->ignore();
	}
	else
	{
		StringPairDrag::processDragEnterEvent( dee, "clip_" +
						QString::number( static_cast<int>(getTrack()->type()) ) );
	}
}




bool TrackContentWidget::canPasteSelection( TimePos clipPos, const QDropEvent* de )
{
	const QMimeData * mimeData = de->mimeData();

	// If the source of the DropEvent is the current instance of LM-daw we don't allow pasting in the same bar
	// if it's another instance of LM-daw we allow it
	return de->source()
		? canPasteSelection( clipPos, mimeData )
		: canPasteSelection( clipPos, mimeData, true );
}

bool TrackContentWidget::canPasteSelection( TimePos clipPos, const QMimeData* md , bool allowSameBar )
{
	// For decodeKey() and decodeValue()
	using namespace Clipboard;

	Track * t = getTrack();
	QString type = decodeKey( md );
	QString value = decodeValue( md );

	// We can only paste into tracks of the same type
	if (type != ("clip_" + QString::number(static_cast<int>(t->type()))))
	{
		return false;
	}

	// value contains XML needed to reconstruct Clips and place them
	DataFile dataFile( value.toUtf8() );

	// Extract the metadata and which Clip was grabbed
	QDomElement metadata = dataFile.content().firstChildElement( "copyMetadata" );
	QDomAttr clipPosAttr = metadata.attributeNode( "grabbedClipPos" );
	TimePos grabbedClipPos = clipPosAttr.value().toInt();
	TimePos grabbedClipBar = TimePos( grabbedClipPos.getBar(), 0 );

	// Extract the track index that was originally clicked
	QDomAttr tiAttr = metadata.attributeNode( "initialTrackIndex" );
	const int initialTrackIndex = tiAttr.value().toInt();

	// Get the current track's index
	const TrackContainer::TrackList& tracks = t->trackContainer()->tracks();
	const auto currentTrackIt = std::ranges::find(tracks, t);
	const int currentTrackIndex = currentTrackIt != tracks.end() ? std::distance(tracks.begin(), currentTrackIt) : -1;
	auto sourceTrackContainerId = metadata.attributeNode( "trackContainerId" ).value().toUInt();
	if( !allowSameBar && sourceTrackContainerId == t->trackContainer()->id() &&
			clipPos == grabbedClipBar && currentTrackIndex == initialTrackIndex )
	{
		return false;
	}

	// Extract the clip data
	QDomElement clipParent = dataFile.content().firstChildElement("clips");
	QDomNodeList clipNodes = clipParent.childNodes();

	// If we are pasting into the PatternEditor, only a single Clip is allowed to be pasted
	// so we don't have the unexpected behavior of pasting on different PatternTracks
	if (m_trackView->trackContainerView()->fixedClips() == true &&
			clipNodes.length() > 1)
	{
		return false;
	}

	// Determine if all the Clips will land on a valid track
	for( int i = 0; i < clipNodes.length(); i++ )
	{
		QDomElement clipElement = clipNodes.item( i ).toElement();
		int trackIndex = clipElement.attributeNode( "trackIndex" ).value().toInt();
		int finalTrackIndex = trackIndex + currentTrackIndex - initialTrackIndex;

		// Track must be in TrackContainer's tracks
		if (finalTrackIndex < 0 || static_cast<std::size_t>(finalTrackIndex) >= tracks.size())
		{
			return false;
		}

		// Track must be of the same type
		auto startTrackType = static_cast<Track::Type>(clipElement.attributeNode("trackType").value().toInt());
		Track * endTrack = tracks.at( finalTrackIndex );
		if( startTrackType != endTrack->type() )
		{
			return false;
		}
	}

	return true;
}


bool TrackContentWidget::pasteSelection( TimePos clipPos, QDropEvent * de )
{
	const QMimeData * mimeData = de->mimeData();

	if( canPasteSelection( clipPos, de ) == false )
	{
		return false;
	}

	// We set skipSafetyCheck to true because we already called canPasteSelection
	return pasteSelection( clipPos, mimeData, true );
}


bool TrackContentWidget::pasteSelection( TimePos clipPos, const QMimeData * md, bool skipSafetyCheck )
{
	// For decodeKey() and decodeValue()
	using namespace Clipboard;

	// When canPasteSelection was already called before, skipSafetyCheck will skip this
	if( !skipSafetyCheck && canPasteSelection( clipPos, md ) == false )
	{
		return false;
	}

	QString type = decodeKey( md );
	QString value = decodeValue( md );

	getTrack()->addJournalCheckPoint();

	// value contains XML needed to reconstruct Clips and place them
	DataFile dataFile( value.toUtf8() );

	// Extract the clip data
	QDomElement clipParent = dataFile.content().firstChildElement("clips");
	QDomNodeList clipNodes = clipParent.childNodes();

	// Extract the track index that was originally clicked
	QDomElement metadata = dataFile.content().firstChildElement( "copyMetadata" );
	QDomAttr tiAttr = metadata.attributeNode( "initialTrackIndex" );
	int initialTrackIndex = tiAttr.value().toInt();
	QDomAttr clipPosAttr = metadata.attributeNode( "grabbedClipPos" );
	TimePos grabbedClipPos = clipPosAttr.value().toInt();

	// Snap the mouse position to the beginning of the dropped bar, in ticks
	const TrackContainer::TrackList& tracks = getTrack()->trackContainer()->tracks();
	const auto currentTrackIt = std::ranges::find(tracks, getTrack());
	const int currentTrackIndex = currentTrackIt != tracks.end() ? std::distance(tracks.begin(), currentTrackIt) : -1;

	bool wasSelection = m_trackView->trackContainerView()->rubberBand()->selectedObjects().count();

	// Unselect the old group
		const QVector<selectableObject *> so =
			m_trackView->trackContainerView()->selectedObjects();
		for (const auto& obj : so)
		{
			obj->setSelected(false);
		}


	// TODO -- Need to draw the hovericon either way, or ghost the Clips
	// onto their final position.

	float snapSize = getGUI()->songEditor()->m_editor->getSnapSize();
	// All clips should be offset the same amount as the grabbed clip
	auto offset = TimePos(clipPos - grabbedClipPos);
	// Users expect clips to "fall" backwards, so bias the offset
	offset -= TimePos::ticksPerBar() * snapSize / 2;
	// The offset is quantized (rather than the positions) to preserve fine adjustments
	offset = offset.quantize(snapSize);

	// Get the leftmost Clip and fix the offset if it reaches below bar 0
	TimePos leftmostPos = grabbedClipPos;
	for(int i = 0; i < clipNodes.length(); ++i)
	{
		QDomElement outerClipElement = clipNodes.item(i).toElement();
		QDomElement clipElement = outerClipElement.firstChildElement();

		TimePos pos = clipElement.attributeNode("pos").value().toInt();

		if(pos < leftmostPos) { leftmostPos = pos; }
	}
	// Fix offset if it sets the left most Clip to a negative position
	offset = std::max(offset.getTicks(), -leftmostPos.getTicks());

	for( int i = 0; i<clipNodes.length(); i++ )
	{
		QDomElement outerClipElement = clipNodes.item( i ).toElement();
		QDomElement clipElement = outerClipElement.firstChildElement();

		int trackIndex = outerClipElement.attributeNode( "trackIndex" ).value().toInt();
		int finalTrackIndex = trackIndex + ( currentTrackIndex - initialTrackIndex );
		Track * t = tracks.at( finalTrackIndex );

		// The new position is the old position plus the offset.
		TimePos pos = clipElement.attributeNode( "pos" ).value().toInt() + offset;
		// If we land on ourselves, offset by one snap
		TimePos shift = TimePos::ticksPerBar() * getGUI()->songEditor()->m_editor->getSnapSize();
		if (offset == 0 && initialTrackIndex == currentTrackIndex) { pos += shift; }

		Clip * clip = t->createClip( pos );
		clip->restoreState( clipElement );
		clip->movePosition(pos); // Because we restored the state, we need to move the Clip again.
		if( wasSelection )
		{
			clip->selectViewOnCreate( true );
		}
	}

	AutomationClip::resolveAllIDs();

	return true;
}


void TrackContentWidget::dropEvent( QDropEvent * de )
{
	const auto pos = position(de);

	TimePos clipPos = TimePos(getPosition(pos.x()));
	if( pasteSelection( clipPos, de ) == true )
	{
		de->accept();
	}
}




void TrackContentWidget::mousePressEvent( QMouseEvent * me )
{
	const auto pos = position(me);

	// Right-clicking empty space in the Song Editor arms an erase drag:
	// as the user drags over clips they are deleted. A plain right-click
	// without any movement still opens the paste menu (see mouseReleaseEvent
	// and contextMenuEvent), whatever is on the clipboard.
	if( me->button() == Qt::RightButton
		&& !m_trackView->trackContainerView()->fixedClips() )
	{
		m_rightDragErase = true;
		m_rightDragMoved = false;
		m_contextMenuSuppressed = false;
		m_erasedTracks.clear();
		m_rightPressGlobalPos = globalPosition( me );
		me->accept();
		return;
	}

	// Enable box select if control is held when clicking an empty space
	// (If we had clicked a Clip it would have intercepted the mouse event)
	if( me->modifiers() & Qt::ControlModifier ){
		getGUI()->songEditor()->m_editor->setEditMode(SongEditor::EditMode::Select);
	}
	// Forward event to allow box select if the editor supports it and is in that mode
	if( m_trackView->trackContainerView()->allowRubberband() == true )
	{
		QWidget::mousePressEvent( me );
	}
	// Forward shift clicks so tracks can be resized
	else if( me->modifiers() & Qt::ShiftModifier )
	{
		QWidget::mousePressEvent( me );
	}
	// For an unmodified click, create a new Clip
	else if( me->button() == Qt::LeftButton &&
			!m_trackView->trackContainerView()->fixedClips() )
	{
		QVector<selectableObject*> so =  m_trackView->trackContainerView()->rubberBand()->selectedObjects();
		for( int i = 0; i < so.count(); ++i )
		{
			so.at( i )->setSelected( false);
		}
		getTrack()->addJournalCheckPoint();
		const float snapSize = getGUI()->songEditor()->m_editor->getSnapSize();
		const TimePos timePos = TimePos(getPosition(pos.x())).quantize(snapSize, true);
		getTrack()->createClip(timePos);
	}
}




void TrackContentWidget::mouseReleaseEvent( QMouseEvent * me )
{
	if( me->button() == Qt::RightButton && m_rightDragErase )
	{
		m_rightDragErase = false;
		m_erasedTracks.clear();

		if( m_rightDragMoved )
		{
			// Some platforms send the context menu request after the release;
			// it must not pop up after an erase drag. The flag is cleared as
			// soon as the event loop spins again.
			m_swallowContextMenu = true;
			QTimer::singleShot( 0, this, [this]() { m_swallowContextMenu = false; } );
		}
		else if( m_contextMenuSuppressed )
		{
			// Plain right-click: show the menu that was held back on press
			QContextMenuEvent cme( QContextMenuEvent::Mouse,
				m_suppressedMenuPos, m_suppressedMenuGlobalPos );
			contextMenuEvent( &cme );
		}

		m_rightDragMoved = false;
		m_contextMenuSuppressed = false;
		me->accept();
		return;
	}

	getGUI()->songEditor()->syncEditMode();
	QWidget::mouseReleaseEvent(me);
}




void TrackContentWidget::mouseMoveEvent( QMouseEvent * me )
{
	if( m_rightDragErase && ( me->buttons() & Qt::RightButton ) )
	{
		const QPoint gpos = globalPosition( me );
		if( !m_rightDragMoved
			&& ( gpos - m_rightPressGlobalPos ).manhattanLength() < 4 )
		{
			// Still a click, not a drag
			me->accept();
			return;
		}

		m_rightDragMoved = true;
		eraseClipsAtGlobalPos( gpos );
		me->accept();
		return;
	}

	QWidget::mouseMoveEvent( me );
}




void TrackContentWidget::eraseClipsAtGlobalPos( const QPoint& globalPos )
{
	TrackContainerView* container = m_trackView->trackContainerView();
	if( !container )
	{
		return;
	}

	// Only look at the track under the cursor instead of every clip in the
	// project. Collect first because remove() may delete the views.
	QVector<ClipView*> toErase;
	for( TrackView* trackView : container->trackViews() )
	{
		TrackContentWidget* tcw = trackView->getTrackContentWidget();
		if( !tcw->rect().contains( tcw->mapFromGlobal( globalPos ) ) )
		{
			continue;
		}

		for( ClipView* clipView : tcw->findChildren<ClipView*>( QString(), Qt::FindDirectChildrenOnly ) )
		{
			if( clipView->isVisible()
				&& clipView->rect().contains( clipView->mapFromGlobal( globalPos ) ) )
			{
				toErase.push_back( clipView );
			}
		}
	}

	for( ClipView* clipView : toErase )
	{
		// ClipView::remove() adds an undo checkpoint on every call. One
		// checkpoint per track is enough to undo the whole drag in one step.
		Track* track = clipView->getClip() ? clipView->getClip()->getTrack() : nullptr;
		const bool alreadyCheckpointed = track && m_erasedTracks.contains( track );
		const bool wasJournalling = track && track->isJournalling();

		if( alreadyCheckpointed ) { track->setJournalling( false ); }
		clipView->remove();
		if( alreadyCheckpointed ) { track->setJournalling( wasJournalling ); }

		if( track ) { m_erasedTracks.insert( track ); }
	}
}




void TrackContentWidget::paintEvent( QPaintEvent * pe )
{
	// Assume even-pixels-per-bar. Makes sense, should be like this anyways
	const TrackContainerView * tcv = m_trackView->trackContainerView();
	int ppb = static_cast<int>( tcv->pixelsPerBar() );
	QPainter p( this );
	// Don't draw background on Pattern Editor
	if (m_trackView->trackContainerView() != getGUI()->patternEditor()->m_editor)
	{
		p.drawTiledPixmap(rect(), m_background, QPoint(
				tcv->currentPosition().getTicks() * ppb / TimePos::ticksPerBar(), 0));
	}
}




void TrackContentWidget::resizeEvent( QResizeEvent * resizeEvent )
{
	// Update background
	updateBackground();
	// Force redraw
	QWidget::resizeEvent( resizeEvent );
}




Track * TrackContentWidget::getTrack()
{
	return m_trackView->getTrack();
}




TimePos TrackContentWidget::endPosition( const TimePos & posStart )
{
	const float ppb = m_trackView->trackContainerView()->pixelsPerBar();
	const int w = width();
	return posStart + static_cast<int>( w * TimePos::ticksPerBar() / ppb );
}

void TrackContentWidget::contextMenuEvent( QContextMenuEvent * cme )
{
	// For hasFormat(), MimeType enum class and getMimeData()
	using namespace Clipboard;

	// A right-click may turn into an erase drag, so hold the menu back until
	// the button is released without movement (see mouseReleaseEvent)
	if( m_rightDragErase )
	{
		m_contextMenuSuppressed = true;
		m_suppressedMenuPos = cme->pos();
		m_suppressedMenuGlobalPos = cme->globalPos();
		cme->accept();
		return;
	}

	if( m_swallowContextMenu )
	{
		cme->accept();
		return;
	}

	if( cme->modifiers() )
	{
		return;
	}

	// If we don't have Clip data in the clipboard there's no need to create this menu
	// since "paste" is the only action at the moment.
	if( ! hasFormat( MimeType::StringPair )  )
	{
		return;
	}

	QMenu contextMenu( this );
	QAction *pasteA = contextMenu.addAction( embed::getIconPixmap( "edit_paste" ),
					tr( "Paste" ), [this, cme](){ contextMenuAction( cme, ContextMenuAction::Paste ); } );
	// If we can't paste in the current TCW for some reason, disable the action so the user knows
	pasteA->setEnabled( canPasteSelection( getPosition( cme->x() ), getMimeData() ) ? true : false );

	contextMenu.exec( QCursor::pos() );
}

void TrackContentWidget::contextMenuAction( QContextMenuEvent * cme, ContextMenuAction action )
{
	// For getMimeData()
	using namespace Clipboard;

	switch( action )
	{
		case ContextMenuAction::Paste:
		// Paste the selection on the TimePos of the context menu event
		TimePos clipPos = getPosition( cme->x() );

		pasteSelection( clipPos, getMimeData() );
		break;
	}
}


} // namespace lmms::gui
