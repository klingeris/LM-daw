/*
 * AutomationClipView.h - declaration of class AutomationClipView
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

#ifndef LMMS_GUI_AUTOMATION_CLIP_VIEW_H
#define LMMS_GUI_AUTOMATION_CLIP_VIEW_H

#include <QStaticText>
#include <QtGlobal>

#include "ClipView.h"

class QContextMenuEvent;
#if (QT_VERSION >= QT_VERSION_CHECK(6, 0, 0))
class QEnterEvent;
#else
class QEvent;
#endif
class QMouseEvent;
class QPainter;

namespace lmms
{

class AutomationClip;

namespace gui
{


class AutomationClipView : public ClipView
{
	Q_OBJECT


public:
	AutomationClipView( AutomationClip * _clip, TrackView * _parent );
	~AutomationClipView() override = default;

public slots:
	/// Opens this view's clip in the global automation editor
	void openInAutomationEditor();
	void update() override;


protected slots:
	void resetName();
	void changeName();
	void disconnectObject( QAction * _a );
	void toggleRecording();
	void flipY();
	void flipX();

protected:
	void constructContextMenu( QMenu * ) override;
	void contextMenuEvent( QContextMenuEvent * cme ) override;
	void mouseDoubleClickEvent(QMouseEvent * me ) override;
	void mousePressEvent(QMouseEvent * me ) override;
	void mouseMoveEvent(QMouseEvent * me ) override;
	void mouseReleaseEvent(QMouseEvent * me ) override;
#if (QT_VERSION >= QT_VERSION_CHECK(6, 0, 0))
	void enterEvent(QEnterEvent * event) override;
#else
	void enterEvent(QEvent * event) override;
#endif
	void leaveEvent(QEvent * event) override;
	void paintEvent( QPaintEvent * pe ) override;
	void dragEnterEvent( QDragEnterEvent * _dee ) override;
	void dropEvent( QDropEvent * _de ) override;


private:
	enum class EaseType
	{
		Linear,
		EaseIn,
		EaseOut,
		EaseInOut,
		Auto
	};

	struct NodeHit
	{
		bool found = false;
		int tick = 0;
		float value = 0.0f;
	};

	AutomationClip * m_clip;
	QPixmap m_paintPixmap;
	
	QStaticText m_staticTextName;

	//! @brief Whether the mouse is currently over this clip
	bool m_hovered = false;
	//! @brief Whether a node is currently being dragged
	bool m_draggingNode = false;
	//! @brief Whether the mouse press was forwarded to ClipView (move/resize)
	bool m_baseInteraction = false;
	//! @brief Which side of a node the Ease menu applies to
	bool m_easeOutSide = true;
	//! @brief Tick of the node currently under the mouse, or -1
	int m_hoverTick = -1;
	//! @brief Tick of the node currently being dragged, or -1
	int m_draggedTick = -1;

	//! @brief Preserves the auto points over different scale
	void scaleTimemapToFit( float oldMin, float oldMax );

	//! @brief Pixels per bar used for the clip contents
	float displayPixelsPerBar() const;

	//! @brief Whether the given point is used for moving/resizing the clip
	bool isClipInteractionArea( const QPoint& pos ) const;

	//! @brief Draw nodes and the easing curve while hovering/dragging
	void paintAutomationOverlay( QPainter& painter );

	//! @brief Returns the node under a point in widget coordinates, if any
	NodeHit nodeAt( const QPoint& pos ) const;

	//! @brief Convert between widget coordinates and automation ticks/values
	float tickFromX( float x ) const;
	float xFromTick( int tick ) const;
	float valueFromY( float y ) const;
	float yFromValue( float value ) const;

	//! @brief Snap a tick to the Song Editor's current snap size
	int snappedTick( int tick, Qt::KeyboardModifiers modifiers ) const;

	//! @brief Apply an easing preset to one side of a node
	void applyEase( int tick, bool outSide, EaseType type );
	//! @brief Remove the node at a tick
	void deleteNode( int tick );
	//! @brief Show the node-specific context menu
	void showNodeContextMenu( int tick, const QPoint& globalPos );

	bool isResizableBeforeStart() override { return false; }
} ;


} // namespace gui

} // namespace lmms

#endif // LMMS_GUI_AUTOMATION_CLIP_VIEW_H
