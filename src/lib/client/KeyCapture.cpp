/*
 * Swerve -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Swerve Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "client/KeyCapture.h"

#include "base/Event.h"
#include "base/IEventQueue.h"
#include "base/Log.h"
#include "client/ServerProxy1_9.h"
#include "deskflow/AppUtil.h"
#include "deskflow/CaptureGate.h"
#include "deskflow/IKeyState.h"

namespace {

// how often to look for keys that have to be let go of on the server
const double kReleaseInterval = 0.5;

const IKeyState::KeyInfo &keyInfo(const Event &event)
{
  return *static_cast<const IKeyState::KeyInfo *>(event.getData());
}

} // namespace

std::unique_ptr<KeyCapture>
KeyCapture::start(CaptureGate *gate, ServerProxy *server, bool encrypted, void *keyTarget, IEventQueue *events)
{
  auto *proxy = dynamic_cast<ServerProxy1_9 *>(server);
  if (gate == nullptr || proxy == nullptr) {
    return nullptr;
  }
  if (!encrypted) {
    LOG_WARN("this computer's keyboard stays on this computer: turn on TLS here and on the server to share it");
    return nullptr;
  }
  return std::make_unique<KeyCapture>(*gate, *proxy, keyTarget, events);
}

KeyCapture::KeyCapture(CaptureGate &gate, ServerProxy1_9 &server, void *keyTarget, IEventQueue *events)
    : m_gate(gate),
      m_server(server),
      m_keyTarget(keyTarget),
      m_events(events)
{
  m_events->addHandler(EventTypes::KeyStateKeyDown, m_keyTarget, [this](const auto &e) {
    const auto &key = keyInfo(e);
    m_server.sendKeyDown(key.m_key, key.m_mask, key.m_button, AppUtil::instance().getCurrentLanguageCode());
  });
  m_events->addHandler(EventTypes::KeyStateKeyRepeat, m_keyTarget, [this](const auto &e) {
    const auto &key = keyInfo(e);
    m_server.sendKeyRepeat(
        key.m_key, key.m_mask, key.m_count, key.m_button, AppUtil::instance().getCurrentLanguageCode()
    );
  });
  m_events->addHandler(EventTypes::KeyStateKeyUp, m_keyTarget, [this](const auto &e) {
    const auto &key = keyInfo(e);
    m_server.sendKeyUp(key.m_key, key.m_mask, key.m_button);
  });

  m_releaseTimer = m_events->newTimer(kReleaseInterval, nullptr);
  m_events->addHandler(EventTypes::Timer, m_releaseTimer, [this](const auto &) { sendReleases(); });

  m_server.setContactHandler([this] { m_gate.heardFromServer(CaptureGate::clock()); });
  m_gate.heardFromServer(CaptureGate::clock());
  m_gate.setConnected(true);
}

KeyCapture::~KeyCapture()
{
  m_gate.setConnected(false);
  m_server.setContactHandler(nullptr);

  m_events->removeHandler(EventTypes::Timer, m_releaseTimer);
  m_events->deleteTimer(m_releaseTimer);
  m_events->removeHandler(EventTypes::KeyStateKeyDown, m_keyTarget);
  m_events->removeHandler(EventTypes::KeyStateKeyRepeat, m_keyTarget);
  m_events->removeHandler(EventTypes::KeyStateKeyUp, m_keyTarget);
}

void KeyCapture::sendReleases()
{
  for (const auto button : m_gate.takeReleases(CaptureGate::clock())) {
    m_server.sendKeyUp(kKeyNone, 0, button);
  }
}
