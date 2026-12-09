"""FastAPI-приложение Deye Hub."""

import logging
from contextlib import asynccontextmanager
from pathlib import Path

import uvicorn
from fastapi import FastAPI, Request, WebSocket, WebSocketDisconnect
from fastapi.middleware.cors import CORSMiddleware
from fastapi.responses import JSONResponse
from fastapi.staticfiles import StaticFiles

from src.api.admin import admin_router
from src.api.ingest import ingest_router
from src.api.telemetry import telemetry_router
from src.config import Settings, get_settings
from src.database import Repository
from src.security import admin_key_ok, hash_token

logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s - %(name)s - %(levelname)s - %(message)s",
)
logger = logging.getLogger(__name__)

OPEN_PATHS = {"/health", "/api/v1/ingest", "/", "/docs", "/openapi.json", "/redoc"}


def create_app(settings: Settings | None = None, repo: Repository | None = None) -> FastAPI:
    cfg = settings or get_settings()

    @asynccontextmanager
    async def lifespan(app: FastAPI):
        cfg.check()
        app.state.settings = cfg
        app.state.repo = repo

        if app.state.repo is None and cfg.database_url:
            app.state.repo = Repository(cfg.database_url)
            await app.state.repo.connect()
            logger.info("database connected")

        logger.info("server started")
        yield

        if app.state.repo is not None and repo is None:
            await app.state.repo.close()
        logger.info("server stopped")

    app = FastAPI(title="Deye Hub API", version="1.0.0", lifespan=lifespan)
    app.state.settings = cfg
    app.state.repo = repo

    origins = cfg.origins()
    if origins:
        app.add_middleware(
            CORSMiddleware,
            allow_origins=origins,
            allow_credentials="*" not in origins,
            allow_methods=["GET", "POST", "PUT", "DELETE"],
            allow_headers=["Authorization", "Content-Type", "X-Admin-Key", "X-Device-Id"],
        )

    @app.middleware("http")
    async def require_auth(request: Request, call_next):
        path = request.url.path
        if not path.startswith("/api") and not path.startswith("/ws"):
            return await call_next(request)
        if path in OPEN_PATHS or path.startswith("/api/admin"):
            return await call_next(request)

        state = request.app.state
        if admin_key_ok(request.headers.get("x-admin-key"), state.settings.admin_api_key):
            return await call_next(request)

        auth = request.headers.get("authorization", "")
        if state.repo is not None and auth.lower().startswith("bearer "):
            token = auth.split(None, 1)[1].strip()
            device = await state.repo.find_device_by_token_hash(hash_token(token))
            if device and not device.get("disabled"):
                return await call_next(request)

        return JSONResponse(status_code=401, content={"detail": "authentication required"})

    app.include_router(ingest_router, prefix="/api/v1", tags=["ingest"])
    app.include_router(admin_router, prefix="/api", tags=["admin"])
    app.include_router(telemetry_router, prefix="/api/v1", tags=["telemetry"])

    static_dir = Path(__file__).resolve().parent / "web" / "static"
    if static_dir.is_dir():
        app.mount("/static", StaticFiles(directory=str(static_dir)), name="static")

    @app.get("/")
    async def root():
        return {"message": "Deye Hub API", "version": "1.0.0"}

    @app.get("/health")
    async def health():
        connected = getattr(app.state.repo, "pool", None) is not None
        return {"status": "healthy", "database": connected}

    @app.websocket("/ws/{device_id}")
    async def websocket_endpoint(websocket: WebSocket, device_id: str):
        state = websocket.app.state
        if not admin_key_ok(websocket.headers.get("x-admin-key"), state.settings.admin_api_key):
            await websocket.close(code=1008)
            return
        await websocket.accept()
        try:
            while True:
                await websocket.receive_text()
        except WebSocketDisconnect:
            logger.info("websocket closed: %s", device_id)

    return app


app = create_app()

if __name__ == "__main__":
    settings = get_settings()
    uvicorn.run("src.main:app", host=settings.host, port=settings.port)
