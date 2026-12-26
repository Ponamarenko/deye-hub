"""
API для работы с телеметрией
"""

from fastapi import APIRouter, HTTPException, Query, Depends
from typing import List, Optional
from datetime import datetime, timezone, timedelta
import logging

from src.database.database import Database, Telemetry

logger = logging.getLogger(__name__)
telemetry_router = APIRouter()


@telemetry_router.get("/telemetry/{device_id}")
async def get_device_telemetry(
    device_id: str,
    start_time: Optional[datetime] = Query(None, description="Start time (ISO format)"),
    end_time: Optional[datetime] = Query(None, description="End time (ISO format)"),
    limit: int = Query(100, ge=1, le=10000, description="Maximum number of records"),
    db: Database = Depends(lambda: Database())
):
    """
    Получение телеметрии для устройства
    """
    try:
        # Установка временных границ если не указаны
        if not end_time:
            end_time = datetime.now(timezone.utc)
        if not start_time:
            start_time = end_time - timedelta(hours=24)
        
        # Ограничение периода (максимум 30 дней)
        if (end_time - start_time).days > 30:
            raise HTTPException(status_code=400, detail="Time period cannot exceed 30 days")
        
        # Получение телеметрии
        telemetry_data = await db.get_telemetry(device_id, start_time, end_time)
        
        # Применение ограничения
        telemetry_data = telemetry_data[:limit]
        
        return {
            "device_id": device_id,
            "start_time": start_time.isoformat(),
            "end_time": end_time.isoformat(),
            "count": len(telemetry_data),
            "data": telemetry_data
        }
        
    except Exception as e:
        logger.error(f"Error getting telemetry for {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@telemetry_router.get("/telemetry/{device_id}/latest")
async def get_latest_telemetry(
    device_id: str,
    db: Database = Depends(lambda: Database())
):
    """
    Получение последней телеметрии для устройства
    """
    try:
        # Получение телеметрии за последний час
        end_time = datetime.now(timezone.utc)
        start_time = end_time - timedelta(hours=1)
        
        telemetry_data = await db.get_telemetry(device_id, start_time, end_time)
        
        if not telemetry_data:
            raise HTTPException(status_code=404, detail="No telemetry data found")
        
        # Возвращаем самую свежую запись
        latest_telemetry = telemetry_data[0]
        
        return {
            "device_id": device_id,
            "timestamp": latest_telemetry["time"],
            "data": latest_telemetry
        }
        
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error getting latest telemetry for {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@telemetry_router.get("/telemetry/{device_id}/stats")
async def get_telemetry_stats(
    device_id: str,
    period: str = Query("24h", pattern="^(1h|24h|7d|30d)$", description="Time period (1h, 24h, 7d, 30d)"),
    db: Database = Depends(lambda: Database())
):
    """
    Получение статистики телеметрии для устройства
    """
    try:
        # Определение временного периода
        now = datetime.now(timezone.utc)
        if period == "1h":
            start_time = now - timedelta(hours=1)
        elif period == "24h":
            start_time = now - timedelta(hours=24)
        elif period == "7d":
            start_time = now - timedelta(days=7)
        elif period == "30d":
            start_time = now - timedelta(days=30)
        
        # Получение телеметрии
        telemetry_data = await db.get_telemetry(device_id, start_time, now)
        
        if not telemetry_data:
            raise HTTPException(status_code=404, detail="No telemetry data found")
        
        # Расчет статистики
        stats = {
            "device_id": device_id,
            "period": period,
            "start_time": start_time.isoformat(),
            "end_time": now.isoformat(),
            "data_points": len(telemetry_data),
            "stats": {}
        }
        
        # Расчет статистики для каждого типа данных
        for key in ["pv1_w", "pv2_w", "battery_soc", "grid_power_w", "load_power_w"]:
            values = [d[key] for d in telemetry_data if key in d and d[key] is not None]
            if values:
                stats["stats"][key] = {
                    "min": min(values),
                    "max": max(values),
                    "avg": sum(values) / len(values),
                    "count": len(values)
                }
        
        # Расчет общей статистики
        pv_total = sum(d.get("pv_total_kwh", 0) for d in telemetry_data if d.get("pv_total_kwh") is not None)
        battery_total_charge = sum(d.get("battery_today_charge_kwh", 0) for d in telemetry_data if d.get("battery_today_charge_kwh") is not None)
        battery_total_discharge = sum(d.get("battery_today_discharge_kwh", 0) for d in telemetry_data if d.get("battery_today_discharge_kwh") is not None)
        grid_total_import = sum(d.get("grid_today_import_kwh", 0) for d in telemetry_data if d.get("grid_today_import_kwh") is not None)
        grid_total_export = sum(d.get("grid_today_export_kwh", 0) for d in telemetry_data if d.get("grid_today_export_kwh") is not None)
        load_total = sum(d.get("load_today_kwh", 0) for d in telemetry_data if d.get("load_today_kwh") is not None)
        
        stats["totals"] = {
            "pv_total_kwh": pv_total,
            "battery_charge_kwh": battery_total_charge,
            "battery_discharge_kwh": battery_total_discharge,
            "grid_import_kwh": grid_total_import,
            "grid_export_kwh": grid_total_export,
            "load_total_kwh": load_total
        }
        
        return stats
        
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error getting telemetry stats for {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@telemetry_router.get("/telemetry/{device_id}/history")
async def get_telemetry_history(
    device_id: str,
    metric: str = Query(..., description="Metric name (e.g., pv1_w, battery_soc, grid_power_w)"),
    period: str = Query("24h", pattern="^(1h|24h|7d|30d)$", description="Time period"),
    aggregation: str = Query("raw", pattern="^(raw|avg|min|max|sum)$", description="Aggregation method"),
    db: Database = Depends(lambda: Database())
):
    """
    Получение истории телеметрии с агрегацией
    """
    try:
        # Определение временного периода
        now = datetime.now(timezone.utc)
        if period == "1h":
            start_time = now - timedelta(hours=1)
        elif period == "24h":
            start_time = now - timedelta(hours=24)
        elif period == "7d":
            start_time = now - timedelta(days=7)
        elif period == "30d":
            start_time = now - timedelta(days=30)
        
        # Получение телеметрии
        telemetry_data = await db.get_telemetry(device_id, start_time, now)
        
        if not telemetry_data:
            raise HTTPException(status_code=404, detail="No telemetry data found")
        
        # Фильтрация по метрике
        values = []
        timestamps = []
        
        for data in telemetry_data:
            if metric in data and data[metric] is not None:
                values.append(data[metric])
                timestamps.append(data["time"])
        
        if not values:
            raise HTTPException(status_code=404, detail=f"No data found for metric {metric}")
        
        # Агрегация данных
        if aggregation == "raw":
            result = list(zip(timestamps, values))
        elif aggregation == "avg":
            result = [(timestamps[0], sum(values) / len(values))]
        elif aggregation == "min":
            min_idx = values.index(min(values))
            result = [(timestamps[min_idx], min(values))]
        elif aggregation == "max":
            max_idx = values.index(max(values))
            result = [(timestamps[max_idx], max(values))]
        elif aggregation == "sum":
            result = [(timestamps[0], sum(values))]
        
        return {
            "device_id": device_id,
            "metric": metric,
            "period": period,
            "aggregation": aggregation,
            "data_points": len(result),
            "data": result
        }
        
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error getting telemetry history for {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))


@telemetry_router.get("/telemetry/{device_id}/alerts")
async def get_device_alerts(
    device_id: str,
    db: Database = Depends(lambda: Database())
):
    """
    Получение активных предупреждений для устройства
    """
    try:
        # Получение последней телеметрии
        end_time = datetime.now(timezone.utc)
        start_time = end_time - timedelta(hours=24)
        
        telemetry_data = await db.get_telemetry(device_id, start_time, end_time)
        
        if not telemetry_data:
            raise HTTPException(status_code=404, detail="No telemetry data found")
        
        # Анализ предупреждений
        alerts = []
        
        for data in telemetry_data:
            # Проверка состояния
            if data.get("alarm") and data["alarm"] != "OK":
                alerts.append({
                    "type": "alarm",
                    "severity": "high",
                    "message": data["alarm"],
                    "timestamp": data["time"]
                })
            
            if data.get("fault") and data["fault"] != "OK":
                alerts.append({
                    "type": "fault",
                    "severity": "critical",
                    "message": data["fault"],
                    "timestamp": data["time"]
                })
            
            # Проверка температуры
            if data.get("temp_dc_c") and data["temp_dc_c"] > 70:
                alerts.append({
                    "type": "temperature",
                    "severity": "high",
                    "message": f"High DC temperature: {data['temp_dc_c']}°C",
                    "timestamp": data["time"]
                })
            
            if data.get("temp_ac_c") and data["temp_ac_c"] > 60:
                alerts.append({
                    "type": "temperature",
                    "severity": "high",
                    "message": f"High AC temperature: {data['temp_ac_c']}°C",
                    "timestamp": data["time"]
                })
            
            # Проверка напряжения батареи
            if data.get("battery_voltage_v") and (data["battery_voltage_v"] > 60 or data["battery_voltage_v"] < 40):
                alerts.append({
                    "type": "battery_voltage",
                    "severity": "high",
                    "message": f"Abnormal battery voltage: {data['battery_voltage_v']}V",
                    "timestamp": data["time"]
                })
        
        # Удаление дубликатов и сортировка
        unique_alerts = []
        seen_messages = set()
        
        for alert in sorted(alerts, key=lambda x: x["timestamp"], reverse=True):
            if alert["message"] not in seen_messages:
                unique_alerts.append(alert)
                seen_messages.add(alert["message"])
        
        return {
            "device_id": device_id,
            "alerts_count": len(unique_alerts),
            "alerts": unique_alerts
        }
        
    except HTTPException:
        raise
    except Exception as e:
        logger.error(f"Error getting alerts for {device_id}: {e}")
        raise HTTPException(status_code=500, detail=str(e))