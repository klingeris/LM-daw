/*
 * DiscordRPC.cpp - minimal Discord Rich Presence integration
 *
 * This file is part of LM-daw
 *
 * LM-daw is free software; you can redistribute it and/or modify it under the
 * terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later
 * version.
 */

#include "DiscordRPC.h"

#include <QCoreApplication>
#include <QDataStream>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QIODevice>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QStringList>
#include <QTimer>
#include <QUuid>
#include <QtEndian>

#include <algorithm>

#include "ConfigManager.h"
#include "Engine.h"
#include "Song.h"
#include "lmmsversion.h"

namespace lmms
{

DiscordRPC* DiscordRPC::s_instance = nullptr;


DiscordRPC::DiscordRPC(QObject* parent) :
	QObject(parent)
{
	s_instance = this;

	m_socket = new QLocalSocket(this);
	m_reconnectTimer = new QTimer(this);
	m_reconnectTimer->setSingleShot(true);

	// Refreshes text placeholders such as {{timeElapsed}}. Discord rate limits
	// SET_ACTIVITY, so the actual send is throttled in updatePresence().
	m_refreshTimer = new QTimer(this);
	m_refreshTimer->setInterval(5000);

	m_updateTimer = new QTimer(this);
	m_updateTimer->setSingleShot(true);

	connect(m_reconnectTimer, &QTimer::timeout, this, &DiscordRPC::tryConnect);
	connect(m_refreshTimer, &QTimer::timeout, this, &DiscordRPC::updatePresence);
	connect(m_updateTimer, &QTimer::timeout, this, &DiscordRPC::updatePresence);
	connect(m_socket, &QLocalSocket::connected, this, &DiscordRPC::onConnected);
	connect(m_socket, &QLocalSocket::disconnected, this, &DiscordRPC::onDisconnected);
	connect(m_socket, &QLocalSocket::readyRead, this, &DiscordRPC::onReadyRead);
	connect(m_socket, &QLocalSocket::errorOccurred, this, &DiscordRPC::onSocketError);

	m_sessionStartMs = QDateTime::currentMSecsSinceEpoch();
	m_startTimestampMs = m_sessionStartMs;
	m_playStartMs = m_sessionStartMs;

	applySettings();
}




DiscordRPC::~DiscordRPC()
{
	if (s_instance == this)
	{
		s_instance = nullptr;
	}

	if (m_socket)
	{
		m_socket->abort();
	}
}




DiscordRPC* DiscordRPC::instance()
{
	return s_instance;
}




QString DiscordRPC::defaultClientId()
{
	return QStringLiteral("1579576596816199736");
}




void DiscordRPC::applySettings()
{
	auto* cfg = ConfigManager::inst();

	m_enabled = cfg->value("discordrpc", "enabled", "0").toInt() != 0;
	m_clientId = cfg->value("discordrpc", "clientid", defaultClientId()).trimmed();
	if (m_clientId.isEmpty())
	{
		// Empty means "use the built-in LM-daw application"
		m_clientId = defaultClientId();
	}
	m_details = cfg->value("discordrpc", "details", tr("In {{project}} for {{timeElapsed}}"));
	m_state = cfg->value("discordrpc", "state", tr("{{status}} | {{bpm}} BPM"));
	m_largeImage = cfg->value("discordrpc", "largeimage", "").trimmed();
	m_showElapsed = cfg->value("discordrpc", "showelapsed", "1").toInt() != 0;

	if (!m_enabled || m_clientId.isEmpty())
	{
		m_reconnectTimer->stop();
		m_refreshTimer->stop();
		m_updateTimer->stop();
		if (m_socket->state() != QLocalSocket::UnconnectedState)
		{
			m_socket->abort();
		}
		m_ready = false;
		m_readBuffer.clear();
		return;
	}

	// The client ID is only sent in the handshake, so a changed ID needs a
	// fresh connection to take effect.
	if (m_socket->state() != QLocalSocket::UnconnectedState
		&& !m_activeClientId.isEmpty() && m_activeClientId != m_clientId)
	{
		m_socket->abort();
		m_ready = false;
		m_readBuffer.clear();
		m_reconnectTimer->stop();
	}

	// Only poll when the text actually shows a clock. Static text (project,
	// BPM, version...) is refreshed by the events that change it.
	if (hasTimePlaceholders())
	{
		if (!m_refreshTimer->isActive())
		{
			m_refreshTimer->start();
		}
	}
	else
	{
		m_refreshTimer->stop();
	}

	if (m_socket->state() == QLocalSocket::UnconnectedState)
	{
		tryConnect();
	}
	else if (m_ready)
	{
		updatePresence();
	}
}




void DiscordRPC::reloadSettings()
{
	applySettings();
}




void DiscordRPC::setPlaying(bool playing)
{
	if (m_playing == playing)
	{
		return;
	}

	const qint64 now = QDateTime::currentMSecsSinceEpoch();
	if (playing)
	{
		m_playStartMs = now;
		m_frozenPlayMs = 0;
		m_startTimestampMs = now;
	}
	else
	{
		// Freeze {{playTime}} at its value when playback stopped
		m_frozenPlayMs = now - m_playStartMs;
	}
	m_playing = playing;
	updatePresence();
}




void DiscordRPC::setProjectName(const QString& name)
{
	m_projectName = name;
	updatePresence();
}




void DiscordRPC::refresh()
{
	updatePresence();
}




QStringList DiscordRPC::socketCandidates() const
{
	QStringList paths;
#ifdef Q_OS_WIN
	for (int i = 0; i < 10; ++i)
	{
		paths << QStringLiteral("\\\\.\\pipe\\discord-ipc-%1").arg(i);
	}
#else
	QStringList dirs;
	const QString runtime = qEnvironmentVariable("XDG_RUNTIME_DIR");
	if (!runtime.isEmpty())
	{
		dirs << runtime
			// Sandboxed Discord builds keep their socket in a subfolder
			<< runtime + QStringLiteral("/app/com.discordapp.Discord")
			<< runtime + QStringLiteral("/app/com.discordapp.DiscordCanary")
			<< runtime + QStringLiteral("/snap.discord");
	}
	const QString tmp = qEnvironmentVariable("TMPDIR");
	if (!tmp.isEmpty()) { dirs << tmp; }
	dirs << QStringLiteral("/tmp");
	dirs.removeDuplicates();

	// ipc-0 in every folder is tried before ipc-1 and so on
	for (int i = 0; i < 10; ++i)
	{
		for (const QString& dir : dirs)
		{
			paths << QStringLiteral("%1/discord-ipc-%2").arg(dir).arg(i);
		}
	}
#endif
	return paths;
}




QString DiscordRPC::socketPath(int index) const
{
	const QStringList candidates = socketCandidates();
	return candidates.isEmpty() ? QString() : candidates.at(index % candidates.size());
}




QString DiscordRPC::sanitizeField(const QString& text)
{
	// Discord rejects the whole activity when a text field is shorter than
	// 2 or longer than 128 characters, so fix the text up before sending.
	QString result = text.trimmed();
	if (result.size() > 128)
	{
		result = result.left(127) + QChar(0x2026);
	}
	return result;
}




void DiscordRPC::tryConnect()
{
	if (!m_enabled || m_clientId.isEmpty())
	{
		return;
	}

	if (m_socket->state() != QLocalSocket::UnconnectedState)
	{
		return;
	}

	m_ready = false;
	m_readBuffer.clear();
	m_socket->connectToServer(socketPath(m_socketIndex));
}




void DiscordRPC::scheduleReconnect(int delayMs)
{
	if (!m_enabled || m_clientId.isEmpty())
	{
		return;
	}

	if (!m_reconnectTimer->isActive())
	{
		m_reconnectTimer->start(delayMs);
	}
}




void DiscordRPC::onConnected()
{
	m_socketIndex = 0;
	sendHandshake();
}




void DiscordRPC::onDisconnected()
{
	m_ready = false;
	m_readBuffer.clear();
	scheduleReconnect();
}




void DiscordRPC::onSocketError()
{
	m_socket->abort();
	m_ready = false;
	m_readBuffer.clear();

	// Cycle through the possible IPC sockets (and the sandboxed locations) so
	// we also find Discord if it created a socket with a higher index. Walk
	// the candidates quickly and only pause once all of them have failed.
	const int count = std::max<int>(1, socketCandidates().size());
	m_socketIndex = (m_socketIndex + 1) % count;
	const int delay = m_socketIndex == 0 ? 5000 : 100;

	// abort() may already have queued a slower reconnect from onDisconnected()
	m_reconnectTimer->stop();
	scheduleReconnect(delay);
}




void DiscordRPC::sendFrame(quint32 opcode, const QByteArray& payload)
{
	if (m_socket->state() != QLocalSocket::ConnectedState)
	{
		return;
	}

	QByteArray frame;
	{
		QDataStream stream(&frame, QIODevice::WriteOnly);
		stream.setByteOrder(QDataStream::LittleEndian);
		stream << quint32(opcode) << quint32(payload.size());
		stream.writeRawData(payload.constData(), payload.size());
	}

	m_socket->write(frame);
	m_socket->flush();
}




void DiscordRPC::sendHandshake()
{
	QJsonObject handshake;
	handshake.insert("v", 1);
	handshake.insert("client_id", m_clientId);
	m_activeClientId = m_clientId;

	sendFrame(0, QJsonDocument(handshake).toJson(QJsonDocument::Compact));
}




void DiscordRPC::onReadyRead()
{
	m_readBuffer.append(m_socket->readAll());

	while (m_readBuffer.size() >= 8)
	{
		const auto* data = reinterpret_cast<const uchar*>(m_readBuffer.constData());
		const quint32 opcode = qFromLittleEndian<quint32>(data);
		const quint32 length = qFromLittleEndian<quint32>(data + 4);

		if (length > 1024 * 1024)
		{
			// Malformed frame; drop everything and reconnect.
			m_readBuffer.clear();
			m_ready = false;
			m_socket->abort();
			scheduleReconnect();
			return;
		}

		if (m_readBuffer.size() < static_cast<int>(8 + length))
		{
			return;
		}

		const QByteArray payload = m_readBuffer.mid(8, length);
		m_readBuffer.remove(0, 8 + length);

		if (opcode == 3) // PING
		{
			sendFrame(4, payload); // PONG with the same payload
			continue;
		}

		if (opcode == 2) // CLOSE (e.g. invalid client ID)
		{
			m_ready = false;
			m_readBuffer.clear();
			m_socket->abort();
			scheduleReconnect();
			return;
		}

		if (opcode != 1)
		{
			continue;
		}

		const QJsonDocument doc = QJsonDocument::fromJson(payload);
		if (!doc.isObject())
		{
			continue;
		}

		const QJsonObject object = doc.object();
		const QString evt = object.value("evt").toString();
		if (evt == "READY")
		{
			m_ready = true;
			updatePresence();
		}
		else if (evt == "ERROR")
		{
			// A rejected SET_ACTIVITY must not kill the connection: the next
			// update (with different text) can still succeed. Any other error
			// means the session is unusable, so start over.
			if (object.value("cmd").toString() != "SET_ACTIVITY")
			{
				m_ready = false;
				m_readBuffer.clear();
				m_socket->abort();
				scheduleReconnect();
				return;
			}
		}
	}
}




QString DiscordRPC::formatDuration(qint64 milliseconds)
{
	const qint64 totalSeconds = std::max<qint64>(0, milliseconds / 1000);
	const qint64 hours = totalSeconds / 3600;
	const qint64 minutes = (totalSeconds % 3600) / 60;
	const qint64 seconds = totalSeconds % 60;

	if (hours > 0)
	{
		return QStringLiteral("%1:%2:%3")
			.arg(hours)
			.arg(minutes, 2, 10, QLatin1Char('0'))
			.arg(seconds, 2, 10, QLatin1Char('0'));
	}

	return QStringLiteral("%1:%2")
		.arg(minutes)
		.arg(seconds, 2, 10, QLatin1Char('0'));
}




bool DiscordRPC::hasTimePlaceholders() const
{
	static const QStringList tokens = {
		QStringLiteral("{{timeElapsed}}"),
		QStringLiteral("{{playTime}}"),
	};

	for (const QString& token : tokens)
	{
		if (m_details.contains(token) || m_state.contains(token))
		{
			return true;
		}
	}
	return false;
}




QString DiscordRPC::resolvePlaceholders(const QString& text) const
{
	QString result = text;

	const QString project = m_projectName.isEmpty()
		? tr("Untitled project")
		: m_projectName;
	const qint64 now = QDateTime::currentMSecsSinceEpoch();

	// Legacy token kept for configs written by older builds
	result.replace(QStringLiteral("%project%"), project);

	result.replace(QStringLiteral("{{project}}"), project);
	result.replace(QStringLiteral("{{projectName}}"), project);

	result.replace(QStringLiteral("{{timeElapsed}}"),
		formatDuration(now - m_sessionStartMs));
	result.replace(QStringLiteral("{{playTime}}"),
		formatDuration(m_playing ? now - m_playStartMs : m_frozenPlayMs));

	result.replace(QStringLiteral("{{status}}"),
		m_playing ? tr("Playing") : tr("Stopped"));

	result.replace(QStringLiteral("{{version}}"), QStringLiteral(LMMS_VERSION));

	if (Song* song = Engine::getSong())
	{
		result.replace(QStringLiteral("{{bpm}}"),
			QString::number(static_cast<int>(song->getTempo())));
		result.replace(QStringLiteral("{{tempo}}"),
			QString::number(static_cast<int>(song->getTempo())));
		result.replace(QStringLiteral("{{tracks}}"),
			QString::number(static_cast<int>(song->tracks().size())));
	}

	return result;
}




void DiscordRPC::updatePresence()
{
	if (!m_ready)
	{
		return;
	}

	// Discord allows only a handful of SET_ACTIVITY updates per 20 seconds.
	// Coalesce bursts (play/stop/project change) into one trailing update.
	constexpr qint64 MinIntervalMs = 5000;
	const qint64 now = QDateTime::currentMSecsSinceEpoch();
	const qint64 sinceLast = now - m_lastPresenceSentMs;

	if (m_lastPresenceSentMs > 0 && sinceLast < MinIntervalMs)
	{
		if (!m_updateTimer->isActive())
		{
			m_updateTimer->start(static_cast<int>(MinIntervalMs - sinceLast));
		}
		return;
	}

	sendPresence();
}




void DiscordRPC::sendPresence()
{
	if (!m_ready)
	{
		return;
	}

	m_lastPresenceSentMs = QDateTime::currentMSecsSinceEpoch();

	QJsonObject activity;
	// Empty fields are left out entirely; Discord refuses empty strings
	const QString details = sanitizeField(resolvePlaceholders(m_details));
	const QString state = sanitizeField(resolvePlaceholders(m_state));
	if (details.size() >= 2) { activity.insert("details", details); }
	if (state.size() >= 2) { activity.insert("state", state); }

	if (m_showElapsed)
	{
		QJsonObject timestamps;
		timestamps.insert("start", static_cast<double>(m_startTimestampMs));
		activity.insert("timestamps", timestamps);
	}

	if (!m_largeImage.isEmpty())
	{
		QJsonObject assets;
		assets.insert("large_image", m_largeImage);
		assets.insert("large_text", "LM-daw");
		activity.insert("assets", assets);
	}

	QJsonObject args;
	args.insert("pid", static_cast<double>(QCoreApplication::applicationPid()));
	args.insert("activity", activity);

	QJsonObject command;
	command.insert("cmd", "SET_ACTIVITY");
	command.insert("args", args);
	command.insert("nonce", QUuid::createUuid().toString(QUuid::WithoutBraces));

	sendFrame(1, QJsonDocument(command).toJson(QJsonDocument::Compact));
}

} // namespace lmms
