/*
 * UiAnim.h - small quad-out animation helpers for LM-daw's UI
 *
 * The whole LM-daw shell shares one language for motion: tiny, quick
 * transitions that decelerate with a quadratic ease-out.  Nothing here
 * animates continuously - every transition settles in a few frames.
 *
 * This file is part of LM-daw
 *
 * LM-daw is free software; you can redistribute it and/or modify it under the
 * terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later
 * version.
 */

#ifndef LMMS_GUI_UI_ANIM_H
#define LMMS_GUI_UI_ANIM_H

#include <QAbstractAnimation>
#include <QApplication>
#include <QColor>
#include <QDialog>
#include <QEvent>
#include <QEasingCurve>
#include <QMenu>
#include <QObject>
#include <QPropertyAnimation>
#include <QWidget>
#include <QVariantAnimation>

#include <functional>

namespace lmms::gui
{

//! The single easing curve used by every shell animation: quadratic ease-out.
inline QEasingCurve uiEase()
{
	return QEasingCurve::OutQuad;
}

//! Plain quadratic ease-out for hand-rolled painters: 0 -> 0, 1 -> 1.
inline qreal quadOut(qreal t)
{
	if (t <= 0.0) { return 0.0; }
	if (t >= 1.0) { return 1.0; }
	return 1.0 - (1.0 - t) * (1.0 - t);
}

//! An eased 0..1 value. Widgets read value() in paintEvent and blend colors.
class UiHoverAnimation : public QObject
{
public:
	explicit UiHoverAnimation(QObject* owner, int duration = 130) :
		QObject(owner),
		m_anim(new QVariantAnimation(this)),
		m_duration(duration)
	{
		m_anim->setDuration(duration);
		m_anim->setEasingCurve(uiEase());
		connect(m_anim, &QVariantAnimation::valueChanged, this,
			[this](const QVariant& v)
			{
				m_value = v.toReal();
				if (m_onChange) { m_onChange(); }
			});
	}

	void setCallback(std::function<void()> cb) { m_onChange = std::move(cb); }

	void setTarget(bool active)
	{
		if (m_target == active) { return; }
		m_target = active;
		m_anim->stop();
		m_anim->setDuration(m_duration);
		m_anim->setStartValue(m_value);
		m_anim->setEndValue(active ? 1.0 : 0.0);
		m_anim->start();
	}

	//! Short 1 -> 0 flash, handy for clicks and value changes.
	void flash(int duration = 200)
	{
		m_anim->stop();
		m_anim->setDuration(duration);
		m_anim->setStartValue(1.0);
		m_anim->setEndValue(0.0);
		m_anim->start();
	}

	qreal value() const { return m_value; }

private:
	QVariantAnimation* m_anim = nullptr;
	int m_duration = 130;
	std::function<void()> m_onChange;
	qreal m_value = 0.0;
	bool m_target = false;
};

//! Blend two colors, alpha included.
inline QColor uiMix(const QColor& a, const QColor& b, qreal t)
{
	const qreal k = quadOut(t);
	return QColor::fromRgbF(
		a.redF() + (b.redF() - a.redF()) * k,
		a.greenF() + (b.greenF() - a.greenF()) * k,
		a.blueF() + (b.blueF() - a.blueF()) * k,
		a.alphaF() + (b.alphaF() - a.alphaF()) * k);
}

//! Installs once on the application. Gives popups and dialogs a quick,
//! quad-eased fade so opening a menu never feels like a hard cut.
class UiAnimationController : public QObject
{
public:
	static void install()
	{
		if (s_instance) { return; }
		s_instance = new UiAnimationController(qApp);
		qApp->installEventFilter(s_instance);
	}

protected:
	bool eventFilter(QObject* watched, QEvent* event) override
	{
		if (event->type() == QEvent::Show && watched->isWidgetType())
		{
			auto* w = qobject_cast<QWidget*>(watched);
			// Toplevel popups (menus, combobox lists) and dialogs get the fade.
			const bool isPopup = w->windowFlags() & Qt::Popup;
			const bool isDialog = qobject_cast<QDialog*>(w) != nullptr;
			if (isPopup || isDialog)
			{
				w->setWindowOpacity(0.0);
				auto* anim = new QPropertyAnimation(w, "windowOpacity", w);
				anim->setDuration(isPopup ? 95 : 130);
				anim->setEasingCurve(uiEase());
				anim->setStartValue(0.0);
				anim->setEndValue(1.0);
				anim->start(QAbstractAnimation::DeleteWhenStopped);
			}
		}
		return QObject::eventFilter(watched, event);
	}

private:
	explicit UiAnimationController(QObject* parent) : QObject(parent) {}
	static inline UiAnimationController* s_instance = nullptr;
};

} // namespace lmms::gui

#endif // LMMS_GUI_UI_ANIM_H
