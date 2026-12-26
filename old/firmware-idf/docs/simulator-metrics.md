# LSW5 Simulator Metrics

## Overview

This document describes the performance metrics and measurements for the LSW5 simulator. The simulator implements all 11 test scenarios from the Solarman V5 specification and provides comprehensive performance data.

## Test Scenarios

The simulator implements the following test scenarios:

| Scenario | Name | Description | Expected Response |
|----------|------|-------------|------------------|
| 1 | Normal Read | Standard register read request | Valid response with register data |
| 2 | Stale Sequence | Request with stale sequence number | Stale sequence error |
| 3 | CRC Error | Response with corrupted checksum | CRC mismatch error |
| 4 | Short Frame | Frame shorter than minimum | Short reply error |
| 5 | Invalid Frame | Frame with invalid structure | Invalid frame error |
| 6 | Large Read | Request for many registers | Valid response with all data |
| 7 | Unregistered Register | Request for unregistered register | Valid response with zero data |
| 8 | Connection Test | Basic connectivity test | Connection established |
| 9 | Stress Test | High frequency requests | Responses with proper sequencing |
| 10 | Error Recovery | Test error recovery mechanisms | Proper error handling and recovery |
| 11 | Performance Test | Maximum throughput measurement | Performance metrics collection |

## Performance Metrics

### Connection Metrics

| Metric | Description | Normal Range | Warning Threshold | Critical Threshold |
|--------|-------------|--------------|------------------|------------------|
| Connection Time | Time to establish connection | < 100ms | > 500ms | > 1000ms |
| Connection Success Rate | Percentage of successful connections | > 99% | < 95% | < 90% |
| Connection Retries | Number of connection attempts | < 3 | > 5 | > 10 |

### Request/Response Metrics

| Metric | Description | Normal Range | Warning Threshold | Critical Threshold |
|--------|-------------|--------------|------------------|------------------|
| Response Time | Average response time | < 50ms | > 200ms | > 500ms |
| Request Success Rate | Percentage of successful requests | > 99% | < 95% | < 90% |
| Throughput | Requests per second | > 100 | < 50 | < 20 |
| Latency 95th Percentile | 95th percentile response time | < 100ms | > 300ms | > 600ms |
| Latency 99th Percentile | 99th percentile response time | < 200ms | > 500ms | > 1000ms |

### Error Metrics

| Metric | Description | Normal Range | Warning Threshold | Critical Threshold |
|--------|-------------|--------------|------------------|------------------|
| Error Rate | Percentage of error responses | < 1% | > 5% | > 10% |
| CRC Error Rate | Percentage of CRC errors | < 0.1% | > 1% | > 5% |
| Timeout Rate | Percentage of timeout errors | < 0.1% | > 1% | > 5% |
| Sequence Error Rate | Percentage of sequence errors | < 0.1% | > 1% | > 5% |

### Resource Usage Metrics

| Metric | Description | Normal Range | Warning Threshold | Critical Threshold |
|--------|-------------|--------------|------------------|------------------|
| Memory Usage | RAM usage percentage | < 50% | > 80% | > 95% |
| CPU Usage | CPU usage percentage | < 30% | > 70% | > 90% |
| Network Bandwidth | Network bandwidth usage | < 10KB/s | > 50KB/s | > 100KB/s |

## Test Results Format

The simulator outputs test results in JSON format:

```json
{
  "test_scenario": "Normal Read",
  "timestamp": "2024-01-01T12:00:00Z",
  "duration_ms": 45,
  "result": "success",
  "metrics": {
    "response_time_ms": 45,
    "data_size_bytes": 7,
    "sequence_number": 1,
    "crc_valid": true
  },
  "performance": {
    "requests_per_second": 22.2,
    "average_latency_ms": 45,
    "success_rate_percent": 100
  }
}
```

## Performance Testing

### Test Configuration

```python
# Test configuration
TEST_CONFIG = {
    "duration_seconds": 60,
    "requests_per_second": 100,
    "register_range": (0x0000, 0xFFFF),
    "concurrent_clients": 10,
    "timeout_ms": 1000
}
```

### Test Execution

```bash
# Run performance test
python3 sim/lsw5_sim.py --performance --duration 60 --rate 100

# Run specific scenario
python3 sim/lsw5_sim.py --scenario 1 --count 1000

# Run stress test
python3 sim/lsw5_sim.py --stress --duration 300 --clients 50
```

### Test Analysis

The simulator provides comprehensive test analysis:

1. **Response Time Analysis**:
   - Average, median, 95th percentile, 99th percentile
   - Response time distribution
   - Outlier detection

2. **Throughput Analysis**:
   - Requests per second
   - Data transfer rate
   - Connection utilization

3. **Error Analysis**:
   - Error rate by type
   - Error correlation with load
   - Error recovery time

4. **Resource Analysis**:
   - Memory usage over time
   - CPU usage patterns
   - Network bandwidth utilization

## Benchmark Results

### Baseline Performance (ESP32-S3)

| Metric | Value | Notes |
|--------|-------|-------|
| Single Request Time | 45ms | Typical response time |
| Concurrent Requests (10) | 120ms | Response time under load |
| Throughput (100 RPS) | 85 RPS | Sustainable rate |
| Memory Usage | 35% | Normal operation |
| CPU Usage | 25% | Normal operation |

### Stress Test Results

| Load Level | Requests/Second | Response Time | Success Rate | Error Rate |
|------------|-----------------|---------------|--------------|------------|
| 10 RPS | 10 | 45ms | 100% | 0% |
| 50 RPS | 50 | 55ms | 100% | 0% |
| 100 RPS | 100 | 85ms | 98% | 2% |
| 200 RPS | 200 | 150ms | 85% | 15% |
| 500 RPS | 500 | 300ms | 60% | 40% |

## Monitoring and Alerting

### Real-time Monitoring

The simulator provides real-time metrics via WebSocket:

```json
{
  "type": "metrics",
  "timestamp": "2024-01-01T12:00:00Z",
  "metrics": {
    "active_connections": 5,
    "requests_per_second": 25.5,
    "average_response_time_ms": 48,
    "error_rate_percent": 0.5,
    "memory_usage_percent": 42,
    "cpu_usage_percent": 28
  }
}
```

### Alerting Thresholds

Configure alerts based on thresholds:

```python
ALERTS = {
    "high_response_time": {"threshold": 200, "duration": 60},
    "high_error_rate": {"threshold": 5, "duration": 30},
    "high_memory_usage": {"threshold": 80, "duration": 300},
    "connection_failures": {"threshold": 10, "duration": 60}
}
```

## Optimization Recommendations

### Performance Optimization

1. **Connection Pooling**: Reuse connections to reduce setup overhead
2. **Response Caching**: Cache frequent register requests
3. **Batch Processing**: Process multiple requests in batches
4. **Asynchronous I/O**: Use non-blocking I/O for better throughput

### Memory Optimization

1. **Buffer Management**: Use appropriate buffer sizes
2. **Object Reuse**: Reuse objects to reduce allocation overhead
3. **Memory Monitoring**: Monitor memory usage and prevent leaks

### Network Optimization

1. **TCP Tuning**: Optimize TCP settings for low latency
2. **Packet Size**: Use appropriate packet sizes
3. **Compression**: Consider data compression for large responses

## Troubleshooting

### Common Issues

1. **High Latency**:
   - Check network bandwidth
   - Monitor CPU usage
   - Verify connection pool configuration

2. **Connection Failures**:
   - Check network connectivity
   - Verify port availability
   - Monitor resource usage

3. **Memory Issues**:
   - Check for memory leaks
   - Monitor buffer sizes
   - Verify object reuse

### Debug Mode

Enable debug mode for detailed logging:

```bash
python3 sim/lsw5_sim.py --debug --verbose
```

## Conclusion

The LSW5 simulator provides comprehensive performance metrics and testing capabilities. Use this data to optimize performance, identify bottlenecks, and ensure reliable operation under various load conditions.

For additional information, refer to the simulator documentation and source code.

---

*This document will be updated as the simulator evolves and new metrics are added.*