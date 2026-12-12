#pragma once
#include <ResponseParser.h>
#include <functional>

namespace weasel {

template <typename T>
bool TryDeserialize(const std::wstring& value, T& target) {
  // Decoding runs on the host's input thread. A truncated or older reply
  // must neither block that thread nor leave a partially updated UI.
  try {
    std::wistringstream stream(value);
    boost::archive::text_wiarchive archive(stream);
    T decoded{};
    archive >> decoded;
    target = std::move(decoded);
    return true;
  } catch (const std::exception&) {
    return false;
  }
}

class Deserializer {
 public:
  typedef std::vector<std::wstring> KeyType;
  typedef std::shared_ptr<Deserializer> Ptr;
  typedef std::function<Ptr(ResponseParser* pTarget)> Factory;

  Deserializer(ResponseParser* pTarget) : m_pTarget(pTarget) {}
  virtual ~Deserializer() {}
  virtual void Store(KeyType const& key, std::wstring const& value) {}

  static void Initialize(ResponseParser* pTarget);
  static void Define(std::wstring const& action, Factory factory);
  static bool Require(std::wstring const& action, ResponseParser* pTarget);

 protected:
  ResponseParser* m_pTarget;

 private:
  static std::map<std::wstring, Factory> s_factories;
};

}  // namespace weasel
