import pathlib

p = pathlib.Path("/root/.config/openchamber/chats/2026-12-04/session-1796394371728-9gckkdveqjb/deye-hub/firmware/src/wifi/FallbackAp.h")
t = p.read_text()

old = '''  bool isActive() const { return active; }
  String getSsid() const { return ssid; }
  String statusJson() const;

  private:
'''

new = '''  bool isActive() const { return active; }
  String getSsid() const { return ssid; }
  String statusJson() const;

  void start();
  void stop();

  private:
'''

if old in t:
    t = t.replace(old, new, 1)
    p.write_text(t)
    print("Fixed!")
else:
    print("Pattern not found")
    print(repr(a))
