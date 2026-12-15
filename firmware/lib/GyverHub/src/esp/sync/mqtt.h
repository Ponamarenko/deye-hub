#pragma once
#include <Arduino.h>
#include <StringUtils.h>

#include "hub_macro.hpp"

#ifdef GH_ESP_BUILD
#include <PubSubClient.h>
#include <WiFiClient.h>
#include <WiFiClientSecure.h>
#include <LittleFS.h>

#include "core/core_class.h"
#include "core/hooks.h"
#include "core/hub_class.h"
#include "core/types.h"

namespace ghc {

class HubMQTT : public gh::Bridge {
    friend class HubCore;
    friend class ::GyverHub;

   public:
    // Native GyverHub config: plain TCP (WiFiClient). TLS mode is 0.
    void config(const char* host, uint16_t port, const String& login = "", const String& pass = "", uint8_t qos = 0, bool ret = 0) {
        if (!host) return;
        mq_host = host;
        mq_port = port;
        mq_tls_mode = 0;
        mq_clientid = "";
        mqtt.setClient(mclient);
        mqtt.setServer(mq_host.c_str(), port);
        _config(login, pass, qos, ret);
    }

    void config(const __FlashStringHelper* host, uint16_t port, const String& login = "", const String& pass = "", uint8_t qos = 0, bool ret = 0) {
        if (!host) return;
        mq_host = String(host);
        mq_port = port;
        mq_tls_mode = 0;
        mq_clientid = "";
        mqtt.setClient(mclient);
        mqtt.setServer(mq_host.c_str(), port);
        _config(login, pass, qos, ret);
    }

    void config(IPAddress ip, uint16_t port, const String& login = "", const String& pass = "", uint8_t qos = 0, bool ret = 0) {
        mq_host = ip.toString();
        mq_port = port;
        mq_tls_mode = 0;
        mq_clientid = "";
        mqtt.setClient(mclient);
        mqtt.setServer(ip, port);
        _config(login, pass, qos, ret);
    }

    // ---- Deye Hub v2 patch: secure MQTT ------------------------------------
    // mode 0: WiFiClient plain TCP (typically port 1883)
    // mode 1: WiFiClientSecure with setInsecure() (EMQX/HiveMQ/Flespi, port 8883)
    // mode 2: WiFiClientSecure with root CA loaded from /ca.pem in LittleFS
    // clientId: fixed MQTT client id from settings; empty => generated hub_xxxx
    void configSecure(const String& host, uint16_t port, const String& login, const String& pass,
                      uint8_t mode, const String& clientId, uint8_t qos = 0, bool ret = 0) {
        if (host.isEmpty()) return;
        if (mqtt.connected()) mqtt.disconnect();  // release old client before switching WiFiClient/WiFiClientSecure
        mq_host = host;
        mq_port = port;
        mq_tls_mode = mode > 2 ? 2 : mode;
        mq_clientid = clientId;
        mq_tls_error = "";

        if (mq_tls_mode == 0) {
            mqtt.setClient(mclient);
        } else {
            msclient.stop();
            if (mq_tls_mode == 1) {
                msclient.setInsecure();
            } else {
                mq_tls_error = loadCA();
                if (mq_tls_error.length()) {
                    // CA missing/invalid: TLS mode 2 cannot connect. Keep the flag so
                    // the UI status widget can explain why.
                    mqtt.setClient(msclient);
                    _config(login, pass, qos, ret);
                    return;
                }
            }
            mqtt.setClient(msclient);
        }
        mqtt.setServer(mq_host.c_str(), port);
        _config(login, pass, qos, ret);
    }

    // PubSubClient state (mirrors MQTT_* codes) and human-readable last error.
    int state() { return mqtt.state(); }
    String lastError() {
        String out = decodeMqttState(mqtt.state());
        if (mq_tls_error.length()) { out += "; TLS: "; out += mq_tls_error; }
        return out;
    }

    static const char* decodeMqttState(int code) {
        switch (code) {
            case -4: return "timeout (no broker reply)";
            case -3: return "connection lost";
            case -2: return "connect failed (host/port/TLS)";
            case -1: return "disconnected";
            case  0: return "connected";
            case  1: return "bad protocol version";
            case  2: return "bad client ID rejected";
            case  3: return "broker unavailable";
            case  4: return "bad credentials (login/password)";
            case  5: return "not authorized (ACL/token)";
            default: return "unknown error";
        }
    }

    // MQTT подключен
    bool online() { return mqtt.connected(); }

    // ======================= PRIVATE =======================
   private:
    HubMQTT() {
        mqtt.setClient(mclient);
        mqtt.setBufferSize(GH_UPL_CHUNK_SIZE);
    }

    void begin() {
        mqtt.setCallback([this](char* topic, uint8_t* data, uint16_t len) {
            uint16_t tlen = strlen(topic);
            char topic_buf[tlen + 1];
            memcpy(topic_buf, topic, tlen);
            topic_buf[tlen] = 0;

            char data_buf[len + 1];
            memcpy(data_buf, data, len);
            data_buf[len] = 0;

            parse(GHTXT(topic_buf, tlen), GHTXT(data_buf, len));
        });
    }

    void end() { mqtt.disconnect(); }

    void setup(void* hub, ParseHook hook, char* id, String* prefix) {
        gh::Bridge::config(hub, gh::Connection::MQTT, hook);
        this->id = id;
        this->prefix = prefix;
    }

    void tick() {
        if (mq_configured) {
            if (!mqtt.connected() && (!mqtt_tmr || millis() - mqtt_tmr > GH_MQTT_RECONNECT)) {
                mqtt_tmr = millis();
                _connect();
            }
            mqtt.loop();
        }
    }

    void send(gh::BridgeData& data) {
        if (!mqtt.connected()) return;
        mqtt.beginPublish(data.topic.c_str(), data.text.length(), ret);
        mqtt.print(data.text);
        mqtt.endPublish();
    }

    // Load root CA from LittleFS (/ca.pem). Returns empty string on success.
    String loadCA() {
        if (!LittleFS.exists("/ca.pem")) return String("/ca.pem missing (upload via file manager)");
        File f = LittleFS.open("/ca.pem", "r");
        if (!f) return String("/ca.pem open failed");
        size_t len = f.size();
        if (len == 0 || len > 8192) { f.close(); return String("/ca.pem bad size"); }
        bool ok = msclient.loadCACert(f, len);
        f.close();
        if (!ok) return String("loadCACert failed (invalid PEM)");
        return String();
    }

    // ======================= PRIVATE =======================
    PubSubClient mqtt;
    WiFiClient mclient;
    WiFiClientSecure msclient;
    bool mq_configured = false;
    uint32_t mqtt_tmr = 0;
    uint8_t qos = 0;
    bool ret = 0;
    String mq_host;
    uint16_t mq_port = 1883;
    String mq_login;
    String mq_pass;
    String mq_clientid;
    uint8_t mq_tls_mode = 0;
    String mq_tls_error;

    char* id;
    String* prefix;

    void _connect() {
        if (mq_tls_mode == 2 && mq_tls_error.length()) return;  // CA missing/invalid: do not attempt TLS handshake
        String m_id = mq_clientid.length() ? mq_clientid : String("hub_" + String(random(0xffffff), HEX));
        bool ok = 0;

        String status(*prefix);
        status += F("/hub/");
        status += id;
        status += F("/status");

        String offline(F("offline"));

        if (mq_login.length()) ok = mqtt.connect(m_id.c_str(), mq_login.c_str(), mq_pass.c_str(), status.c_str(), qos, ret, offline.c_str());
        else ok = mqtt.connect(m_id.c_str(), status.c_str(), qos, ret, offline.c_str());

        if (ok) {
            mq_tls_error = "";
            String online(F("online"));
            mqtt.publish(status.c_str(), online.c_str());

            String sub_topic(*prefix);
            mqtt.subscribe(sub_topic.c_str(), qos);

            sub_topic += '/';
            sub_topic += id;
            sub_topic += "/#";
            mqtt.subscribe(sub_topic.c_str(), qos);
        }
    }
    void _config(const String& login, const String& pass, uint8_t nqos, bool nret) {
        qos = nqos;
        ret = nret;
        mq_login = login;
        mq_pass = pass;
        mq_configured = true;
        mqtt_tmr = 0;
    }
};

}  // namespace ghc

#endif
