"""
Deye Hub Server - FastAPI приложение для мониторинга инверторов Deye
"""

import asyncio
import logging
import uvicorn
from contextlib import asynccontextmanager

from fastapi import FastAPI, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from fastapi.staticfiles import StaticFiles

from src.api.telemetry import telemetry_router
from src.api.settings import settings_router
from src.api.devices import devices_router
from src.api.ingest import ingest_router
from src.api.admin import admin_router
from src.database.database import Database
from src.mqtt.mqtt_client import MQTTClient
from src.config.config import Settings

# Настройка логирования
logging.basicConfig(
    level=logging.INFO,
    format='%(asctime)s - %(name)s - %(levelname)s - %(message)s'
)
logger = logging.getLogger(__name__)

# Глобальные переменные
db = None
mqtt_client = None

@asynccontextmanager
async def lifespan(app: FastAPI):
    # Запуск при старте
    logger.info("Starting Deye Hub Server...")
    
    # Инициализация базы данных
    global db
    db = Database()
    await db.connect()
    await db.create_tables()
    
    # Инициализация MQTT
    global mqtt_client
    mqtt_client = MQTTClient()
    await mqtt_client.connect()
    
    logger.info("Server started successfully")
    
    yield
    
    # Остановка при завершении
    logger.info("Shutting down Deye Hub Server...")
    if mqtt_client:
        await mqtt_client.disconnect()
    if db:
        await db.disconnect()

# Создание FastAPI приложения
app = FastAPI(
    title="Deye Hub API",
    description="API для мониторинга и управления инверторами Deye",
    version="1.0.0",
    lifespan=lifespan
)

# Настройка CORS
settings = Settings()
app.add_middleware(
    CORSMiddleware,
    allow_origins=settings.cors_origins,
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

# Подключение роутеров
app.include_router(ingest_router, tags=["ingest"])
app.include_router(telemetry_router, prefix="/api/v1", tags=["telemetry"])
app.include_router(settings_router, prefix="/api/v1", tags=["settings"])
app.include_router(devices_router, prefix="/api/v1", tags=["devices"])
app.include_router(admin_router, prefix="/api", tags=["admin"])

# Статические файлы
app.mount("/static", StaticFiles(directory="src/web/static"), name="static")

# Основные эндпоинты
@app.get("/")
async def root():
    return {"message": "Deye Hub API", "version": "1.0.0"}

@app.get("/health")
async def health_check():
    return {
        "status": "healthy",
        "database": db and db.is_connected(),
        "mqtt": mqtt_client and mqtt_client.is_connected()
    }

@app.websocket("/ws/{device_id}")
async def websocket_endpoint(websocket, device_id: str):
    """
    WebSocket для реальных обновлений телеметрии
    """
    try:
        await websocket.accept()
        
        # Подписка на MQTT топики для устройства
        await mqtt_client.subscribe_device_telemetry(device_id, websocket)
        
        # Ожидание сообщений
        while True:
            message = await websocket.receive_text()
            # Обработка сообщений от клиента при необходимости
            
    except Exception as e:
        logger.error(f"WebSocket error for device {device_id}: {e}")
    finally:
        await mqtt_client.unsubscribe_device_telemetry(device_id)

if __name__ == "__main__":
    settings = Settings()
    uvicorn.run(
        "main:app",
        host="0.0.0.0",
        port=8000,
        reload=settings.debug,
        log_level="info"
    )