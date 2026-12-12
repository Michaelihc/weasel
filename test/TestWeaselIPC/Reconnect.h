#pragma once
#include <PipeChannel.h>
#include <thread>

// Use a private pipe so this test never touches the user's input session.
inline int TestPipeReconnect() {
  const auto name = LR"(\\.\pipe\WeaselReconnectTest-)" +
                    std::to_wstring(GetCurrentProcessId());
  weasel::PipeChannel<DWORD> client{std::wstring(name)};
  DWORD request = 42;
  auto unavailable = [&]() {
    try {
      client.Transact(request);
      return false;
    } catch (DWORD) {
      return !client.Connected();
    }
  };
  client << L"discard";
  if (!unavailable())
    return 1;
  HANDLE server = CreateNamedPipeW(
      name.c_str(), PIPE_ACCESS_DUPLEX, PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE,
      1, 4096, 4096, 0, nullptr);
  if (server == INVALID_HANDLE_VALUE)
    return 2;
  if (!client.Connect() || !DisconnectNamedPipe(server)) {
    CloseHandle(server);
    return 3;
  }
  // Force a write on a disconnected handle, then verify the replacement
  // connection receives precisely one request, including its original body.
  bool received = false;
  std::thread peer([&]() {
    if (!ConnectNamedPipe(server, nullptr) && GetLastError() != ERROR_PIPE_CONNECTED)
      return;
    DWORD bytes = 0, reply = 17;
    char packet[128]{};
    const wchar_t expected[] = L"hello";
    received = ReadFile(server, packet, sizeof(packet), &bytes, nullptr) &&
               bytes == sizeof(request) + sizeof(expected) - sizeof(wchar_t) &&
               !memcmp(packet, &request, sizeof(request)) &&
               !memcmp(packet + sizeof(request), expected,
                       sizeof(expected) - sizeof(wchar_t));
    WriteFile(server, &reply, sizeof(reply), &bytes, nullptr);
  });
  bool replied = false;
  try {
    client << L"hello";
    replied = client.Transact(request) == 17;
  } catch (DWORD) {
    CancelSynchronousIo(peer.native_handle());
  }
  peer.join();
  CloseHandle(server);
  if (!received || !replied || !unavailable())
    return 4;
  return 0;
}
