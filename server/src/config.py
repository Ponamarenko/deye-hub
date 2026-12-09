"""Настройки сервера. Значения читаются из переменных окружения и .env."""

from functools import lru_cache

from pydantic_settings import BaseSettings, SettingsConfigDict


class Settings(BaseSettings):
    model_config = SettingsConfigDict(env_file=".env", extra="ignore", case_sensitive=False)

    # Обязательные секреты: без них сервер не стартует.
    admin_api_key: str = ""
    secret_key: str = ""

    # База данных. Пусто = режим без БД (только для локальной проверки).
    database_url: str = ""

    # MQTT (не обязателен для HTTP-приёма).
    mqtt_broker: str = ""
    mqtt_port: int = 1883
    mqtt_username: str = ""
    mqtt_password: str = ""

    # CORS: список источников через запятую.
    cors_origins: str = ""

    host: str = "0.0.0.0"
    port: int = 8000
    debug: bool = False

    max_body_bytes: int = 64 * 1024

    def origins(self) -> list[str]:
        return [o.strip() for o in self.cors_origins.split(",") if o.strip()]

    def check(self) -> None:
        """Проверка обязательных значений. Вызывается при старте."""
        if not self.admin_api_key:
            raise RuntimeError("ADMIN_API_KEY is not set")
        if len(self.admin_api_key) < 16:
            raise RuntimeError("ADMIN_API_KEY is shorter than 16 characters")


@lru_cache
def get_settings() -> Settings:
    return Settings()
