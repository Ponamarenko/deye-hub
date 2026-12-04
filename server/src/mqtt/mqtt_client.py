"""
MQTT клиент для работы с брокером Mosquitto
"""

import asyncio
import json
import logging
from typing import Dict, Set, Optional, Callable
import paho.mqtt.client as mqtt
from datetime import datetime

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
            # Создание MQTT клиента
            self.client = mqtt.Client()
            
            # Настройка аутентификации
            if self.settings.mqtt_username and self.settings.mqtt_password:
                self.client.username_pw_set(
                    self.settings.mqtt_username,
                    self.settings.mqtt_password
                )
            
            # Настройка TLS если включен
            if self.settings.mqtt_tls:
                # TODO: Настройка SSL/TLS сертификатов
                pass
            
            # Настройка обратных вызовов
            self.client.on_connect = self._on_connect
            self.client.on_message = self._on_message
            self.client.on_disconnect = self._on_disconnect
            self.client.on_publish = self._on_publish
            
            # Подключение к брокеру
            self.client.connect(
                self.settings.mqtt_broker,
                self.settings.mqtt_port,
                60
            )
            
            # Запуск цикла MQTT в отдельном потоке
            self.client.loop_start()
            
            # Ожидание подключения
            await asyncio.sleep(1)
            
            if self.connected:
                logger.info(f"Connected to MQTT broker at {self.settings.mqtt_broker}:{self.settings.mqtt_port}")
                
                # Публикация системных сообщений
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
    
    async def publish_device_command(self, device_id: str, command: str, params: dict = None):
    """Публикация команды устройству"""
    topic = f"deye/{device_id}/cmd"
    payload = {
        "command": command,
        "params": params or {},
        "timestamp": datetime.utcnow().isoformat()
    }
    
    await self.publish(topic, json.dumps(payload))
    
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
        
        # Подписка на системные топики
        client.subscribe("deye/+/cmd")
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
            
            # Обработка сообщений телеметрии
            if topic.endswith('/telemetry'):
                await self._handle_telemetry_message(topic, payload)
            elif topic.endswith('/status'):
                await self._handle_status_message(topic, payload)
            elif topic.endswith('/cmd'):
                await self._handle_command_message(topic, payload)
            elif topic.endswith('/config'):
                await self._handle_config_message(topic, payload)
            
            # Вызов пользовательских обработчиков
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
        
        # Попытка переподключения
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
            
            # Сохранение в базу данных
            from src.database.database import Database
            db = Database()
            if db.is_connected():
                await db.save_telemetry(device_id, telemetry_data)
            
            # Отправка через WebSocket
            if device_id in self.websocket_connections:
                websocket = self.websocket_connections[device_id]
                try:
                    await websocket.send_text(payload)
                except Exception as e:
                    logger.error(f"Failed to send telemetry to WebSocket: {e}")
                    # Удаление мертвого соединения
                    del self.websocket_connections[device_id]
                    
        except Exception as e:
            logger.error(f"Error handling telemetry message: {e}")
    
    async def _handle_status_message(self, topic: str, payload: str):
    """Обработка сообщения статуса"""
        try:
            status_data = json.loads(payload)
            device_id = topic.split('/')[1]
            
            # Обновление статуса устройства в базе данных
            # TODO: Реализация обновления статуса
            
        except Exception as e:
            logger.error(f"Error handling status message: {e}")
    
    async def _handle_command_message(self, topic: str, payload: str):
    """Обработка команды устройства"""
        try:
            command_data = json.loads(payload)
            device_id = topic.split('/')[1]
            
            # Обработка команды
            command = command_data.get('command')
            params = command_data.get('params', {})
            
            logger.info(f"Command received for {device_id}: {command} with params: {params}")
            
            # Отправка подтверждения
            response = {
                "status": "received",
                "command": command,
                "timestamp": datetime.utcnow().isoformat()
            }
            await self.publish_device_status(device_id, response)
            
        except Exception as e:
            logger.error(f"Error handling command message: {e}")
    
    async def _handle_config_message(self, topic: str, payload: str):
    """Обработка сообщения конфигурации"""
        try:
            config_data = json.loads(payload)
            device_id = topic.split('/')[1]
            
            # Обновление конфигурации устройства
            # TODO: Реализация обновления конфигурации
            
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
            await asyncio.sleep(5)  # Ожидание перед переподключением
            await self.connect()
        except Exception as e:
            logger.error(f"Failed to reconnect to MQTT: {e}")
            # Повторная попытка через 30 секунд
            asyncio.create_task(self._reconnect())