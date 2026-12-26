"""
Конфигурация приложения
"""

from pydantic_settings import BaseSettings
from typing import Optional


class Settings(BaseSettings):
    # Database
    database_url: str = "postgresql://deye_user:deye_password@localhost:5432/deye_hub"
    
    # MQTT
    mqtt_broker: str = "localhost"
    mqtt_port: int = 1883
    mqtt_username: Optional[str] = None
    mqtt_password: Optional[str] = None
    mqtt_tls: bool = True
    
    # Server
    host: str = "0.0.0.0"
    port: int = 8000
    debug: bool = False
    
    # Security
    secret_key: str = "your-secret-key-change-in-production"
    algorithm: str = "HS256"
    access_token_expire_minutes: int = 30
    
    # Data retention
    telemetry_retention_days: int = 365
    offline_buffer_size: int = 1000
    
    # CORS
    cors_origins: list[str] = ["*"]
    
    # Admin API
    admin_api_key: str = ""
    
    class Config:
        env_file = ".env"
        case_sensitive = False
    
    def __init__(self, **kwargs):
        super().__init__(**kwargs)
        # Загрузка из .env файла если существует
        try:
            import os
            if os.path.exists(".env"):
                from dotenv import load_dotenv
                load_dotenv()
        except ImportError:
            pass