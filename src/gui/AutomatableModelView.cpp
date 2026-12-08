/*
 * AutomatableModelView.cpp - implementation of AutomatableModelView
 *
 * Copyright (c) 2011-2014 Tobias Doerffel <tobydox/at/users.sourceforge.net>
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

#include <QDialog>
#include <QDialogButtonBox>
#include <QIcon>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QMouseEvent>
#include <QStringList>
#include <QVBoxLayout>
#include <vector>

#include "AutomatableModelView.h"
#include "AutomationClip.h"
#include "ControllerConnectionDialog.h"
#include "ControllerConnection.h"
#include "embed.h"
#include "Engine.h"
#include "GuiApplication.h"
#include "KeyboardShortcuts.h"
#include "MainWindow.h"
#include "Song.h"
#include "StringPairDrag.h"
#include "TextFloat.h"
#include "Track.h"
#include "TrackContainer.h"
#include "AutomationTrack.h"
#include "Clipboard.h"

#include "AutomationEditor.h"


namespace lmms::gui
{

namespace
{

struct AutomationTarget
{
	AutomationClip* clip;
	QString label;
};

//! @brief Collect every automation clip in the project so a control can be
//! connected to an existing automation instead of always creating a new track.
std::vector<AutomationTarget> automationTargetsFor(Song* song)
{
	std::vector<AutomationTarget> targets;

	const auto addTrack = [&targets](Track* track)
	{
		if (track == nullptr) { return; }
		if (track->type() != Track::Type::Automation &&
			track->type() != Track::Type::HiddenAutomation)
		{
			return;
		}

		for (Clip* clip : track->getClips())
		{
			auto* autoClip = dynamic_cast<AutomationClip*>(clip);
			if (autoClip == nullptr) { continue; }

			QStringList names;
			for (const auto& object : autoClip->objects())
			{
				if (object) { names << object->fullDisplayName(); }
			}

			QString label;
			if (names.isEmpty())
			{
				label = QObject::tr("Empty automation clip");
			}
			else if (names.size() == 1)
			{
				label = names.first();
			}
			else
			{
				label = QObject::tr("%1 (%2 controls)")
					.arg(names.join(", ")).arg(names.size());
			}

			targets.push_back({ autoClip, label });
		}
	};

	addTrack(song->globalAutomationTrack());
	for (Track* track : song->tracks()) { addTrack(track); }

	return targets;
}

} // namespace

static float floatFromClipboard(bool* ok=nullptr);

AutomatableModelView::AutomatableModelView( Model* model, QWidget* _this ) :
	ModelView( model, _this ),
	m_conversionFactor( 1.0 )
{
	widget()->setAcceptDrops( true );
	widget()->setCursor(Qt::PointingHandCursor);
}

void AutomatableModelView::addDefaultActions( QMenu* menu )
{
	AutomatableModel* model = modelUntyped();

	auto amvSlots = new AutomatableModelViewSlots(this, menu);

	menu->addAction( embed::getIconPixmap( "reload" ),
						AutomatableModel::tr( "&Reset (%1%2)" ).
							arg( model->initValue<float>() * m_conversionFactor ).
							arg( m_unit ),
						model, SLOT(reset()));

	menu->addSeparator();
	menu->addAction( embed::getIconPixmap( "edit_copy" ),
						AutomatableModel::tr( "&Copy value (%1%2)" ).
							arg( model->value<float>() * m_conversionFactor ).
							arg( m_unit ),
						amvSlots, SLOT(copyToClipboard()));

	bool canPaste = true;
	const float valueToPaste = floatFromClipboard(&canPaste);
	const QString pasteDesc = canPaste ?
					AutomatableModel::tr( "&Paste value (%1%2)").
						arg( valueToPaste ).
						arg( m_unit )
					: AutomatableModel::tr( "&Paste value");
	QAction* pasteAction = menu->addAction( embed::getIconPixmap( "edit_paste" ),
						pasteDesc, amvSlots, SLOT(pasteFromClipboard()));
	pasteAction->setEnabled(canPaste);

	menu->addSeparator();

	menu->addAction( embed::getIconPixmap( "automation" ),
						AutomatableModel::tr( "Add automation..." ),
						amvSlots, SLOT(createAutomation()));

	menu->addSeparator();

	if (model->isLinked())
	{
		menu->addAction(embed::getIconPixmap("edit_unlink"),
							AutomatableModel::tr("Remove all linked controls"),
							model, SLOT(unlink()));
		menu->addSeparator();
	}

	QString controllerTxt;
	if( model->controllerConnection() )
	{
		Controller* cont = model->controllerConnection()->getController();
		if( cont )
		{
			controllerTxt = AutomatableModel::tr( "Connected to %1" ).arg( cont->name() );
		}
		else
		{
			controllerTxt = AutomatableModel::tr( "Connected to controller" );
		}

		QMenu* contMenu = menu->addMenu( embed::getIconPixmap( "controller" ), controllerTxt );

		contMenu->addAction( embed::getIconPixmap( "controller" ),
								AutomatableModel::tr("Edit connection..."),
								amvSlots, SLOT(execConnectionDialog()));
		contMenu->addAction( embed::getIconPixmap( "cancel" ),
								AutomatableModel::tr("Remove connection"),
								amvSlots, SLOT(removeConnection()));
	}
	else
	{
		menu->addAction( embed::getIconPixmap( "controller" ),
							AutomatableModel::tr("Connect to controller..."),
							amvSlots, SLOT(execConnectionDialog()));
	}
}




void AutomatableModelView::setModel( Model* model, bool isOldModelValid )
{
	ModelView::setModel( model, isOldModelValid );
}




// Unsets the current model by setting a dummy empty model. The dummy model is marked as
// "defaultConstructed", so the next call to setModel will delete it.
void AutomatableModelView::unsetModel()
{
	if (dynamic_cast<FloatModelView*>(this))
	{
		setModel(new FloatModel(0, 0, 0, 1, nullptr, QString(), true));
	}
	else if (dynamic_cast<IntModelView*>(this))
	{
		setModel(new IntModel(0, 0, 0, nullptr, QString(), true));
	}
	else if (dynamic_cast<BoolModelView*>(this))
	{
		setModel(new BoolModel(false, nullptr, QString(), true));
	}
	else
	{
		ModelView::unsetModel();
	}
}




void AutomatableModelView::mousePressEvent( QMouseEvent* event )
{
	if (event->button() == Qt::LeftButton && event->modifiers() & KBD_COPY_MODIFIER)
	{
		new gui::StringPairDrag( "automatable_model", QString::number( modelUntyped()->id() ), QPixmap(), widget() );
		event->accept();
	}
	else if( event->button() == Qt::MiddleButton )
	{
		modelUntyped()->reset();
	}
}


void AutomatableModelView::setConversionFactor( float factor )
{
	if( factor != 0.0 )
	{
		m_conversionFactor = factor;
	}
}


float AutomatableModelView::getConversionFactor()
{
	return m_conversionFactor;
}


AutomatableModelViewSlots::AutomatableModelViewSlots( AutomatableModelView* amv, QObject* parent ) :
	QObject(),
	m_amv( amv )
{
	connect( parent, SIGNAL(destroyed()), this, SLOT(deleteLater()), Qt::QueuedConnection );
}




void AutomatableModelViewSlots::execConnectionDialog()
{
	// TODO[pg]: Display a dialog with list of controllers currently in the song
	// in addition to any system MIDI controllers
	AutomatableModel* m = m_amv->modelUntyped();

	m->displayName();
	gui::ControllerConnectionDialog d( getGUI()->mainWindow(), m );

	if( d.exec() == 1 )
	{
		// Actually chose something
		if( d.chosenController() )
		{
			// Update
			if( m->controllerConnection() )
			{
				m->controllerConnection()->setController( d.chosenController() );
			}
			// New
			else
			{
				auto cc = new ControllerConnection(d.chosenController());
				m->setControllerConnection( cc );
				//cc->setTargetName( m->displayName() );
			}
		}
		// no controller, so delete existing connection
		else
		{
			removeConnection();
		}
	}
}




void AutomatableModelViewSlots::removeConnection()
{
	AutomatableModel* m = m_amv->modelUntyped();

	if( m->controllerConnection() )
	{
		delete m->controllerConnection();
		m->setControllerConnection( nullptr );
	}
}




void AutomatableModelViewSlots::createAutomation()
{
	AutomatableModel* model = m_amv->modelUntyped();
	Song* song = Engine::getSong();
	if( model == nullptr || song == nullptr )
	{
		return;
	}

	const auto targets = automationTargetsFor(song);

	// If there already are automations, let the user choose whether to add
	// this control to one of them or to create a fresh automation track.
	if( !targets.empty() )
	{
		QDialog dialog( getGUI() ? getGUI()->mainWindow() : nullptr );
		dialog.setWindowTitle( tr( "Add automation" ) );

		auto* layout = new QVBoxLayout( &dialog );

		auto* label = new QLabel( tr( "Connect \"%1\" to:" )
			.arg( model->fullDisplayName() ), &dialog );
		// Control names are plain text; don't let them be read as HTML
		label->setTextFormat( Qt::PlainText );
		label->setWordWrap( true );
		layout->addWidget( label );

		auto* list = new QListWidget( &dialog );
		list->setMinimumWidth( 360 );
		new QListWidgetItem( QIcon( embed::getIconPixmap( "add_automation" ) ),
			tr( "Create a new automation track" ), list );
		for( const auto& target : targets )
		{
			auto* item = new QListWidgetItem( QIcon( embed::getIconPixmap( "automation" ) ),
				target.label, list );
			item->setToolTip( tr( "Connect this control to \"%1\"" )
				.arg( target.label ) );
		}
		list->setCurrentRow( 0 );
		layout->addWidget( list );

		auto* buttons = new QDialogButtonBox(
			QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog );
		layout->addWidget( buttons );

		QObject::connect( buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept );
		QObject::connect( buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject );
		QObject::connect( list, &QListWidget::itemDoubleClicked, &dialog, &QDialog::accept );

		if( dialog.exec() != QDialog::Accepted )
		{
			return;
		}

		const int row = list->currentRow();
		if( row > 0 && row - 1 < static_cast<int>( targets.size() ) )
		{
			AutomationClip* clip = targets[row - 1].clip;
			if( !clip->addObject( model ) )
			{
				TextFloat::displayMessage( tr( "Already connected" ),
					tr( "\"%1\" is already connected to this automation clip." )
						.arg( model->fullDisplayName() ),
					embed::getIconPixmap( "automation" ), 2500 );
			}
			else
			{
				song->setModified();
			}

			if( getGUI() && getGUI()->automationEditor() )
			{
				getGUI()->automationEditor()->open( clip );
			}
			return;
		}
	}

	auto track = dynamic_cast<AutomationTrack*>(
		Track::create( Track::Type::Automation, song ) );
	if( track == nullptr )
	{
		return;
	}

	// Start on the bar of the song playhead (not the piano roll's) so the clip
	// lines up with the grid
	const TimePos startPos = song->getPlayPos( Song::PlayMode::Song ).quantize( 1.0f, true );
	auto clip = dynamic_cast<AutomationClip*>( track->createClip( startPos ) );
	if( clip == nullptr )
	{
		return;
	}

	clip->addObject( model );
	song->setModified();

	if( getGUI() && getGUI()->automationEditor() )
	{
		getGUI()->automationEditor()->open( clip );
	}
}




void AutomatableModelViewSlots::copyToClipboard()
{
	// For copyString() and MimeType enum class
	using namespace Clipboard;

	copyString( QString::number( m_amv->value<float>() * m_amv->getConversionFactor() ), MimeType::Default );
}

void AutomatableModelViewSlots::pasteFromClipboard()
{
	bool isNumber = false;
	const float number = floatFromClipboard(&isNumber);
	if (isNumber) {
		m_amv->modelUntyped()->setValue(number / m_amv->getConversionFactor());
	}
}

/// Attempt to parse a float from the clipboard
static float floatFromClipboard(bool* ok)
{
	// For getString() and MimeType enum class
	using namespace Clipboard;

	return getString( MimeType::Default ).toFloat(ok);
}


} // namespace lmms::gui
