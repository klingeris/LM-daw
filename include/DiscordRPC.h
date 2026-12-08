/*
 * DiscordRPC.h - minimal Discord Rich Presence integration
 *
 * This file is part of LM-daw
 *
 * LM-daw is free software; you can redistribute it and/or modify it under the
 * terms of the GNU General Public License as published by the Free Software
 * Foundation; either version 2 of the License, or (at your option) any later
 * version.
 */

#ifndef LMMS_DISCORD_RPC_H
#define LMMS_DISCORD_RPC_H

#include <QObject>
#include <QString>
#include <QStringList>

class QLocalSocket;
class QTimer;

namespace lmms
{

//! @brief Minimal Discord Rich Presence client.
//!
//! Talks to the local Discord IPC socket directly, so no external dependency
//! is required. Settings are read from ConfigManager and can be edited in the
//! Settings dialog.
class DiscordRPC : public QObject
{
	Q_OBJECT

public:
	explicit DiscordRPC(QObject* parent = nullptr);
	~DiscordRPC() override;

	static DiscordRPC* instance();

	//! @brief Built-in application ID owned by LM-daw.
	//!
	//! Discord requires every Rich Presence client to identify itself with an
	//! application ID. This one belongs to LM-daw, so users do not have to
	//! create their own Discord application. The Settings field is only an
	//! optional override for forks/custom builds.
	static QString defaultClientId();

	//! @brief Re-read the configuration and (re)connect if needed
	void reloadSettings();

	//! @brief Update the presence to reflect whether the song is playing
	void setPlaying(bool playing);

	//! @brief Update the project name shown in the presence
	void setProjectName(const QString& name);

	//! @brief Re-send the presence with current song values (BPM, track count...)
	void refresh();

private slots:
	void onConnected();
	void onDisconnected();
	void onReadyRead();
	void onSocketError();
	void tryConnect();

private:
	void applySettings();
	void scheduleReconnect(int delayMs = 10000);
	void sendFrame(quint32 opcode, const QByteArray& payload);
	void sendHandshake();
	void updatePresence();
	void sendPresence();
	bool hasTimePlaceholders() const;
	QString socketPath(int index) const;
	QStringList socketCandidates() const;
	static QString sanitizeField(const QString& text);
	QString resolvePlaceholders(const QString& text) const;
	static QString formatDuration(qint64 milliseconds);

	static DiscordRPC* s_instance;

	QLocalSocket* m_socket = nullptr;
	QTimer* m_reconnectTimer = nullptr;
	QTimer* m_refreshTimer = nullptr;
	QTimer* m_updateTimer = nullptr;
	QByteArray m_readBuffer;

	bool m_enabled = false;
	bool m_ready = false;
	bool m_playing = false;
	bool m_showElapsed = true;
	int m_socketIndex = 0;

	QString m_clientId;
	//! Client ID that was used for the handshake of the current connection
	QString m_activeClientId;
	QString m_details;
	QString m_state;
	QString m_largeImage;
	QString m_projectName;

	//! Start of the activity timer shown by Discord itself
	qint64 m_startTimestampMs = 0;
	//! When this LM-daw session started (used by {{timeElapsed}})
	qint64 m_sessionStartMs = 0;
	//! When playback started (used by {{playTime}})
	qint64 m_playStartMs = 0;
	//! Playback time accumulated before the current stop/pause
	qint64 m_frozenPlayMs = 0;
	//! Last time a SET_ACTIVITY frame was sent, for rate limiting
	qint64 m_lastPresenceSentMs = 0;
};

} // namespace lmms

#endif // LMMS_DISCORD_RPC_H
