"""
MQTT клиент для работы с брокером Mosquitto
"""

import asyncio
import json
import logging
import uuid
from typing import Dict, Set, Optional, Callable
from datetime import datetime

import paho.mqtt.client as mqtt

from src.config.config import Settings

logger = logging.getLogger(__name__)


class MQTTClient:
    """MQTT клиент для интеграции с брокером Mosquitto"""

    def __init__(self):
        self.settings = Settings()
        self.client = None
        self.connected = False
        self.subscriptions: Dict[str, Set[Callable]] = {}
        self.websocket_connections: Dict[str, object] = {}

    async def connect(self):
        """Подключение к MQTT брокеру"""
        try:
            self.client = mqtt.Client()

            if self.settings.mqtt_username and self.settings.mqtt_password:
                self.client.username_pw_set(
                    self.settings.mqtt_username,
                    self.settings.mqtt_password
                )

            if self.settings.mqtt_tls:
                pass

            self.client.on_connect = self._on_connect
            self.client.on_message = self._on_message
            self.client.on_disconnect = self._on_disconnect
            self.client.on_publish = self._on_publish

            self.client.connect(
                self.settings.mqtt_broker,
                self.settings.mqtt_port,
                60
            )

            self.client.loop_start()

            await asyncio.sleep(1)

            if self.connected:
                logger.info(f"Connected to MQTT broker at {self.settings.mqtt_broker}:{self.settings.mqtt_port}")
                await self._publish_system_status()
            else:
                raise ConnectionError("Failed to connect to MQTT broker")

        except Exception as e:
            logger.error(f"Failed to connect to MQTT: {e}")
            raise

    async def disconnect(self):
        """Отключение от MQTT брокера"""
        if self.client:
            self.client.loop_stop()
            self.client.disconnect()
            self.connected = False
            logger.info("Disconnected from MQTT broker")

    def is_connected(self):
        """Проверка подключения"""
        return self.connected

    async def publish(self, topic: str, payload: str, qos: int = 0, retain: bool = False):
        """Публикация сообщения в топик"""
        if not self.connected:
            raise ConnectionError("MQTT client not connected")

        try:
            result = self.client.publish(topic, payload, qos, retain)
            result.wait_for_publish(timeout=5)
            logger.debug(f"Published to {topic}: {payload}")
            return True
        except Exception as e:
            logger.error(f"Failed to publish to {topic}: {e}")
            return False

    async def subscribe(self, topic: str, callback: Optional[Callable] = None):
        """Подписка на топик"""
        if not self.connected:
            raise ConnectionError("MQTT client not connected")

        try:
            result = self.client.subscribe(topic)
            if result[0] == mqtt.MQTT_ERR_SUCCESS:
                if callback:
                    if topic not in self.subscriptions:
                        self.subscriptions[topic] = set()
                    self.subscriptions[topic].add(callback)
                logger.info(f"Subscribed to {topic}")
                return True
            else:
                logger.error(f"Failed to subscribe to {topic}: {result[1]}")
                return False
        except Exception as e:
            logger.error(f"Failed to subscribe to {topic}: {e}")
            return False

    async def unsubscribe(self, topic: str):
        """Отписка от топика"""
        if not self.connected:
            return

        try:
            result = self.client.unsubscribe(topic)
            if result[0] == mqtt.MQTT_ERR_SUCCESS:
                if topic in self.subscriptions:
                    del self.subscriptions[topic]
                logger.info(f"Unsubscribed from {topic}")
                return True
            else:
                logger.error(f"Failed to unsubscribe from {topic}: {result[1]}")
                return False
        except Exception as e:
            logger.error(f"Failed to unsubscribe from {topic}: {e}")
            return False

    async def subscribe_device_telemetry(self, device_id: str, websocket):
        """Подписка на телеметрию устройства для WebSocket"""
        topic = f"deye/{device_id}/telemetry"
        self.websocket_connections[device_id] = websocket
        await self.subscribe(topic)

    async def unsubscribe_device_telemetry(self, device_id: str):
        """Отписка от телеметрии устройства"""
        topic = f"deye/{device_id}/telemetry"
        if device_id in self.websocket_connections:
            del self.websocket_connections[device_id]
        await self.unsubscribe(topic)

    async def publish_device_command(self, device_id: str, command: str, params: dict = None, cmd_id: str = None):
        """Публикация команды устройству"""
        if not cmd_id:
            cmd_id = uuid.uuid4().hex[:8]
        topic = f"deye/{device_id}/cmd"
        payload = {
            "cmd_id": cmd_id,
            "command": command,
            "params": params or {},
            "ts": int(datetime.utcnow().timestamp()),
            "timestamp": datetime.utcnow().isoformat()
        }

        await self.publish(topic, json.dumps(payload))
        return cmd_id

    async def publish_device_status(self, device_id: str, status: dict):
        """Публикация статуса устройства"""
        topic = f"deye/{device_id}/status"
        payload = json.dumps(status)
        await self.publish(topic, payload, retain=True)

    async def publish_device_telemetry(self, device_id: str, telemetry: dict):
        """Публикация телеметрии устройства"""
        topic = f"deye/{device_id}/telemetry"
        payload = json.dumps(telemetry)
        await self.publish(topic, payload)

    async def publish_device_settings(self, device_id: str, settings: dict):
        """Публикация настроек устройства"""
        topic = f"deye/{device_id}/settings"
        payload = json.dumps(settings)
        await self.publish(topic, payload, retain=True)

    def _on_connect(self, client, userdata, flags, rc):
        """Обработчик подключения"""
        if rc == 0:
            self.connected = True
            logger.info("MQTT client connected successfully")

            client.subscribe("deye/+/cmd")
            client.subscribe("deye/+/cmd_ack")
            client.subscribe("deye/+/config")
            client.subscribe("deye/+/status")
        else:
            self.connected = False
            logger.error(f"MQTT connection failed with code {rc}")

    def _on_message(self, client, userdata, msg):
        """Обработчик входящих сообщений"""
        try:
            topic = msg.topic
            payload = msg.payload.decode('utf-8')

            logger.debug(f"Received message from {topic}: {payload}")

            if topic.endswith('/telemetry'):
                asyncio.create_task(self._handle_telemetry_message(topic, payload))
            elif topic.endswith('/status'):
                asyncio.create_task(self._handle_status_message(topic, payload))
            elif topic.endswith('/cmd'):
                asyncio.create_task(self._handle_command_message(topic, payload))
            elif topic.endswith('/cmd_ack'):
                asyncio.create_task(self._handle_command_ack(topic, payload))
            elif topic.endswith('/config'):
                asyncio.create_task(self._handle_config_message(topic, payload))

            if topic in self.subscriptions:
                for callback in self.subscriptions[topic]:
                    try:
                        callback(topic, payload)
                    except Exception as e:
                        logger.error(f"Error in callback for {topic}: {e}")

        except Exception as e:
            logger.error(f"Error processing MQTT message: {e}")

    def _on_disconnect(self, client, userdata, rc):
        """Обработчик отключения"""
        self.connected = False
        logger.warning(f"MQTT client disconnected with code {rc}")

        if rc != 0:
            logger.info("Attempting to reconnect to MQTT broker...")
            asyncio.create_task(self._reconnect())

    def _on_publish(self, client, userdata, mid):
        """Обработчик публикации"""
        logger.debug(f"Message {mid} published successfully")

    async def _handle_telemetry_message(self, topic: str, payload: str):
        """Обработка сообщения телеметрии"""
        try:
            telemetry_data = json.loads(payload)
            device_id = topic.split('/')[1]

            from src.database.database import Database
            db = Database()
            await db.connect()
            try:
                await db.save_telemetry(device_id, telemetry_data)
            finally:
                await db.disconnect()

            if device_id in self.websocket_connections:
                websocket = self.websocket_connections[device_id]
                try:
                    await websocket.send_text(payload)
                except Exception as e:
                    logger.error(f"Failed to send telemetry to WebSocket: {e}")
                    if device_id in self.websocket_connections:
                        del self.websocket_connections[device_id]

        except Exception as e:
            logger.error(f"Error handling telemetry message: {e}")

    async def _handle_status_message(self, topic: str, payload: str):
        """Обработка сообщения статуса"""
        try:
            status_data = json.loads(payload)
            device_id = topic.split('/')[1]
            logger.debug(f"Status for {device_id}: {status_data}")
        except Exception as e:
            logger.error(f"Error handling status message: {e}")

    async def _handle_command_message(self, topic: str, payload: str):
        """Обработка команды устройства"""
        try:
            command_data = json.loads(payload)
            device_id = topic.split('/')[1]

            command = command_data.get('command')
            params = command_data.get('params', {})

            logger.info(f"Command received for {device_id}: {command} with params: {params}")

        except Exception as e:
            logger.error(f"Error handling command message: {e}")

    async def _handle_command_ack(self, topic: str, payload: str):
        """Обработка подтверждения команды от устройства"""
        try:
            ack = json.loads(payload)
            device_id = topic.split('/')[1]
            cmd_id = ack.get("cmd_id")
            if not cmd_id:
                return
            status = ack.get("status", "failed")
            if status in (True, "ok", "applied", "success"):
                status = "applied"
            error = ack.get("error")
            addr = ack.get("addr")
            value = ack.get("value")

            from src.database.database import Database
            db = Database()
            await db.connect()
            try:
                await db.update_command_status(cmd_id, status, error, addr, value)
            finally:
                await db.disconnect()

            logger.info(f"Command ack {cmd_id} for {device_id}: {status} {error or ''}")
        except Exception as e:
            logger.error(f"Error handling command ack: {e}")

    async def _handle_config_message(self, topic: str, payload: str):
        """Обработка сообщения конфигурации"""
        try:
            config_data = json.loads(payload)
            device_id = topic.split('/')[1]
            logger.debug(f"Config for {device_id}: {config_data}")
        except Exception as e:
            logger.error(f"Error handling config message: {e}")

    async def _publish_system_status(self):
        """Публикация системного статуса"""
        system_status = {
            "server": "deye-hub",
            "version": "1.0.0",
            "timestamp": datetime.utcnow().isoformat(),
            "status": "running"
        }

        await self.publish("deye/system/status", json.dumps(system_status), retain=True)

    async def _reconnect(self):
        """Переподключение к MQTT брокеру"""
        try:
            await asyncio.sleep(5)
            await self.connect()
        except Exception as e:
            logger.error(f"Failed to reconnect to MQTT: {e}")
            asyncio.create_task(self._reconnect())
